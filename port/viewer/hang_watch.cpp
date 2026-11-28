#include "hang_watch.hpp"

#include <SDL3/SDL.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
// windows.h の後に置く
#include <dbghelp.h>

#include <atomic>
#include <cstdarg>
#include <chrono>
#include <thread>

namespace mdsviewer {

namespace {
std::atomic<std::uint64_t> g_lastTick{0};
std::atomic<bool> g_running{false};
std::thread g_watcher;
HANDLE g_mainThread = nullptr;
void (*g_write)(const char*) = nullptr;
std::atomic<const char*> g_mark{"start"};

void Write(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    SDL_vsnprintf(line, sizeof line, format, args);
    va_end(args);
    if (g_write != nullptr)
        g_write(line);
}

void ReportStack() {
    HANDLE process = GetCurrentProcess();
    static bool symbols = false;
    if (!symbols) {
        SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
        symbols = SymInitialize(process, nullptr, TRUE) != FALSE;
    }
    if (SuspendThread(g_mainThread) == static_cast<DWORD>(-1))
        return;
    CONTEXT context{};
    context.ContextFlags = CONTEXT_FULL;
    if (!GetThreadContext(g_mainThread, &context)) {
        ResumeThread(g_mainThread);
        return;
    }
    // 止めている間は、メモリを確保しない処理だけで並びを集める（止めた本体がヒープなどの
    // ロックを持っていると、確保する処理はそこで待ち続けて、両方止まるため）。
    // x64 は、実行ファイルに入っている巻き戻しの表（RtlVirtualUnwind）でたどる。
    DWORD64 frames[48] = {};
    int count = 0;
#if defined(_M_X64)
    while (count < 48 && context.Rip != 0) {
        frames[count++] = context.Rip;
        DWORD64 imageBase = 0;
        PRUNTIME_FUNCTION function = RtlLookupFunctionEntry(context.Rip, &imageBase, nullptr);
        if (function == nullptr) {
            // 葉の関数: 戻り先はスタックの先頭にある
            context.Rip = *reinterpret_cast<DWORD64*>(context.Rsp);
            context.Rsp += 8;
            continue;
        }
        void* handlerData = nullptr;
        DWORD64 establisher = 0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, imageBase, context.Rip, function, &context, &handlerData,
                         &establisher, nullptr);
    }
#elif defined(_M_ARM64)
    frames[count++] = context.Pc;
#else
    frames[count++] = context.Eip;
#endif
    ResumeThread(g_mainThread);

    Write("hang: the main loop has not run for 5 s; where it is now:");
    for (int i = 0; i < count; ++i) {
        alignas(SYMBOL_INFO) char buffer[sizeof(SYMBOL_INFO) + 256] = {};
        auto* symbol = reinterpret_cast<SYMBOL_INFO*>(buffer);
        symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        symbol->MaxNameLen = 255;
        DWORD64 displacement = 0;
        IMAGEHLP_LINE64 line{};
        line.SizeOfStruct = sizeof(line);
        DWORD lineDisplacement = 0;
        const bool named = symbols && SymFromAddr(process, frames[i], &displacement, symbol);
        const bool lined = symbols && SymGetLineFromAddr64(process, frames[i], &lineDisplacement, &line);
        char module[MAX_PATH] = "?";
        HMODULE handle = nullptr;
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                   GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCSTR>(frames[i]), &handle)) {
            GetModuleFileNameA(handle, module, MAX_PATH);
        }
        const char* base = module;
        for (const char* p = module; *p != 0; ++p)
            if (*p == '\\' || *p == '/')
                base = p + 1;
        const DWORD64 offset = frames[i] - reinterpret_cast<DWORD64>(handle);
        if (lined) {
            const char* file = line.FileName;
            for (const char* p = line.FileName; *p != 0; ++p)
                if (*p == '\\' || *p == '/')
                    file = p + 1;
            Write("hang:   %s!%s  %s:%lu", base, named ? symbol->Name : "?", file,
                    static_cast<unsigned long>(line.LineNumber));
        } else {
            Write("hang:   %s!%s  +0x%llx", base, named ? symbol->Name : "?",
                    static_cast<unsigned long long>(offset));
        }
    }
}

std::uint64_t Now() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                          std::chrono::steady_clock::now().time_since_epoch())
                                          .count());
}
} // namespace

void StartHangWatch(void (*write)(const char* line)) {
    if (g_running.exchange(true))
        return;
    g_write = write;
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &g_mainThread,
                    THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0);
    g_lastTick = Now();
    g_watcher = std::thread([] {
        std::uint64_t reportedFor = 0; // 報告した停止の始まり（同じ停止を何度も書かない）
        std::uint64_t lastReport = 0;
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            const std::uint64_t last = g_lastTick, now = Now();
            if (now - last < 5000)
                continue;
            static std::uint64_t lastBeat = 0;
            if (now - lastBeat >= 5000) {
                lastBeat = now;
                Write("hang: still silent (%llu ms), last mark: %s", static_cast<unsigned long long>(now - last),
                  g_mark.load());
            }
            if (reportedFor == last && now - lastReport < 30000)
                continue;
            reportedFor = last;
            lastReport = now;
            Write("hang: the main loop has been silent for %llu ms", static_cast<unsigned long long>(now - last));
            ReportStack();
        }
    });
}

void HangWatchTick() { g_lastTick = Now(); }
void HangWatchMark(const char* where) { g_mark = where; }

void StopHangWatch() {
    if (!g_running.exchange(false))
        return;
    if (g_watcher.joinable())
        g_watcher.join();
    if (g_mainThread != nullptr)
        CloseHandle(g_mainThread);
    g_mainThread = nullptr;
}

} // namespace mdsviewer

#else

namespace mdsviewer {
void StartHangWatch(void (*)(const char*)) {}
void HangWatchTick() {}
void HangWatchMark(const char*) {}
void StopHangWatch() {}
} // namespace mdsviewer

#endif

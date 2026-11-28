// ===========================================================================
// sim_probe - 描画なしでモデル＋モーション＋物理を N フレーム進めて結果を書き出す
// ===========================================================================
// 同じソースを 2 通りにビルドする:
//   sim_probe_ref : 本物のコア（mikudancestudio_core、D3D9 デバイスあり）
//   sim_probe     : mds_sim（描画とUIを外したコア、CPU のダミーデバイス）
// 2 つの出力が一致すれば、切り離しで物理・ボーンの計算が変わっていないと言える。
//
// 使い方:
//   sim_probe <model.pmx> <motion.vmd|-> <frames> <out.bin>
//   sim_probe --compare <a.bin> <b.bin>
//
// 進め方は録画（AVI 書き出し）と同じ「1 回 = 1/30 秒」の固定刻み。ビューアの
// 通常再生は実時間に合わせて刻むので毎回少しずつ違うが、こちらは何度回しても同じ。
// 1 フレームの中身は FrameDriver の 6 番（PlaybackCatchup → PhysicsFrame）と同じ。
// ===========================================================================
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <d3d9.h>

#include "btBulletDynamicsCommon.h"

#include "mikudancestudio/globals.hpp"
#include "mikudancestudio/mmd_app.hpp"
#include "mikudancestudio/model.hpp"
#include "mikudancestudio/physics_scene.hpp"
#include "mikudancestudio/ported_funcs.hpp"

#ifdef MDS_COMPAT
#include "cpu_device.hpp" // SDK なしの版: 頂点の入れ物は sim の CPU デバイス
#else
#include "scene_memory_device.hpp"
#endif

#ifndef MDS_SIM_BUILD
// 本物の D3DX の CPU 別経路（Intel / AMD）を切り替えるテスト用の仕掛け（tests/ にある）。
// 本物どうしでどれだけぶれるかを測り、自前の数学のぶれと比べるために使う。
#include <array>
#include <bcrypt.h>
#include <d3dx9.h>
#include <filesystem>
#include <fstream>
#include <intrin.h>
#include <memory>
#include <stdexcept>
#include <string>
namespace {
void Check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
} // namespace
#include "d3dx_dispatch_reference.hpp"
#endif

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <new>
#include <vector>

using namespace mikudancestudio;

namespace {

template <typename Key> Key* NewZeroedTrack() {
    constexpr std::size_t bytes = mdl::kTimelineKeyCapacity * sizeof(Key);
    auto* p = static_cast<Key*>(::operator new(bytes));
    std::memset(p, 0, bytes);
    return p;
}

// ResetAppState のうち、物理に効くところだけ（メニューやダイアログは触らない）。
void ResetPhysicsDefaults(MMDApp* app) {
    app->GravityMagnitude() = 9.8000002f;
    app->PlaybackPhysicsMode() = 2;
    app->state.gravityNoiseTimer = 0.0f;
    app->GravityNoiseEnabled() = 0;
    app->GravityNoise() = 10;
    app->GravityDirection()[0] = 0.0f;
    app->GravityDirection()[1] = -1.0f;
    app->GravityDirection()[2] = 0.0f;
    app->Physics()->world->setGravity(btVector3(0.0f, -98.0f, 0.0f));
    app->CameraParentModel() = -1;
    app->GravityKeys()[0].acceleration = 9.8f;
    app->GravityKeys()[0].direction[1] = -1.0f;
}

IDirect3DDevice9* CreateDevice(HWND window) {
#ifndef MDS_SIM_BUILD
    // 比較用は本物のデバイス（ビューアと同じ HAL）。作れなければ CPU のダミー。
    // MDS_PROBE_CPU_DEVICE=1 で比較用も CPU のダミーにできる（デバイス差の切り分け用）。
    const bool forceCpu = GetEnvironmentVariableW(L"MDS_PROBE_CPU_DEVICE", nullptr, 0) > 0;
    if (IDirect3D9* d3d = forceCpu ? nullptr : Direct3DCreate9(D3D_SDK_VERSION)) {
        D3DPRESENT_PARAMETERS pp{};
        pp.Windowed = TRUE;
        pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
        pp.hDeviceWindow = window;
        pp.BackBufferWidth = pp.BackBufferHeight = 64;
        pp.BackBufferFormat = D3DFMT_A8R8G8B8;
        pp.EnableAutoDepthStencil = TRUE;
        pp.AutoDepthStencilFormat = D3DFMT_D24S8;
        IDirect3DDevice9* device = nullptr;
        if (SUCCEEDED(d3d->CreateDevice(0, D3DDEVTYPE_HAL, window,
                                        D3DCREATE_SOFTWARE_VERTEXPROCESSING |
                                            D3DCREATE_FPU_PRESERVE,
                                        &pp, &device)))
            return device;
    }
    std::fprintf(stderr, "D3D9 HAL unavailable; using CPU buffers\n");
#else
    (void)window;
#endif
#ifdef MDS_COMPAT
    return new mdssim::CpuDevice();
#else
    return new SceneMemoryDevice();
#endif
}

struct Probe {
    MMDApp* app = nullptr;
    HWND window = nullptr;
};

bool Setup(Probe& p) {
    MMDApp* app = new MMDApp();
    g_Block = app;
    app->state = MMDAppState{};
    app->InitDefaults();
    p.app = app;

    auto* renderer = static_cast<D3DRenderer*>(::operator new(sizeof(D3DRenderer)));
    std::memset(renderer, 0, sizeof(D3DRenderer));
#ifndef MDS_SIM_BUILD
    RendererInit(renderer); // フォントとロケール（描画側の準備。物理には効かない）
#endif
    app->Renderer() = renderer;

    auto* physics = static_cast<PhysicsScene*>(::operator new(sizeof(PhysicsScene)));
    std::memset(physics, 0, sizeof(PhysicsScene));
    PhysicsSceneInit(physics);
    app->Physics() = physics;

#ifndef MDS_COMPAT
    p.window = CreateWindowW(L"STATIC", L"sim_probe", WS_OVERLAPPED, 0, 0, 64, 64, nullptr,
                             nullptr, GetModuleHandleW(nullptr), nullptr);
    app->HInstance() = GetModuleHandleW(nullptr);
#endif
    app->Hwnd() = p.window; // SDK なしの版では窓は無い（nullptr）
    renderer->device = CreateDevice(p.window);
    renderer->screenWidth = renderer->screenHeight = 64;
    renderer->aspectRatio = 1.0f;
    app->RenderWidth() = app->RenderHeight() = 64;

    if (!SceneConstruct(physics, renderer)) {
        std::fprintf(stderr, "SceneConstruct failed\n");
        return false;
    }
    app->CameraFov() = 30.0f;
    app->CameraKeys() = NewZeroedTrack<mdl::CameraKey>();
    app->LightKeys() = NewZeroedTrack<mdl::LightKey>();
    app->ShadowKeys() = NewZeroedTrack<mdl::SelfShadowKey>();
    app->GravityKeys() = NewZeroedTrack<mdl::GravityKey>();
    ResetPhysicsDefaults(app);
    return true;
}

mdl::ModelRecord* LoadModel(Probe& p, const wchar_t* path) {
    MMDApp* app = p.app;
    auto* model = static_cast<mdl::ModelRecord*>(::operator new(mdl::kSize));
    std::memset(model, 0, mdl::kSize);
    ModelInitDefaults(model);
    app->ModelSlot(0) = model;
    if (!ModelLoadPMD(model, p.window, path, app->Renderer(), 1, 0, app->EnglishUI(),
                      app->Physics(), app->PathWorkspace()))
        return nullptr;
    app->SetSelectedModelSlot(0);
    return model;
}

// 1 フレームの記録: 全ボーンの matInit（ワールド行列。スキニングが使う）/ matLocal /
// matWorld（親の回転だけの写し）と、全剛体のワールド変換。
constexpr std::size_t kBoneFloats = 48;
constexpr std::size_t kRigidFloats = 12;
void Record(std::FILE* out, mdl::ModelRecord* m) {
    for (std::uint32_t i = 0; i < m->boneCount; ++i) {
        std::fwrite(m->boneTable[i].matInit, sizeof(float), 16, out);
        std::fwrite(m->boneTable[i].matLocal, sizeof(float), 16, out);
        std::fwrite(m->boneTable[i].matWorld, sizeof(float), 16, out);
    }
    for (std::uint32_t i = 0; i < m->rigidCount; ++i) {
        float t[12]{};
        if (btRigidBody* body = m->rigidTable[i].body) {
            const btTransform& w = body->getWorldTransform();
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 3; ++c)
                    t[r * 3 + c] = w.getBasis()[r][c];
            t[9] = w.getOrigin().x();
            t[10] = w.getOrigin().y();
            t[11] = w.getOrigin().z();
        }
        std::fwrite(t, sizeof(float), 12, out);
    }
}

int Run(const wchar_t* pmx, const wchar_t* vmd, int frames, const wchar_t* outPath) {
#ifndef MDS_SIM_BUILD
    // MDS_PROBE_D3DX_DISPATCH=intel|amd で本物の D3DX の CPU 別経路を固定する。
    std::unique_ptr<ScopedD3dxDispatch> dispatch;
    char which[16]{};
    if (GetEnvironmentVariableA("MDS_PROBE_D3DX_DISPATCH", which, sizeof which) > 0) {
        try {
            dispatch = std::make_unique<ScopedD3dxDispatch>(which);
        } catch (const std::exception& e) {
            std::fprintf(stderr, "D3DX dispatch %s unavailable: %s\n", which, e.what());
            return 77;
        }
    }
#endif
    Probe p;
    if (!Setup(p))
        return 2;
    MMDApp* app = p.app;
    mdl::ModelRecord* model = LoadModel(p, pmx);
    if (model == nullptr) {
        std::fprintf(stderr, "model load failed\n");
        return 3;
    }
    app->CameraMode() = 0;
    app->EditMode() = ViewportEditMode::Bone;
    if (vmd != nullptr && LoadVmdMotion(app, vmd, true) == 0)
        std::fprintf(stderr, "motion load returned 0\n");

    std::FILE* out = nullptr;
    if (_wfopen_s(&out, outPath, L"wb") != 0 || out == nullptr) {
        std::fprintf(stderr, "cannot open output\n");
        return 4;
    }
    const std::uint32_t header[4] = {0x4D44534Eu /*NSDM*/, model->boneCount, model->rigidCount,
                                     static_cast<std::uint32_t>(frames)};
    std::fwrite(header, sizeof header, 1, out);
    for (std::uint32_t i = 0; i < model->boneCount; ++i)
        std::fwrite(&model->boneTable[i].parent, sizeof(std::int32_t), 1, out);

    // 録画と同じ固定刻みで再生する（playback_catchup.cpp の 4. frame-step mode）。
    app->PlaybackStartSeconds() = 0.0f;
    app->PlaybackCursorSeconds() = 0.0f;
    app->PlaybackActive() = 1;
    UpdateBoneFrames(app);
    app->FrameStepPlayback() = 1;
    app->AviRecordFps() = 30.0f;
    app->AviRecordStartFrame() = 0;
    app->AviRecordEndFrame() = frames + 1;
    app->state.recordedFrameCount = 0;
    app->state.aviStereoOutput = 1; // 録画窓の文字更新を飛ばす
    app->state.deltaTime = 1.0f / 30.0f;
    // MDS_PROBE_PHYSICS_MODE で物理演算の段数を変える（0 = 物理なし、既定 2 は ResetAppState と同じ）。
    // 物理なしならモーションと IK だけの比較になり、カオス的な増幅が入らない。
    wchar_t mode[8]{};
    if (GetEnvironmentVariableW(L"MDS_PROBE_PHYSICS_MODE", mode, 8) > 0)
        app->PlaybackPhysicsMode() = _wtoi(mode);

    for (int f = 0; f < frames; ++f) {
        app->state.messageSeen = 1;
        PlaybackCatchup(app, 0);
        PhysicsFrame(app, 0);
        Record(out, model);
    }
    std::fclose(out);
    std::printf("bones=%u rigids=%u frames=%d\n", model->boneCount, model->rigidCount, frames);
    return 0;
}

std::vector<float> ReadAll(const wchar_t* path, std::uint32_t header[4]) {
    std::vector<float> v;
    std::FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"rb") != 0 || f == nullptr)
        return v;
    if (std::fread(header, sizeof(std::uint32_t), 4, f) == 4) {
        std::vector<std::int32_t> parents(header[1]);
        if (!parents.empty() && std::fread(parents.data(), 4, parents.size(), f) != parents.size())
            return v;
        float x;
        while (std::fread(&x, sizeof x, 1, f) == 1)
            v.push_back(x);
    }
    std::fclose(f);
    return v;
}

int Compare(const wchar_t* a, const wchar_t* b) {
    std::uint32_t ha[4]{}, hb[4]{};
    const auto va = ReadAll(a, ha), vb = ReadAll(b, hb);
    if (std::memcmp(ha, hb, sizeof ha) != 0 || va.size() != vb.size() || va.empty()) {
        std::printf("layout differs: bones %u/%u rigids %u/%u frames %u/%u values %zu/%zu\n",
                    ha[1], hb[1], ha[2], hb[2], ha[3], hb[3], va.size(), vb.size());
        return 1;
    }
    const std::size_t perFrame = ha[1] * kBoneFloats + ha[2] * kRigidFloats;
    const std::size_t frames = ha[3];
    // 全フレームを通して一度も値が変わらないボーンは、計算が一度も書いていない
    // （確保したメモリの中身が見えているだけの）可能性がある。両側でそうなって
    // いるボーンの差は「未初期化」として別に数え、不一致には含めない。
    auto constantBone = [&](const std::vector<float>& v, std::size_t bone) {
        const std::size_t base = bone * kBoneFloats;
        for (std::size_t f = 1; f < frames; ++f)
            if (std::memcmp(&v[base], &v[f * perFrame + base], kBoneFloats * sizeof(float)) != 0)
                return false;
        return true;
    };
    std::vector<bool> untouched(ha[1], false);
    for (std::size_t bone = 0; bone < ha[1]; ++bone)
        untouched[bone] = frames > 1 && constantBone(va, bone) && constantBone(vb, bone);
    std::size_t bitDiff = 0, firstFrame = SIZE_MAX, uninitDiff = 0;
    std::vector<std::size_t> uninitBones;
    double maxAbs = 0.0;
    for (std::size_t i = 0; i < va.size(); ++i) {
        if (std::memcmp(&va[i], &vb[i], sizeof(float)) == 0)
            continue;
        const std::size_t k = i % perFrame;
        if (k < ha[1] * kBoneFloats && untouched[k / kBoneFloats]) {
            ++uninitDiff;
            if (uninitBones.empty() || uninitBones.back() != k / kBoneFloats)
                if (std::find(uninitBones.begin(), uninitBones.end(), k / kBoneFloats) ==
                    uninitBones.end())
                    uninitBones.push_back(k / kBoneFloats);
            continue;
        }
        ++bitDiff;
        if (firstFrame == SIZE_MAX)
            firstFrame = i / perFrame;
        const double d = std::fabs(double(va[i]) - double(vb[i]));
        if (d > maxAbs || std::isnan(d))
            maxAbs = d;
    }
    std::printf("values=%zu bit-different=%zu first-frame=%lld max-abs=%.9g\n", va.size(),
                bitDiff, firstFrame == SIZE_MAX ? -1LL : static_cast<long long>(firstFrame),
                maxAbs);
    if (uninitDiff != 0) {
        std::printf("uninitialized (never written, ignored): %zu values in bones", uninitDiff);
        for (std::size_t bone : uninitBones)
            std::printf(" %zu", bone);
        std::printf("\n");
    }
    return bitDiff == 0 ? 0 : 1;
}

} // namespace

static int ProbeMain(int argc, wchar_t** argv) {
    if (argc == 4 && std::wcscmp(argv[1], L"--compare") == 0)
        return Compare(argv[2], argv[3]);
    if (argc != 5) {
        std::fprintf(stderr, "usage: sim_probe <pmx> <vmd|-> <frames> <out.bin>\n"
                             "       sim_probe --compare <a.bin> <b.bin>\n");
        return 64;
    }
    const wchar_t* vmd = std::wcscmp(argv[2], L"-") == 0 ? nullptr : argv[2];
    return Run(argv[1], vmd, _wtoi(argv[3]), argv[4]);
}

#ifdef _MSC_VER
int wmain(int argc, wchar_t** argv) {
    return ProbeMain(argc, argv);
}
#else
// MSVC 以外: 引数は UTF-8 で届く。コアが使う 2 バイトのワイド文字に直して渡す。
namespace mdscompat {
int MultiByteToWideChar(unsigned codePage, std::uint32_t flags, const char* src, int srcLen,
                        wchar_t* dst, int dstLen);
}
int main(int argc, char** argv) {
    std::vector<std::vector<wchar_t>> wide(argc);
    std::vector<wchar_t*> pointers;
    for (int i = 0; i < argc; ++i) {
        wide[i].resize(std::strlen(argv[i]) + 1);
        mdscompat::MultiByteToWideChar(65001, 0, argv[i], -1, wide[i].data(),
                                       static_cast<int>(wide[i].size()));
        pointers.push_back(wide[i].data());
    }
    pointers.push_back(nullptr);
    return ProbeMain(argc, pointers.data());
}
#endif

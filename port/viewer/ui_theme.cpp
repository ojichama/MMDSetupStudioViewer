#include "ui_theme.hpp"

#include "palette.hpp"
#include "toggle_stroke.hpp"

#include "imgui_internal.h" // ShadeVertsLinearColorGradientKeepAlpha

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace mdsui {

namespace {

// GDI の文字の高さ（Win32 版の CreateFontW(-12) など）と ImGui のフォントの大きさは測り方が違う。
// 同じ字の大きさに見えるよう、並べた絵で合わせた係数。
constexpr float kFontFit = 1.30f;

float g_scale = 1.0f;
float g_baseScale = 1.0f; // 画面の DPI から決まる倍率（Setup で決まる）
mdsviewer::UiSettings g_settings;
ImFont* g_title = nullptr;
ImFont* g_small = nullptr;

ImVec4 ToVec(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

bool IsFile(const char* path) {
    SDL_PathInfo info{};
    return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

// ラベルのうち画面に出す部分の終わり（ImGui の決まり: "##" から後ろは ID 用で表示しない）。
const char* LabelEnd(const char* label) {
    const char* p = label;
    while (*p != 0 && !(p[0] == '#' && p[1] == '#'))
        ++p;
    return p;
}

// ---- 動き（Win32 版の anim::Tween と同じ形）---------------------------------
// target へ決まった時間をかけて動く。途中で向きが変わっても今の値から続ける。
struct Tween {
    float from = 0.0f, to = 0.0f;
    double start = 0.0;
    float duration = 0.0f; // 秒
    bool inOut = false;

    float Value() const {
        if (duration <= 0.0f)
            return to;
        const float t = static_cast<float>(ImGui::GetTime() - start) / duration;
        if (t >= 1.0f)
            return to;
        const float eased = inOut ? (t < 0.5f ? 4.0f * t * t * t
                                              : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) / 2.0f)
                                  : 1.0f - std::pow(1.0f - t, 3.0f);
        return from + (to - from) * eased;
    }
    void Go(float target, float milliseconds, bool easeInOut = false) {
        if (target == to)
            return;
        from = Value();
        to = target;
        start = ImGui::GetTime();
        duration = milliseconds / 1000.0f;
        inOut = easeInOut;
    }
};
struct ButtonAnim {
    Tween hover, press, on;
};
std::unordered_map<ImGuiID, ButtonAnim> g_anims;

// 触れたときの塗り。暗い面は明るく、明るい面は少し沈める。
ImU32 HoverFill(ImU32 fill) {
    const int r = fill & 0xFF, g = (fill >> 8) & 0xFF, b = (fill >> 16) & 0xFF;
    const int luma = (r * 3 + g * 6 + b) / 10;
    return luma < 128 ? Shade(fill, 0.12f) : Shade(fill, -0.07f);
}

// 押下・ホバーの長さは Win32 版と同じ（入り 150 / 抜け 200、押し 90 / 戻り 160、切り替え 180）。
ButtonAnim& Animate(ImGuiID id, bool hovered, bool held, bool on) {
    const bool isNew = g_anims.find(id) == g_anims.end();
    ButtonAnim& a = g_anims[id];
    if (isNew) // 初めて描くボタンは、オン・オフを動かさずにその状態から始める
        a.on.from = a.on.to = on ? 1.0f : 0.0f;
    if (hovered)
        a.hover.Go(1.0f, 150.0f);
    else
        a.hover.Go(0.0f, 200.0f, true);
    if (held)
        a.press.Go(1.0f, 90.0f);
    else
        a.press.Go(0.0f, 160.0f);
    a.on.Go(on ? 1.0f : 0.0f, 180.0f);
    return a;
}

} // namespace

float Scale() { return g_scale; }
float Sc(float logical) { return std::floor(logical * g_scale + 0.5f); }
ImFont* TitleFont() { return g_title; }
ImFont* SmallFont() { return g_small; }

ImU32 Mix(ImU32 a, ImU32 b, float t) {
    if (t <= 0.0f)
        return a;
    if (t >= 1.0f)
        return b;
    ImU32 out = 0;
    for (int shift = 0; shift < 32; shift += 8) {
        const float x = static_cast<float>((a >> shift) & 0xFF);
        const float y = static_cast<float>((b >> shift) & 0xFF);
        out |= static_cast<ImU32>(x + (y - x) * t + 0.5f) << shift;
    }
    return out;
}

ImU32 Shade(ImU32 base, float amount) { return mdsviewer::palette::Shade(base, amount); }

ImU32 Contrast(ImU32 base, float amount) { return mdsviewer::palette::Contrast(base, amount); }

namespace {
// ---- すりガラス（設定の glass、0〜1）---------------------------------------
// カード・バー・受け皿の地を半透明にして、後ろの地（グラデーションとやわらかい光）を
// 透かす。地はもともと滑らかなので、ぼかした結果も同じ色になる（ぼかしの処理はしない）。
// glass が 0 のときは、どの関数も今までと同じ色を返す。
constexpr ImU32 kWhite = IM_COL32(255, 255, 255, 255);

ImU32 WithAlpha(ImU32 c, float alpha) {
    alpha = alpha < 0.0f ? 0.0f : (alpha > 1.0f ? 1.0f : alpha);
    return (c & 0x00FFFFFFu) | (static_cast<ImU32>(alpha * 255.0f + 0.5f) << IM_COL32_A_SHIFT);
}

bool IsLight(ImU32 c) {
    const int r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF;
    return (r * 3 + g * 6 + b) / 10 >= 110;
}

// 面をすりガラスにした色。glass=1 で不透明度が opaqueAtFull まで下がり、白が少し乗る
//（明るい面は白っぽく霞ませ、暗い面はほとんど白を足さない）。
ImU32 Frosted(ImU32 base, float opaqueAtFull) {
    const float glass = g_settings.glass;
    if (glass <= 0.0f)
        return base;
    const ImU32 tinted = Mix(base, kWhite, (IsLight(base) ? 0.20f : 0.05f) * glass);
    return WithAlpha(tinted, 1.0f - (1.0f - opaqueAtFull) * glass);
}

// ガラスの縁：白の細い線と、上の内側の淡いハイライト。glass が 0 なら何も描かない。
void GlassRim(ImDrawList* list, ImVec2 lo, ImVec2 hi, float radius, float strength) {
    const float glass = g_settings.glass * strength;
    if (glass <= 0.0f)
        return;
    const float line = Sc(1.0f) < 1.0f ? 1.0f : Sc(1.0f);
    const float half = line * 0.5f;
    list->AddRect(ImVec2(lo.x + half, lo.y + half), ImVec2(hi.x - half, hi.y - half),
                  WithAlpha(kWhite, 0.12f + 0.43f * glass), radius, 0, line);
    const float inset = radius > line * 2.0f ? radius : line * 2.0f;
    list->AddLine(ImVec2(lo.x + inset, lo.y + line * 1.5f), ImVec2(hi.x - inset, lo.y + line * 1.5f),
                  WithAlpha(kWhite, 0.35f * glass), line);
}

// 中心が濃く、外へ向かって消える円（地のやわらかい光）。
void AddGlow(ImDrawList* list, ImVec2 center, float radius, ImU32 color, float alpha) {
    if (alpha <= 0.0f || radius <= 1.0f)
        return;
    constexpr int kSegments = 64;
    const ImU32 inner = WithAlpha(color, alpha);
    const ImU32 middle = WithAlpha(color, alpha * 0.45f);
    const ImU32 outer = WithAlpha(color, 0.0f);
    const ImVec2 uv = list->_Data->TexUvWhitePixel;
    // 中心 1 点・中ほどの輪・外の輪。三角形は「中心→中の輪」の扇と「中の輪→外の輪」の帯。
    list->PrimReserve(kSegments * 9, 1 + kSegments * 2);
    const unsigned int base = list->_VtxCurrentIdx;
    list->PrimWriteVtx(center, uv, inner);
    for (int i = 0; i < kSegments; ++i) {
        const float a = static_cast<float>(i) / kSegments * 6.2831853f;
        const ImVec2 dir(std::cos(a), std::sin(a));
        list->PrimWriteVtx(ImVec2(center.x + dir.x * radius * 0.5f, center.y + dir.y * radius * 0.5f), uv,
                           middle);
        list->PrimWriteVtx(ImVec2(center.x + dir.x * radius, center.y + dir.y * radius), uv, outer);
    }
    for (int i = 0; i < kSegments; ++i) {
        const int j = (i + 1) % kSegments;
        const auto idx = [](unsigned int v) { return static_cast<ImDrawIdx>(v); };
        const unsigned int m0 = base + 1 + static_cast<unsigned int>(i) * 2, o0 = m0 + 1;
        const unsigned int m1 = base + 1 + static_cast<unsigned int>(j) * 2, o1 = m1 + 1;
        list->PrimWriteIdx(idx(base));
        list->PrimWriteIdx(idx(m0));
        list->PrimWriteIdx(idx(m1));
        list->PrimWriteIdx(idx(m0));
        list->PrimWriteIdx(idx(o0));
        list->PrimWriteIdx(idx(o1));
        list->PrimWriteIdx(idx(m0));
        list->PrimWriteIdx(idx(o1));
        list->PrimWriteIdx(idx(m1));
    }
}
} // namespace

namespace {
// ImGui の部品（スクロールバー・区切り線など）の色を、いまの配色から作る。
void ApplyStyleColors() {
    if (ImGui::GetCurrentContext() == nullptr)
        return;
    ImVec4* c = ImGui::GetStyle().Colors;
    c[ImGuiCol_Text] = ToVec(color::kInk);
    c[ImGuiCol_TextDisabled] = ToVec(color::kInkMuted);
    c[ImGuiCol_WindowBg] = ToVec(color::kCard);
    c[ImGuiCol_ChildBg] = ToVec(color::kWell);
    c[ImGuiCol_PopupBg] = ToVec(color::kCard);
    c[ImGuiCol_FrameBg] = ToVec(Frosted(color::kWell, 0.6f)); // 入力欄もすりガラスに合わせる
    c[ImGuiCol_FrameBgHovered] = ToVec(Contrast(color::kWell, 0.07f));
    c[ImGuiCol_FrameBgActive] = ToVec(Contrast(color::kWell, 0.14f));
    c[ImGuiCol_CheckMark] = ToVec(color::kAccent);
    c[ImGuiCol_SliderGrab] = ToVec(color::kAccent);
    c[ImGuiCol_SliderGrabActive] = ToVec(color::kAccentDown);
    c[ImGuiCol_Button] = ToVec(color::kSoft);
    c[ImGuiCol_ButtonHovered] = ToVec(HoverFill(color::kSoft));
    c[ImGuiCol_ButtonActive] = ToVec(color::kSoftDown);
    c[ImGuiCol_Header] = ToVec(color::kAccent);
    c[ImGuiCol_HeaderHovered] = ToVec(Contrast(color::kCard, 0.08f));
    c[ImGuiCol_HeaderActive] = ToVec(color::kAccentDown);
    c[ImGuiCol_Separator] = ToVec(Contrast(color::kWell, 0.10f));
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = ToVec(Contrast(color::kWell, 0.30f));
    c[ImGuiCol_ScrollbarGrabHovered] = ToVec(color::kAccent);
    c[ImGuiCol_ScrollbarGrabActive] = ToVec(color::kAccentDown);
    // 浮かべる窓（プリファレンス）の題名の帯と、右下の大きさのつまみ。
    c[ImGuiCol_TitleBg] = ToVec(Contrast(color::kCard, 0.06f));
    c[ImGuiCol_TitleBgActive] = ToVec(Contrast(color::kCard, 0.12f));
    c[ImGuiCol_TitleBgCollapsed] = ToVec(Contrast(color::kCard, 0.06f));
    c[ImGuiCol_ResizeGrip] = ToVec(Contrast(color::kCard, 0.20f));
    c[ImGuiCol_ResizeGripHovered] = ToVec(color::kAccent);
    c[ImGuiCol_ResizeGripActive] = ToVec(color::kAccentDown);
    c[ImGuiCol_TextSelectedBg] = ImGui::ColorConvertU32ToFloat4((color::kAccent & 0x00FFFFFFu) | 0x66000000u);
    c[ImGuiCol_NavCursor] = ToVec(color::kAccent);
}
} // namespace

// グラデーションの強さ（上を明るく、下を暗く）。部位ごとの strength に掛ける。
ImU32 GradientTop(ImU32 base, float strength) { return Shade(base, 0.12f * strength * g_settings.gradient); }
ImU32 GradientBottom(ImU32 base, float strength) {
    return Shade(base, -0.08f * strength * g_settings.gradient);
}

void FillGradient(ImDrawList* list, ImVec2 lo, ImVec2 hi, ImU32 top, ImU32 bottom, float rounding) {
    const int first = list->VtxBuffer.Size;
    list->AddRectFilled(lo, hi, top, rounding);
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(list, first, list->VtxBuffer.Size, lo,
                                                   ImVec2(lo.x, hi.y), top, bottom);
}

void FillPage(ImDrawList* list, ImVec2 lo, ImVec2 hi) {
    // 窓の高さ全体で 1 本のグラデーション（塗る範囲が一部でも、色は窓の中の高さで決まる）。
    const float height = ImGui::GetIO().DisplaySize.y;
    const int first = list->VtxBuffer.Size;
    list->AddRectFilled(lo, hi, color::kPage);
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(list, first, list->VtxBuffer.Size, ImVec2(0.0f, 0.0f),
                                                   ImVec2(0.0f, height > 0.0f ? height : 1.0f),
                                                   GradientTop(color::kPage, 0.7f),
                                                   GradientBottom(color::kPage, 0.9f));
    // すりガラスのとき、地にやわらかい光を 2 つ敷く（カードの向こうに透けて見えるもの）。
    // 位置は窓に対して決まっているので、地を分けて塗っても続いて見える。
    const float glass = g_settings.glass;
    if (glass > 0.0f) {
        const ImVec2 display = ImGui::GetIO().DisplaySize;
        const float size = display.x > display.y ? display.x : display.y;
        list->PushClipRect(lo, hi, true);
        // 左右のカードの列の後ろにそれぞれ光が来るよう、左上・右上・右下に置く。
        AddGlow(list, ImVec2(display.x * 0.10f, display.y * 0.22f), size * 0.50f, color::kAccent,
                0.85f * glass);
        AddGlow(list, ImVec2(display.x * 0.92f, display.y * 0.15f), size * 0.42f,
                Mix(color::kAccent, color::kBar, 0.45f), 0.75f * glass);
        AddGlow(list, ImVec2(display.x * 0.85f, display.y * 0.92f), size * 0.45f,
                Mix(color::kAccent, color::kCard, 0.35f), 0.70f * glass);
        list->PopClipRect();
    }
}

void UseColors(const mdsviewer::palette::Colors& p) {
    color::kPage = p.page;
    color::kCard = p.card;
    color::kWell = p.well;
    color::kBar = p.bar;
    color::kBarItem = p.barItem;
    color::kBarItemDown = p.barItemDown;
    color::kOnBar = p.onBar;
    color::kAccent = p.accent;
    color::kAccentDown = p.accentDown;
    color::kOnAccent = p.onAccent;
    color::kSoft = p.soft;
    color::kSoftDown = p.softDown;
    color::kInk = p.ink;
    color::kInkMuted = p.inkMuted;
    ApplyStyleColors();
}

const mdsviewer::UiSettings& Settings() { return g_settings; }

namespace {
// 大きさに関わるスタイル（角の丸み・余白）を、いまの倍率から作り直す。
void ApplyStyleSizes() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = Sc(kCardRadius);
    style.ChildRounding = Sc(kWellRadius);
    style.FrameRounding = Sc(kWellRadius);
    style.GrabRounding = Sc(kWellRadius);
    style.PopupRounding = Sc(kPillRadius);
    style.ScrollbarRounding = Sc(4.0f * g_settings.round);
    style.ScrollbarSize = Sc(8.0f * g_settings.scrollbar); // プリファレンスの「スクロールバーの幅」
    style.WindowPadding = ImVec2(Sc(12.0f), Sc(10.0f));
    style.FramePadding = ImVec2(Sc(8.0f), Sc(4.0f));
    style.ItemSpacing = ImVec2(Sc(6.0f), Sc(5.0f));
    style.ItemInnerSpacing = ImVec2(Sc(6.0f), Sc(4.0f));
    // 文字は読み込んだときの大きさ（画面の DPI だけを掛けたもの）に、設定の倍率を掛ける。
    style.FontScaleMain = g_settings.scale * g_settings.font;
}
} // namespace

void ApplySettings(const mdsviewer::UiSettings& settings) {
    g_settings = mdsviewer::Clamp(settings);
    g_scale = g_baseScale * g_settings.scale;
    kCardRadius = 16.0f * g_settings.round;
    kWellRadius = 6.0f * g_settings.round;
    kPillRadius = 8.0f * g_settings.round;
    if (ImGui::GetCurrentContext() != nullptr) {
        ApplyStyleSizes();
        ApplyStyleColors(); // すりガラスで入力欄の色も変わる
    }
}

void Setup(float scale) {
    g_baseScale = scale > 0.0f ? scale : 1.0f;
    g_scale = g_baseScale; // フォントは画面の DPI だけで読み込む（設定の倍率は FontScaleMain で掛ける）
    ImGuiIO& io = ImGui::GetIO();

    // フォント: Win32 版は Meiryo UI の 12（本文）/ 13 太字（見出し）/ 10（補足）。
    // Meiryo UI は meiryo.ttc の 3 番目の書体。Mac ではヒラギノ、無ければ ImGui の既定。
    struct Candidate {
        const char* regular;
        const char* bold;
        int face;
    };
    const Candidate candidates[] = {
        {"C:/Windows/Fonts/meiryo.ttc", "C:/Windows/Fonts/meiryob.ttc", 2},
        {"/System/Library/Fonts/ヒラギノ角ゴシック W3.ttc", "/System/Library/Fonts/ヒラギノ角ゴシック W6.ttc",
         0},
        {"/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
         "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc", 0},
    };
    for (const Candidate& c : candidates) {
        if (!IsFile(c.regular))
            continue;
        ImFontConfig config;
        config.FontNo = c.face;
        io.Fonts->AddFontFromFileTTF(c.regular, Sc(12.0f) * kFontFit, &config); // 既定（本文）
        g_small = io.Fonts->AddFontFromFileTTF(c.regular, Sc(10.0f) * kFontFit, &config);
        g_title = io.Fonts->AddFontFromFileTTF(IsFile(c.bold) ? c.bold : c.regular,
                                               Sc(13.0f) * kFontFit, &config);
        break;
    }

    ImGuiStyle& style = ImGui::GetStyle();
    style = ImGuiStyle();
    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 0.0f;
    style.FrameBorderSize = 0.0f;
    ApplySettings(g_settings); // 大きさは設定から
    if (color::kPage == 0)
        UseColors(mdsviewer::palette::Get(0).colors); // まだ配色を選んでいなければグレージュ
    else
        ApplyStyleColors(); // 色はいまの配色から
}

namespace {
constexpr ImGuiWindowFlags kFixed =
    ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking |
    ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
    ImGuiWindowFlags_NoBringToFrontOnFocus;
}

bool BeginBar(const char* id, ImVec2 position, ImVec2 size) {
    ImGui::SetNextWindowPos(position);
    ImGui::SetNextWindowSize(size);
    // 窓の地は透明にして、下の FillGradient で塗る（すりガラスのとき半透明にするため）。
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_Text, color::kOnBar);
    // 中身（高さ 28 のボタン）が縦の中央に来るよう、上下の余白を決める。左は 8。
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                        ImVec2(Sc(8.0f), std::floor((size.y - Sc(28.0f)) * 0.5f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(Sc(4.0f), Sc(4.0f)));
    const bool open = ImGui::Begin(id, nullptr, kFixed);
    if (open) { // 地の上に、上が少し明るいグラデーション（中のボタンより先に描く）
        ImDrawList* list = ImGui::GetWindowDrawList();
        list->PushClipRect(position, ImVec2(position.x + size.x, position.y + size.y), false);
        const ImU32 bar = Frosted(color::kBar, 0.50f);
        FillGradient(list, position, ImVec2(position.x + size.x, position.y + size.y),
                     GradientTop(bar, 1.0f), GradientBottom(bar, 1.0f), ImGui::GetStyle().WindowRounding);
        GlassRim(list, position, ImVec2(position.x + size.x, position.y + size.y),
                 ImGui::GetStyle().WindowRounding, 0.6f);
        list->PopClipRect();
    }
    return open;
}

void EndBar() {
    ImGui::End();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

bool BeginCard(const char* title, ImVec2 position, ImVec2 size) {
    // 影: 少し下にずらした 2 枚（Win32 版は地の色を 5% と 10% 暗くした角丸を重ねる）。
    ImDrawList* background = ImGui::GetBackgroundDrawList();
    const float radius = Sc(kCardRadius);
    // すりガラスでは影がカード越しに透けて見えるので、透けるぶんだけ薄くする。
    const float shadow = 1.0f - 0.85f * g_settings.glass;
    background->AddRectFilled(ImVec2(position.x - Sc(1.0f), position.y + Sc(1.0f)),
                              ImVec2(position.x + size.x + Sc(1.0f), position.y + size.y + Sc(3.0f)),
                              WithAlpha(Shade(color::kPage, -0.05f), shadow), radius);
    background->AddRectFilled(ImVec2(position.x, position.y + Sc(1.0f)),
                              ImVec2(position.x + size.x, position.y + size.y + Sc(1.5f)),
                              WithAlpha(Shade(color::kPage, -0.10f), shadow), radius);
    ImGui::SetNextWindowPos(position);
    ImGui::SetNextWindowSize(size);
    // 窓の地は透明にして、下の FillGradient で塗る（すりガラスのとき半透明にするため）。
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 0));
    const bool open = ImGui::Begin(title, nullptr, kFixed);
    ImGui::PopStyleColor();
    if (open) {
        // カードの地: 上がわずかに明るいグラデーション。すりガラスでは半透明で、縁が光る。
        ImDrawList* cardList = ImGui::GetWindowDrawList();
        cardList->PushClipRect(position, ImVec2(position.x + size.x, position.y + size.y), false);
        const ImU32 card = Frosted(color::kCard, 0.28f);
        FillGradient(cardList, position, ImVec2(position.x + size.x, position.y + size.y),
                     GradientTop(card, 0.4f), GradientBottom(card, 0.4f), radius);
        GlassRim(cardList, position, ImVec2(position.x + size.x, position.y + size.y), radius, 1.0f);
        cardList->PopClipRect();
        if (g_title != nullptr)
            ImGui::PushFont(g_title);
        ImGui::TextUnformatted(title, LabelEnd(title));
        if (g_title != nullptr)
            ImGui::PopFont();
        // 右上のつまみ（2 列 × 3 段の点）。
        ImDrawList* list = ImGui::GetWindowDrawList();
        const float dot = Sc(1.5f), gap = Sc(4.0f);
        const ImVec2 corner(position.x + size.x - Sc(20.0f), position.y + Sc(11.0f));
        for (int column = 0; column < 2; ++column)
            for (int row = 0; row < 3; ++row)
                list->AddCircleFilled(ImVec2(corner.x + column * gap, corner.y + row * gap), dot,
                                      Contrast(color::kWell, 0.30f));
    }
    return open;
}

void EndCard() { ImGui::End(); }

bool BeginWell(const char* id, ImVec2 size) {
    // Win32 版と同じく、受け皿の色の縁の内側をカードの色で抜く。
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(6.0f), Sc(5.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, Sc(1.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, Sc(3.0f));
    // すりガラスでは、カードの上にもう 1 枚薄いガラスを重ねる（少しだけ白く霞む）。
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Frosted(color::kCard, 0.12f));
    ImGui::PushStyleColor(ImGuiCol_Border, Frosted(color::kWell, 0.45f));
    return ImGui::BeginChild(id, size,
                             ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_Borders);
}

void EndWell() {
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
}

namespace {
// ボタンの本体（角丸の塗り）を描く。PillButton と IconButton の共通部分。
struct PillBody {
    bool pressed;     // 押されたフレームか
    ImVec2 lo, hi;    // 描いた本体の矩形
    ImU32 ink;        // 上に載せる文字・アイコンの色
    float press;      // 0〜1。アイコンも同じだけ縮める
};

PillBody DrawPillBody(const char* id, ImVec2 size, Pill kind, bool on) {
    const ImGuiID key = ImGui::GetID(id);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    PillBody body{};
    body.pressed = ImGui::InvisibleButton(id, size);
    const ButtonAnim& anim = Animate(key, ImGui::IsItemHovered(), ImGui::IsItemActive(), on);
    const float hover = anim.hover.Value(), press = anim.press.Value(), onT = anim.on.Value();

    ImU32 fill, pressedFill;
    switch (kind) {
    case Pill::Bar: // オンのボタンは暗いバーの上で生成りに抜く
        fill = Mix(color::kBarItem, color::kCard, onT);
        pressedFill = Mix(color::kBarItemDown, color::kSoft, onT);
        body.ink = Mix(color::kOnBar, color::kAccent, onT);
        break;
    case Pill::Primary:
        fill = color::kAccent;
        pressedFill = color::kAccentDown;
        body.ink = color::kOnAccent;
        break;
    default:
        fill = color::kSoft;
        pressedFill = color::kSoftDown;
        body.ink = color::kInk;
        break;
    }
    const ImU32 backdrop = kind == Pill::Bar ? color::kBar : color::kCard;

    // 上下 1px 内側に本体。押すと 2.5% ずつ縮み、触れると 1px 浮いて下に薄い影。
    const float inset = Sc(1.0f) < 1.0f ? 1.0f : Sc(1.0f);
    ImVec2 lo(origin.x, origin.y + inset), hi(origin.x + size.x, origin.y + size.y - inset);
    const float dx = (hi.x - lo.x) * 0.025f * press, dy = (hi.y - lo.y) * 0.025f * press;
    lo.x += dx;
    hi.x -= dx;
    lo.y += dy;
    hi.y -= dy;
    ImDrawList* list = ImGui::GetWindowDrawList();
    const float radius = Sc(kPillRadius);
    const float lift = hover * (1.0f - press);
    if (lift > 0.02f) {
        list->AddRectFilled(ImVec2(lo.x, lo.y + inset), ImVec2(hi.x, hi.y + inset),
                            WithAlpha(Shade(backdrop, -0.20f), lift), radius);
        lo.y -= lift * inset;
        hi.y -= lift * inset;
    }
    const ImU32 face = Mix(Mix(fill, HoverFill(fill), hover), pressedFill, press);
    if (kind == Pill::Primary) // 差し色の主ボタンは、上が明るいグラデーション（押すと平らに近づく）
        FillGradient(list, lo, hi, GradientTop(face, 1.0f - press), GradientBottom(face, 1.0f - press),
                     radius);
    else
        list->AddRectFilled(lo, hi, face, radius);
    body.lo = lo;
    body.hi = hi;
    body.press = press;
    return body;
}
} // namespace

bool PillButton(const char* label, ImVec2 size, Pill kind, bool on) {
    const char* labelEnd = LabelEnd(label);
    const ImVec2 textSize = ImGui::CalcTextSize(label, labelEnd);
    if (size.x <= 0.0f)
        size.x = textSize.x + Sc(20.0f);
    if (size.y <= 0.0f)
        size.y = Sc(22.0f);
    const PillBody body = DrawPillBody(label, size, kind, on);
    ImGui::GetWindowDrawList()->AddText(ImVec2((body.lo.x + body.hi.x - textSize.x) * 0.5f,
                                               (body.lo.y + body.hi.y - textSize.y) * 0.5f),
                                        ImGui::GetColorU32(body.ink), label, labelEnd); // 使えないときは薄く
    return body.pressed;
}

bool IconButton(const char* id, Glyph glyph, const char* tooltip, bool on, bool state) {
    // 大きさは Win32 版と同じ（ボタン 30×28、アイコンは半幅 8。押すと 5% 縮む）。
    const PillBody body = DrawPillBody(id, ImVec2(Sc(30.0f), Sc(28.0f)), Pill::Bar, on);
    DrawGlyph(ImGui::GetWindowDrawList(), glyph,
              ImVec2((body.lo.x + body.hi.x) * 0.5f, (body.lo.y + body.hi.y) * 0.5f),
              Sc(8.0f) * (1.0f - 0.05f * body.press), body.ink, state);
    if (tooltip != nullptr && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ImGui::PushStyleColor(ImGuiCol_Text, color::kInk);
        ImGui::SetTooltip("%s", tooltip);
        ImGui::PopStyleColor();
    }
    return body.pressed;
}

namespace {
ToggleStroke g_stroke; // 押したまま引く入り切り（画面の全部の部品で 1 つ）
} // namespace

bool StrokeToggle(const char* family, bool allowStart, bool* value) {
    const ImGuiID kind = ImGui::GetID(family); // 同じ窓（カード・受け皿）の、同じ種類の部品どうしだけ
    const bool pressed = allowStart && ImGui::IsItemActivated();
    const bool over = ImGui::IsMouseHoveringRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const bool held = ImGui::IsMouseDown(ImGuiMouseButton_Left);
    bool next = *value;
    if (!g_stroke.Step(kind, ImGui::GetItemID(), *value, pressed, over, held, &next))
        return false;
    *value = next;
    return true;
}

bool Check(const char* label, bool* value) {
    const ImGuiID id = ImGui::GetID(label);
    const char* labelEnd = LabelEnd(label);
    const ImVec2 textSize = ImGui::CalcTextSize(label, labelEnd);
    const float box = Sc(16.0f);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size(box + Sc(8.0f) + textSize.x, std::max(box, textSize.y) + Sc(6.0f));
    ImGui::InvisibleButton(label, size);
    // 押したときに替わり、押したまま引くと、通ったチェックも同じ値になる（Blender と同じ）。
    const bool pressed = StrokeToggle("##strokeCheck", true, value);
    const ButtonAnim& anim = Animate(id, ImGui::IsItemHovered(), ImGui::IsItemActive(), *value);
    const float hover = anim.hover.Value(), on = anim.on.Value();
    // 色の決め方は Win32 版のチェックボックスと同じ。
    const ImU32 accent = Mix(color::kAccent, Shade(color::kAccent, 0.14f), hover);
    const ImU32 rimOff = Mix(Contrast(color::kWell, 0.18f), Contrast(color::kWell, 0.34f), hover);
    const ImU32 rim = Mix(rimOff, accent, on);
    const ImU32 inside = Mix(Frosted(color::kWell, 0.6f), accent, on);
    ImDrawList* list = ImGui::GetWindowDrawList();
    const ImVec2 lo(origin.x, origin.y + (size.y - box) * 0.5f), hi(lo.x + box, lo.y + box);
    list->AddRectFilled(lo, hi, rim, Sc(4.0f));
    FillGradient(list, ImVec2(lo.x + Sc(1.5f), lo.y + Sc(1.5f)), ImVec2(hi.x - Sc(1.5f), hi.y - Sc(1.5f)),
                 GradientTop(inside, on), GradientBottom(inside, on), Sc(3.0f)); // 入れると差し色の階調
    if (on > 0.01f) { // チェックの印
        const ImU32 mark = Mix(inside, color::kOnAccent, on);
        const ImVec2 points[] = {{lo.x + box * 0.24f, lo.y + box * 0.52f},
                                 {lo.x + box * 0.43f, lo.y + box * 0.70f},
                                 {lo.x + box * 0.77f, lo.y + box * 0.30f}};
        list->AddPolyline(points, 3, mark, 0, Sc(2.0f));
    }
    list->AddText(ImVec2(hi.x + Sc(8.0f), origin.y + (size.y - textSize.y) * 0.5f), ImGui::GetColorU32(color::kInk),
                  label, labelEnd);
    return pressed;
}

bool Slider(const char* id, float* value, float width) {
    const ImGuiID key = ImGui::GetID(id);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size(width, Sc(26.0f));
    ImGui::InvisibleButton(id, size);
    const bool active = ImGui::IsItemActive();
    const float knob = Sc(7.0f); // つまみの半径
    const float lo = origin.x + knob, hi = origin.x + size.x - knob;
    bool changed = false;
    if (active && hi > lo) {
        float t = (ImGui::GetIO().MousePos.x - lo) / (hi - lo);
        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
        changed = t != *value;
        *value = t;
    }
    const ButtonAnim& anim = Animate(key, ImGui::IsItemHovered() || active, active, false);
    const float hover = anim.hover.Value();
    ImDrawList* list = ImGui::GetWindowDrawList();
    const float y = origin.y + size.y * 0.5f;
    const float x = lo + (hi - lo) * (*value < 0.0f ? 0.0f : (*value > 1.0f ? 1.0f : *value));
    const float half = Sc(1.5f);
    list->AddRectFilled(ImVec2(lo, y - half), ImVec2(hi, y + half), Contrast(color::kWell, 0.10f),
                        half);
    list->AddRectFilled(ImVec2(lo, y - half), ImVec2(x, y + half), color::kAccent, half);
    // つまみ: スレートの輪に生成りの芯。触れると少し大きくなる。
    list->AddCircleFilled(ImVec2(x, y), knob + hover * Sc(1.0f), color::kAccent);
    list->AddCircleFilled(ImVec2(x, y), Sc(2.5f), color::kCard);
    return changed;
}

void ValueWell(const char* text, float width) {
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size(width, Sc(24.0f));
    ImGui::Dummy(size);
    ImDrawList* list = ImGui::GetWindowDrawList();
    list->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), Frosted(color::kWell, 0.6f),
                        Sc(kWellRadius));
    const ImVec2 textSize = ImGui::CalcTextSize(text);
    list->AddText(ImVec2(origin.x + size.x - textSize.x - Sc(8.0f),
                         origin.y + (size.y - textSize.y) * 0.5f),
                  color::kInk, text);
}

bool ListRow(const char* label, bool selected, bool dim) {
    const ImGuiID id = ImGui::GetID(label);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeight() + Sc(4.0f));
    const bool pressed = ImGui::InvisibleButton(label, size);
    const ButtonAnim& anim = Animate(id, ImGui::IsItemHovered(), false, selected);
    ImDrawList* list = ImGui::GetWindowDrawList();
    const ImVec2 hi(origin.x + size.x, origin.y + size.y);
    const float hot = anim.hover.Value();
    if (selected)
        FillGradient(list, origin, hi, GradientTop(color::kAccent, 1.0f), GradientBottom(color::kAccent, 1.0f),
                     Sc(kWellRadius));
    else if (hot > 0.01f)
        list->AddRectFilled(origin, hi, WithAlpha(Shade(color::kCard, -0.08f), hot), Sc(kWellRadius));
    list->AddText(ImVec2(origin.x + Sc(6.0f), origin.y + Sc(2.0f)),
                  WithAlpha(selected ? color::kOnAccent : color::kInk, dim ? 0.45f : 1.0f), label, LabelEnd(label));
    return pressed;
}

bool EyeToggle(const char* id, bool* shown) {
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size(Sc(26.0f), ImGui::GetTextLineHeight() + Sc(4.0f));
    ImGui::InvisibleButton(id, size);
    const bool hovered = ImGui::IsItemHovered();
    bool pressed = false;
    if (ImGui::GetIO().KeyAlt) { // Alt を押しながらは「これだけ表示」（呼ぶ側が決める）。引きは始めない
        pressed = ImGui::IsItemActivated();
        if (pressed)
            *shown = !*shown;
    } else { // 押したときに替わり、押したまま引くと、通った目の印も同じ値になる（Blender のアウトライナーと同じ）
        pressed = StrokeToggle("##strokeEye", true, shown);
    }
    ImDrawList* list = ImGui::GetWindowDrawList();
    const ImVec2 c(origin.x + size.x * 0.5f, origin.y + size.y * 0.5f);
    const float w = Sc(8.0f), h = Sc(6.5f), line = Sc(1.4f);
    if (hovered)
        list->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), Shade(color::kCard, -0.08f), Sc(kWellRadius));
    const ImU32 ink = WithAlpha(color::kInk, *shown ? 1.0f : 0.35f);
    // まぶたの上下の線と、瞳。隠してあるときは、斜めの線を引く。
    const ImVec2 left(c.x - w, c.y), right(c.x + w, c.y);
    list->AddBezierQuadratic(left, ImVec2(c.x, c.y - h * 1.7f), right, ink, line, 16);
    list->AddBezierQuadratic(left, ImVec2(c.x, c.y + h * 1.7f), right, ink, line, 16);
    if (*shown)
        list->AddCircleFilled(c, Sc(2.8f), ink, 16);
    else
        list->AddLine(ImVec2(c.x - w * 0.8f, c.y + h), ImVec2(c.x + w * 0.8f, c.y - h), ink, line);
    return pressed;
}

} // namespace mdsui

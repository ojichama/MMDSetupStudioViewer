// ===========================================================================
// バーのアイコン（Win32 版の viewer_ui.cpp の DrawGlyphRaw を ImDrawList で描き直したもの）
// ===========================================================================
// 元の座標は「箱の中心 (cx, cy) と半幅 w・半高 h」を基準にしていて、ここでも同じ式を使う。
// 元は GDI のペン（幅 2）と塗りで描く。GDI の決まりを写すために:
//   - 塗る図形は、塗りに加えて幅 2 の線で縁取る（GDI は選択中のペンでも描くため）。
//   - 元の式の中の 2・3・4・5・6 と線の太さ 2 は画素数で、画面の倍率に関わらず固定。
//     ここでも同じく画素のまま使う（既存の画面と並べて、同じ太さに見えることを確かめた）。
// ===========================================================================
#include "ui_theme.hpp"

#include <cmath>
#include <cstring>

namespace mdsui {

namespace {

constexpr float kPi = 3.14159265f;

struct Painter {
    ImDrawList* list;
    ImU32 ink;
    float unit; // 元の 1 画素に当たる長さ
    float pen;  // 線の太さ（元は 2）

    void Line(float x0, float y0, float x1, float y1, float thickness = 0.0f) const {
        list->AddLine(ImVec2(x0, y0), ImVec2(x1, y1), ink, thickness > 0.0f ? thickness : pen);
    }
    // GDI の Ellipse / Rectangle と同じく、左上と右下で指定する。
    void Ellipse(float l, float t, float r, float b, bool filled) const {
        const ImVec2 center((l + r) * 0.5f, (t + b) * 0.5f), radius((r - l) * 0.5f, (b - t) * 0.5f);
        if (filled)
            list->AddEllipseFilled(center, radius, ink);
        list->AddEllipse(center, radius, ink, 0.0f, 0, pen);
    }
    void Rect(float l, float t, float r, float b, bool filled) const {
        if (filled)
            list->AddRectFilled(ImVec2(l, t), ImVec2(r, b), ink);
        list->AddRect(ImVec2(l, t), ImVec2(r, b), ink, 0.0f, 0, pen);
    }
    // GDI の RoundRect（角の楕円径 diameter）と同じ。
    void RoundRect(float l, float t, float r, float b, float diameter, bool filled) const {
        if (filled)
            list->AddRectFilled(ImVec2(l, t), ImVec2(r, b), ink, diameter * 0.5f);
        list->AddRect(ImVec2(l, t), ImVec2(r, b), ink, diameter * 0.5f, 0, pen);
    }
    void Polygon(const ImVec2* points, int count, bool filled) const {
        if (filled) {
            // へこんだ多角形の塗りは頂点の回る向きが決まっているので、逆なら並べ直す。
            float area = 0.0f;
            for (int i = 0; i < count; ++i) {
                const ImVec2& a = points[i];
                const ImVec2& b = points[(i + 1) % count];
                area += a.x * b.y - b.x * a.y;
            }
            ImVec2 ordered[8];
            for (int i = 0; i < count && i < 8; ++i)
                ordered[i] = area > 0.0f ? points[i] : points[count - 1 - i];
            list->AddConcavePolyFilled(ordered, count < 8 ? count : 8, ink);
        }
        list->AddPolyline(points, count, ink, ImDrawFlags_Closed, pen);
    }
    // 楕円の弧。角度は画面の見た目どおり（0 = 右、90 = 上）で、from から to へ反時計回り。
    void Arc(float cx, float cy, float rx, float ry, float fromDegrees, float toDegrees) const {
        const int steps = 24;
        list->PathClear();
        for (int i = 0; i <= steps; ++i) {
            const float a =
                (fromDegrees + (toDegrees - fromDegrees) * i / steps) * kPi / 180.0f;
            list->PathLineTo(ImVec2(cx + std::cos(a) * rx, cy - std::sin(a) * ry));
        }
        list->PathStroke(ink, 0, pen);
    }
    // 点線（元は幅 1 の点線のペン）。
    void DottedLine(float x0, float y0, float x1, float y1) const {
        const float length = std::sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
        const float step = 1.5f * unit;
        for (float at = 0.0f; at < length; at += 2.0f * step) {
            const float end = at + step < length ? at + step : length;
            Line(x0 + (x1 - x0) * at / length, y0 + (y1 - y0) * at / length,
                 x0 + (x1 - x0) * end / length, y0 + (y1 - y0) * end / length, unit * 1.2f);
        }
    }
};

// ---- Lucide のアイコン ---------------------------------------------------------
// 形は Lucide 1.72.0（ISC License。port/third_party/lucide-1.72.0）。SVG を
// port/tools/make_lucide_icons.py で折れ線の表（lucide_icons.inc）にしたものを描く。
struct LucidePoint {
    float x, y;
};
struct LucideStroke {
    int first, count; // kLucidePoints の範囲
    bool closed;
};
struct LucideIcon {
    const char* name;
    int first, count; // kLucideStrokes の範囲
};
#include "lucide_icons.inc"

const LucideIcon* FindLucide(const char* name) {
    for (const LucideIcon& icon : kLucideIcons)
        if (std::strcmp(icon.name, name) == 0)
            return &icon;
    return nullptr;
}

// アイコンごとに使う Lucide の形。state で形が変わるもの（Projection / Background）は 2 つ目を使う。
const char* LucideName(Glyph glyph, bool state) {
    switch (glyph) {
    case Glyph::Focus: return "crosshair";
    case Glyph::Physics: return "atom";
    case Glyph::Play: return "play";
    case Glyph::Reset: return "rotate-ccw";
    case Glyph::List: return "list";
    case Glyph::Save: return "save";
    case Glyph::Single: return "mouse-pointer-2";
    case Glyph::Box: return "square-dashed";
    case Glyph::Circle: return "circle-dashed";
    case Glyph::Vertex: return "vector-square";
    case Glyph::Face: return "triangle";
    case Glyph::Bone: return "bone";
    case Glyph::Rigid: return "pill";
    case Glyph::Joint: return "link";
    case Glyph::Move: return "move";
    case Glyph::Rotate: return "rotate-3d";
    case Glyph::Projection: return state ? "box" : "square"; // パースは立体、正投影は平らな四角
    case Glyph::Background: return state ? "moon" : "sun";   // 黒背景は月、白背景は太陽
    case Glyph::Quad: return "grid-2x2";
    case Glyph::FaceCam: return "scan-face";
    case Glyph::MeshClash: return "squares-intersect";
    case Glyph::RigidContact: return "blend";
    case Glyph::Theme: return "palette";
    case Glyph::Preferences: return "settings";
    }
    return nullptr;
}

// center を中心に、24×24 の枠のうち絵のある 20×20 が、半幅 half の箱に入る大きさで描く。
bool DrawLucide(ImDrawList* list, const char* name, ImVec2 center, float half, ImU32 ink) {
    const LucideIcon* icon = name != nullptr ? FindLucide(name) : nullptr;
    if (icon == nullptr)
        return false;
    const float scale = half * 2.0f / 20.0f;
    const float thickness = 2.0f * scale;
    ImVec2 points[256];
    for (int s = icon->first; s < icon->first + icon->count; ++s) {
        const LucideStroke& stroke = kLucideStrokes[s];
        const int n = stroke.count < 256 ? stroke.count : 256;
        for (int i = 0; i < n; ++i) {
            const LucidePoint& q = kLucidePoints[stroke.first + i];
            points[i] = ImVec2(center.x + (q.x - 12.0f) * scale, center.y + (q.y - 12.0f) * scale);
        }
        list->AddPolyline(points, n, ink, stroke.closed ? ImDrawFlags_Closed : 0, thickness);
        if (!stroke.closed) { // 線の端を丸く（Lucide は stroke-linecap: round）
            list->AddCircleFilled(points[0], thickness * 0.5f, ink, 8);
            list->AddCircleFilled(points[n - 1], thickness * 0.5f, ink, 8);
        }
    }
    return true;
}

} // namespace

void DrawGlyph(ImDrawList* list, Glyph glyph, ImVec2 center, float half, ImU32 ink, bool state) {
    // いまのアイコンは Lucide の形。下の手描きの形は、Lucide に無いときの予備。
    if (DrawLucide(list, LucideName(glyph, state), center, half, ink))
        return;
    const float cx = center.x, cy = center.y, w = half, h = half;
    const float u = 1.0f; // 元の式の「1 画素」
    const Painter p{list, ink, u, 2.0f * u};

    switch (glyph) {
    case Glyph::Physics: // 跳ねるボール
        p.Ellipse(cx - w / 2, cy - h, cx + w / 2, cy, true);
        p.Line(cx - w, cy + h, cx + w, cy + h);
        break;
    case Glyph::Play: {
        const ImVec2 tri[] = {{cx - w / 2, cy - h}, {cx + w, cy}, {cx - w / 2, cy + h}};
        p.Polygon(tri, 3, true);
        break;
    }
    case Glyph::Reset: { // 巻き戻しの矢印（元は 3 本の弧を重ねて 1 周させ、左に矢じり）
        p.Arc(cx, cy, w, h, 0.0f, 360.0f);
        const ImVec2 head[] = {{cx - w, cy - 2 * u}, {cx - w - 5 * u, cy + 5 * u},
                               {cx - w + 5 * u, cy + 5 * u}};
        p.Polygon(head, 3, true);
        break;
    }
    case Glyph::List: // 箇条書き
        for (int row = 0; row < 3; ++row) {
            const float y = cy - h / 2 + row * (h / 2);
            p.Ellipse(cx - w, y - 2 * u, cx - w + 4 * u, y + 2 * u, true);
            p.Line(cx - w / 2, y, cx + w, y);
        }
        break;
    case Glyph::Save:
        p.Rect(cx - w, cy - h, cx + w, cy + h, false);
        p.Rect(cx - w / 2, cy - h, cx + w / 2, cy - h / 4, true);
        break;
    case Glyph::Focus: // 照準
        p.Ellipse(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, false);
        p.Line(cx - w, cy, cx - w / 3, cy);
        p.Line(cx + w / 3, cy, cx + w, cy);
        p.Line(cx, cy - h, cx, cy - h / 3);
        p.Line(cx, cy + h / 3, cx, cy + h);
        break;
    case Glyph::Single: { // 矢印カーソル
        const ImVec2 points[] = {{cx - w / 2, cy - h},     {cx - w / 2, cy + h},
                                 {cx, cy + h / 3},         {cx + w / 3, cy + h},
                                 {cx + w / 2, cy + h / 2}, {cx + w / 8, cy},
                                 {cx + w / 2, cy - h / 4}};
        p.Polygon(points, 7, true);
        break;
    }
    case Glyph::Box:
        p.DottedLine(cx - w, cy - h, cx + w, cy - h);
        p.DottedLine(cx + w, cy - h, cx + w, cy + h);
        p.DottedLine(cx + w, cy + h, cx - w, cy + h);
        p.DottedLine(cx - w, cy + h, cx - w, cy - h);
        break;
    case Glyph::Circle: {
        const int dots = 20;
        for (int i = 0; i < dots; ++i) {
            const float a0 = 2.0f * kPi * i / dots, a1 = a0 + kPi / dots;
            p.Line(cx + std::cos(a0) * w, cy + std::sin(a0) * h, cx + std::cos(a1) * w,
                   cy + std::sin(a1) * h, u * 1.2f);
        }
        break;
    }
    case Glyph::Vertex: {
        const float r = 2 * u;
        const float ox[] = {-w / 2, w / 2, -w / 2, w / 2, 0.0f};
        const float oy[] = {-h / 2, -h / 2, h / 2, h / 2, 0.0f};
        for (int i = 0; i < 5; ++i)
            p.Ellipse(cx + ox[i] - r, cy + oy[i] - r, cx + ox[i] + r, cy + oy[i] + r, true);
        break;
    }
    case Glyph::Face: {
        const ImVec2 points[] = {{cx, cy - h},
                                 {cx + w, cy - h / 4},
                                 {cx + w * 2 / 3, cy + h},
                                 {cx - w * 2 / 3, cy + h},
                                 {cx - w, cy - h / 4}};
        p.Polygon(points, 5, true);
        break;
    }
    case Glyph::Bone: // 丸・棒・丸
        p.Ellipse(cx - w, cy + h / 3, cx - w / 3, cy + h, true);
        p.Ellipse(cx + w / 3, cy - h, cx + w, cy - h / 3, true);
        p.Line(cx - w / 2, cy + h / 2, cx + w / 2, cy - h / 2, 4 * u);
        break;
    case Glyph::Rigid: // カプセル
        list->AddRect(ImVec2(cx - w, cy - h / 2), ImVec2(cx + w, cy + h / 2), ink, h / 2, 0, p.pen);
        break;
    case Glyph::Joint: { // 2 点を結ぶばね
        p.Ellipse(cx - w, cy - 3 * u, cx - w + 6 * u, cy + 3 * u, true);
        p.Ellipse(cx + w - 6 * u, cy - 3 * u, cx + w, cy + 3 * u, true);
        ImVec2 spring[6];
        spring[0] = ImVec2(cx - w + 6 * u, cy);
        for (int i = 0; i < 4; ++i)
            spring[1 + i] = ImVec2(cx - w + 8 * u + i * 4 * u, cy + ((i % 2) ? h / 2 : -h / 2));
        spring[5] = ImVec2(cx + w - 6 * u, cy);
        list->AddPolyline(spring, 6, ink, 0, p.pen);
        break;
    }
    case Glyph::Move: { // 十字矢印
        p.Line(cx - w, cy, cx + w, cy);
        p.Line(cx, cy - h, cx, cy + h);
        const ImVec2 right[] = {{cx + w, cy}, {cx + w - 5 * u, cy - 4 * u}, {cx + w - 5 * u, cy + 4 * u}};
        const ImVec2 left[] = {{cx - w, cy}, {cx - w + 5 * u, cy - 4 * u}, {cx - w + 5 * u, cy + 4 * u}};
        const ImVec2 up[] = {{cx, cy - h}, {cx - 4 * u, cy - h + 5 * u}, {cx + 4 * u, cy - h + 5 * u}};
        const ImVec2 down[] = {{cx, cy + h}, {cx - 4 * u, cy + h - 5 * u}, {cx + 4 * u, cy + h - 5 * u}};
        p.Polygon(right, 3, true);
        p.Polygon(left, 3, true);
        p.Polygon(up, 3, true);
        p.Polygon(down, 3, true);
        break;
    }
    case Glyph::Rotate: { // 右→上、左→下の 2 本の弧と、右の矢じり
        p.Arc(cx, cy, w, h, 0.0f, 90.0f);
        p.Arc(cx, cy, w, h, 180.0f, 270.0f);
        const ImVec2 head[] = {{cx + w, cy + 2 * u}, {cx + w - 5 * u, cy - 5 * u},
                               {cx + w + 5 * u, cy - 5 * u}};
        p.Polygon(head, 3, true);
        break;
    }
    case Glyph::Projection: // パースなら台形、正投影なら長方形（state = パース）
        if (state) {
            const ImVec2 points[] = {{cx - w / 2, cy - h}, {cx + w / 2, cy - h},
                                     {cx + w, cy + h}, {cx - w, cy + h}};
            p.Polygon(points, 4, false);
        } else {
            p.Rect(cx - w * 3 / 4, cy - h, cx + w * 3 / 4, cy + h, false);
        }
        break;
    case Glyph::Background: // 半分だけ塗る。黒背景（state）なら右、そうでなければ左
        p.Rect(cx - w, cy - h, cx + w, cy + h, false);
        if (state)
            p.Rect(cx, cy - h + u, cx + w - u, cy + h - u, true);
        else
            p.Rect(cx - w + u, cy - h + u, cx, cy + h - u, true);
        break;
    case Glyph::Quad: // 田の字
        p.Rect(cx - w, cy - h, cx + w, cy + h, false);
        p.Line(cx, cy - h, cx, cy + h);
        p.Line(cx - w, cy, cx + w, cy);
        break;
    case Glyph::FaceCam: { // 顔と両目と口
        p.Ellipse(cx - w, cy - h, cx + w, cy + h, false);
        p.Ellipse(cx - w / 2 - 2 * u, cy - h / 4 - 2 * u, cx - w / 2 + 2 * u, cy - h / 4 + 2 * u, true);
        p.Ellipse(cx + w / 2 - 2 * u, cy - h / 4 - 2 * u, cx + w / 2 + 2 * u, cy - h / 4 + 2 * u, true);
        // 口: 箱 (cx - w/2, cy - h/4)〜(cx + w/2, cy + h*2/3) の楕円の下側。
        const float mouthY = (cy - h / 4 + cy + h * 2 / 3) * 0.5f;
        const float mouthRy = (h * 2 / 3 + h / 4) * 0.5f;
        // 元は高さ cy + h/5 の左右の点を結ぶ弧なので、その角度から角度まで。
        const float sine = (cy + h / 5 - mouthY) / mouthRy;
        const float angle = std::asin(sine < -1.0f ? -1.0f : (sine > 1.0f ? 1.0f : sine)) * 180.0f / kPi;
        p.Arc(cx, mouthY, w / 2, mouthRy, 180.0f + angle, 360.0f - angle);
        break;
    }
    case Glyph::MeshClash: { // 寝た板を、立てた板が貫く。貫いた所を塗る
        const ImVec2 floor[] = {{cx - w, cy + h / 3}, {cx - w / 3, cy - h / 4},
                                {cx + w, cy - h / 4}, {cx + w / 3, cy + h / 3}};
        p.Polygon(floor, 4, false);
        p.Rect(cx - w / 5, cy - h, cx + w / 5, cy + h, false);
        p.Rect(cx - w / 5, cy - h / 4, cx + w / 5, cy + h / 3, true);
        break;
    }
    case Glyph::RigidContact: // 重なった 2 つの球と、接した所の点
        p.Ellipse(cx - w, cy - h * 2 / 3, cx + w / 4, cy + h * 2 / 3, false);
        p.Ellipse(cx - w / 4, cy - h * 2 / 3, cx + w, cy + h * 2 / 3, false);
        p.Ellipse(cx - 3 * u, cy - 3 * u, cx + 3 * u, cy + 3 * u, true);
        break;
    case Glyph::Theme: { // 色見本: 2×2 の角丸の四角。左上と右下だけ塗る（配色の切り替え）
        const float g = std::floor(w / 5) > 1 ? std::floor(w / 5) : 1;
        p.RoundRect(cx + g / 2, cy - h, cx + w, cy - g / 2, 4 * u, false);
        p.RoundRect(cx - w, cy + g / 2, cx - g / 2, cy + h, 4 * u, false);
        p.RoundRect(cx - w, cy - h, cx - g / 2, cy - g / 2, 4 * u, true);
        p.RoundRect(cx + g / 2, cy + g / 2, cx + w, cy + h, 4 * u, true);
        break;
    }
    case Glyph::Preferences: { // 歯車: 8 本の歯と、真ん中の穴
        const float outer = w, inner = w * 0.62f;
        for (int i = 0; i < 8; ++i) {
            const float a = kPi * 2.0f * static_cast<float>(i) / 8.0f;
            p.Line(cx + std::cos(a) * inner, cy + std::sin(a) * inner, cx + std::cos(a) * outer,
                   cy + std::sin(a) * outer, 3.0f * u);
        }
        p.Ellipse(cx - inner, cy - inner, cx + inner, cy + inner, false);
        p.Ellipse(cx - w * 0.22f, cy - w * 0.22f, cx + w * 0.22f, cy + w * 0.22f, false);
        break;
    }
    }
}

} // namespace mdsui

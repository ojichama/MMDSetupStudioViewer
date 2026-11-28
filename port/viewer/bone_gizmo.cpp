#include "bone_gizmo.hpp"

#include "ui_theme.hpp"

#include <algorithm>
#include <cmath>

namespace mdsviewer {

namespace {

constexpr float kRadiusPx = 70.0f;   // 輪の半径（倍率 1 のとき）
constexpr float kAxisReach = 1.4f;   // 移動の矢印の長さ（輪の半径に対して）
constexpr float kArrowLengthPx = 16.0f;
constexpr float kArrowHalfWidthPx = 6.5f;
constexpr int kRingSegments = 64;

struct Point {
    ImVec2 screen;
    bool visible;
};

Point Project(const GizmoView& view, const float p[3]) {
    const float (*m)[4] = view.viewProjection;
    const float x = p[0] * m[0][0] + p[1] * m[1][0] + p[2] * m[2][0] + m[3][0];
    const float y = p[0] * m[0][1] + p[1] * m[1][1] + p[2] * m[2][1] + m[3][1];
    const float w = p[0] * m[0][3] + p[1] * m[1][3] + p[2] * m[2][3] + m[3][3];
    Point out{};
    out.visible = w > 0.01f;
    if (out.visible)
        out.screen = ImVec2(view.position.x + (x / w * 0.5f + 0.5f) * view.size.x,
                            view.position.y + (0.5f - y / w * 0.5f) * view.size.y);
    return out;
}

float DistanceToSegment(ImVec2 p, ImVec2 a, ImVec2 b) {
    const float dx = b.x - a.x, dy = b.y - a.y;
    const float length2 = dx * dx + dy * dy;
    float t = length2 > 1e-6f ? ((p.x - a.x) * dx + (p.y - a.y) * dy) / length2 : 0.0f;
    t = std::clamp(t, 0.0f, 1.0f);
    const float qx = a.x + dx * t, qy = a.y + dy * t;
    return std::sqrt((p.x - qx) * (p.x - qx) + (p.y - qy) * (p.y - qy));
}

// ギズモを 1 つのビューに置いたときの形。
struct Layout {
    bool ok = false;
    Point origin;
    float length = 0.0f;  // 輪の半径（モデルの長さ）
    float forward[3]{};   // カメラの奥の向き（モデルの座標）
};

Layout Place(const mdssim::BoneGizmo& gizmo, const GizmoView& view) {
    Layout layout;
    layout.origin = Project(view, gizmo.origin);
    if (!layout.origin.visible)
        return layout;
    // ボーンの所で、モデルの長さ 1 が画面で何画素になるか（カメラの上の向きへ 1 動かして測る）。
    const float above[3] = {gizmo.origin[0] + view.up[0], gizmo.origin[1] + view.up[1],
                            gizmo.origin[2] + view.up[2]};
    const Point top = Project(view, above);
    if (!top.visible)
        return layout;
    const float pixelsPerUnit = std::sqrt((top.screen.x - layout.origin.screen.x) *
                                              (top.screen.x - layout.origin.screen.x) +
                                          (top.screen.y - layout.origin.screen.y) *
                                              (top.screen.y - layout.origin.screen.y));
    if (pixelsPerUnit < 1e-4f)
        return layout;
    const float radiusPx =
        std::min(mdsui::Sc(kRadiusPx), std::min(view.size.x, view.size.y) * 0.5f * 0.55f);
    layout.length = radiusPx / pixelsPerUnit;
    // 左手系: 右 × 上 = 奥。
    layout.forward[0] = view.right[1] * view.up[2] - view.right[2] * view.up[1];
    layout.forward[1] = view.right[2] * view.up[0] - view.right[0] * view.up[2];
    layout.forward[2] = view.right[0] * view.up[1] - view.right[1] * view.up[0];
    layout.ok = true;
    return layout;
}

float Depth(const Layout& layout, const float v[3]) {
    return v[0] * layout.forward[0] + v[1] * layout.forward[1] + v[2] * layout.forward[2];
}

void RingPoint(const mdssim::BoneGizmo& gizmo, const Layout& layout, int axis, int segment,
               float offset[3], float point[3]) {
    const float* u = gizmo.axis[(axis + 1) % 3];
    const float* v = gizmo.axis[(axis + 2) % 3];
    const float t = 6.2831853f * static_cast<float>(segment) / kRingSegments;
    const float cs = std::cos(t) * layout.length, sn = std::sin(t) * layout.length;
    for (int c = 0; c < 3; ++c) {
        offset[c] = u[c] * cs + v[c] * sn;
        point[c] = gizmo.origin[c] + offset[c];
    }
}

// マウスの下の、掴める部分（0 = なし）。距離に、部分ごとの不利を足した値が最小のものを採る。
int HitTest(const mdssim::BoneGizmo& gizmo, const GizmoView& view, ImVec2 mouse) {
    const Layout layout = Place(gizmo, view);
    if (!layout.ok)
        return 0;
    const float px = mdsui::Sc(1.0f);
    int best = 0;
    float bestScore = 1e30f;
    const auto offer = [&](float distance, float reach, float penalty, int part) {
        if (distance <= reach && distance + penalty < bestScore) {
            bestScore = distance + penalty;
            best = part;
        }
    };
    if (gizmo.movable) {
        for (int a = 0; a < 3; ++a) {
            float ringEnd[3], tip[3];
            for (int c = 0; c < 3; ++c) {
                ringEnd[c] = gizmo.origin[c] + gizmo.axis[a][c] * layout.length;
                tip[c] = gizmo.origin[c] + gizmo.axis[a][c] * layout.length * kAxisReach;
            }
            const Point r = Project(view, ringEnd), p = Project(view, tip);
            if (!r.visible || !p.visible)
                continue;
            const float sx = p.screen.x - layout.origin.screen.x, sy = p.screen.y - layout.origin.screen.y;
            if (sx * sx + sy * sy < 14.0f * 14.0f * px * px)
                continue; // こちらを向いて点になっている
            offer(DistanceToSegment(mouse, r.screen, p.screen), 14.0f * px, 0.0f, 10 + a);
            offer(DistanceToSegment(mouse, layout.origin.screen, r.screen), 9.0f * px, 4.0f * px, 10 + a);
        }
    }
    if (gizmo.rotatable) {
        for (int a = 0; a < (gizmo.axisLimited ? 1 : 3); ++a) { // 軸制限なら、その軸の輪だけ
            const float facing = std::fabs(Depth(layout, gizmo.axis[a]));
            if (facing < 0.1f)
                continue; // 真横から見えて線になっている
            const float slant = (1.0f - facing) * 4.0f * px;
            Point previous{};
            for (int segment = 0; segment <= kRingSegments; ++segment) {
                float offset[3], point[3];
                RingPoint(gizmo, layout, a, segment, offset, point);
                const Point p = Project(view, point);
                if (segment > 0 && p.visible && previous.visible) {
                    const bool front = Depth(layout, offset) <= 0.0f;
                    offer(DistanceToSegment(mouse, previous.screen, p.screen), (front ? 10.0f : 6.0f) * px,
                          slant + (front ? 0.0f : 6.0f * px), 4 + a);
                }
                previous = p;
            }
        }
    }
    return best;
}

ImU32 WithAlpha(ImU32 color, unsigned alpha) {
    return (color & ~IM_COL32_A_MASK) | (static_cast<ImU32>(std::min(alpha, 255u)) << IM_COL32_A_SHIFT);
}

} // namespace

BoneGizmoTool::Result BoneGizmoTool::Update(const mdssim::BoneGizmo* gizmo, const GizmoView& view,
                                            bool hovered) {
    Result result;
    const ImGuiIO& io = ImGui::GetIO();
    if (gizmo == nullptr) {
        hover_ = grabbed_ = 0;
        return result;
    }
    if (grabbed_ != 0) {
        if (!io.MouseDown[ImGuiMouseButton_Left]) {
            grabbed_ = 0; // 離した
        } else {
            // 動かす量は、マウスの上下の動きで決まる（MMD の決まり。上へ引くと正の向き）。
            // Z 軸の移動だけは向きが逆（コアの ApplyLocalAxisBoneMove と同じ）。
            const float dy = -io.MouseDelta.y;
            if (grabbed_ >= 10) {
                const float step = io.KeyShift ? 0.5f : (io.KeyCtrl ? 0.005f : 0.05f);
                result.moveAxis = grabbed_ - 10;
                result.distance = (grabbed_ == 12 ? -dy : dy) * step;
            } else {
                // コアは 1 画素あたり 0.005 を「四元数の半分の角度」として使うので、実際の回転は
                // その 2 倍（0.01 ラジアン）。Shift で 5 倍、Ctrl で 0.1 倍。
                const float scale = io.KeyShift ? 5.0f : (io.KeyCtrl ? 0.1f : 1.0f);
                result.rotateAxis = grabbed_ - 4;
                result.radians = dy * 0.01f * scale;
            }
            return result;
        }
    }
    hover_ = hovered && !io.MouseDown[ImGuiMouseButton_Right] && !io.MouseDown[ImGuiMouseButton_Middle]
                 ? HitTest(*gizmo, view, io.MousePos)
                 : 0;
    if (hover_ != 0 && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        grabbed_ = hover_;
        result.started = true;
    }
    return result;
}

void BoneGizmoTool::Draw(ImDrawList* list, const mdssim::BoneGizmo& gizmo,
                         const GizmoView& view) const {
    const Layout layout = Place(gizmo, view);
    if (!layout.ok)
        return;
    list->PushClipRect(view.position, ImVec2(view.position.x + view.size.x, view.position.y + view.size.y),
                       true);
    static const ImU32 kAxisColor[3] = {IM_COL32(0xFF, 0x48, 0x48, 0xFF), IM_COL32(0x48, 0xE8, 0x48, 0xFF),
                                        IM_COL32(0x48, 0x90, 0xFF, 0xFF)};
    const ImU32 kHot = IM_COL32(0xFF, 0xE0, 0x40, 0xFF);
    const float px = mdsui::Sc(1.0f);
    const float baseWidth = 2.5f * px, hotWidth = 4.5f * px, outline = 1.0f * px;
    const int hot = Hot();
    const bool dragging = grabbed_ != 0;
    const auto outlined = [&](ImVec2 a, ImVec2 b, float width, ImU32 color) {
        list->AddLine(a, b, WithAlpha(IM_COL32(0, 0, 0, 0), ((color >> IM_COL32_A_SHIFT) & 0xFF) * 3 / 5),
                      width + outline * 2.0f);
        list->AddLine(a, b, color, width);
    };

    // 奥から手前の順に重ねる: 輪の奥の側 → 矢印 → 輪の手前の側 → 光っている部分。
    for (int pass = 0; pass < 4; ++pass) {
        if (gizmo.rotatable && pass != 1) {
            for (int a = 0; a < (gizmo.axisLimited ? 1 : 3); ++a) {
                const bool isHot = hot == 4 + a;
                if ((pass == 3) != isHot)
                    continue;
                const float facing = std::fabs(Depth(layout, gizmo.axis[a]));
                unsigned alpha = facing < 0.1f ? 0x50u : 0xFFu; // 線になった輪は控えめに
                if (dragging && !isHot)
                    alpha = 0x40u;
                Point previous{};
                for (int segment = 0; segment <= kRingSegments; ++segment) {
                    float offset[3], point[3];
                    RingPoint(gizmo, layout, a, segment, offset, point);
                    const Point p = Project(view, point);
                    if (segment > 0 && p.visible && previous.visible) {
                        const bool front = Depth(layout, offset) <= 0.0f;
                        if (isHot)
                            outlined(previous.screen, p.screen, hotWidth, front ? kHot : WithAlpha(kHot, 0xA0u));
                        else if (front && pass == 2)
                            outlined(previous.screen, p.screen, baseWidth, WithAlpha(kAxisColor[a], alpha));
                        else if (!front && pass == 0)
                            list->AddLine(previous.screen, p.screen,
                                          WithAlpha(kAxisColor[a], alpha * 2u / 5u), baseWidth * 0.7f);
                    }
                    previous = p;
                }
            }
        }
        if (gizmo.movable && (pass == 1 || pass == 3)) {
            for (int a = 0; a < 3; ++a) {
                const bool isHot = hot == 10 + a;
                if ((pass == 3) != isHot)
                    continue;
                float tip3[3];
                for (int c = 0; c < 3; ++c)
                    tip3[c] = gizmo.origin[c] + gizmo.axis[a][c] * layout.length * kAxisReach;
                const Point tip = Project(view, tip3);
                if (!tip.visible)
                    continue;
                const ImVec2 o = layout.origin.screen;
                const float dx = tip.screen.x - o.x, dy = tip.screen.y - o.y;
                const float length = std::sqrt(dx * dx + dy * dy);
                if (length < 3.0f)
                    continue;
                const float ux = dx / length, uy = dy / length;
                const float arrowLength = std::min(kArrowLengthPx * px, length * 0.5f);
                const float halfWidth = kArrowHalfWidthPx * px * (isHot ? 1.25f : 1.0f);
                const ImVec2 base(tip.screen.x - ux * arrowLength, tip.screen.y - uy * arrowLength);
                unsigned alpha = 0xFFu;
                if (length < 14.0f * px || (dragging && !isHot))
                    alpha = 0x50u;
                const ImU32 color = isHot ? kHot : WithAlpha(kAxisColor[a], alpha);
                outlined(o, base, isHot ? hotWidth : baseWidth, color);
                const float edge = outline * 1.6f;
                list->AddTriangleFilled(
                    {tip.screen.x + ux * edge, tip.screen.y + uy * edge},
                    {base.x - uy * (halfWidth + edge), base.y + ux * (halfWidth + edge)},
                    {base.x + uy * (halfWidth + edge), base.y - ux * (halfWidth + edge)},
                    WithAlpha(IM_COL32(0, 0, 0, 0), alpha * 3u / 5u));
                list->AddTriangleFilled(tip.screen, {base.x - uy * halfWidth, base.y + ux * halfWidth},
                                        {base.x + uy * halfWidth, base.y - ux * halfWidth}, color);
            }
        }
    }
    list->PopClipRect();
}

} // namespace mdsviewer

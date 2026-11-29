// ===========================================================================
// モデルのシェーダーの Metal 版（MSL）。model.vert.hlsl / model.frag.hlsl と同じ内容。
// 注意: まだ Mac で一度も動かしていない（この PC ではコンパイルもできない）。
// SDL_GPU の Metal の決まり: ユニフォームは buffer(0) から、頂点は stage_in。
// ===========================================================================
#pragma once
#include <string>

namespace mdsviewer {

#include "look_msl.inc"

inline const char kModelVertexMsl[] = R"msl(
#include <metal_stdlib>
using namespace metal;

struct Frame {
    float4x4 viewProjection;
    float4 cameraRight;
    float4 cameraUp;
    float4 eyePosition;
    float4 toLight;
    float4 toonHorizontal;
    float4 specular;
    float4 ownEdge;
};
struct Input {
    float3 position [[attribute(0)]];
    float3 normal [[attribute(1)]];
    float2 uv [[attribute(2)]];
    float4 uv1 [[attribute(3)]];
};
struct Output {
    float4 position [[position]];
    float2 uv;
    float2 subUv;
    float2 toonUv;
    float2 sphereUv;
    float3 specular;
    float3 normal;
    float3 toEye;
};

vertex Output main0(Input input [[stage_in]], constant Frame& frame [[buffer(0)]]) {
    Output output;
    float3 n = normalize(input.normal);
    float3 position = input.position;
    if (frame.ownEdge.x > 0.5)
        position += n * (frame.ownEdge.y * 0.0004 * distance(position, frame.eyePosition.xyz));
    output.position = frame.viewProjection * float4(position, 1.0);
    output.uv = input.uv;
    output.subUv = input.uv1.xy;
    output.normal = n;
    output.toEye = frame.eyePosition.xyz - input.position;
    output.toonUv = float2(dot(n, frame.toonHorizontal.xyz) * 0.5 + 0.5,
                           0.5 - 0.5 * dot(n, frame.toLight.xyz));
    output.sphereUv = float2(dot(n, frame.cameraRight.xyz) * 0.5 + 0.5,
                             0.5 - 0.5 * dot(n, frame.cameraUp.xyz));
    float3 toEye = normalize(frame.eyePosition.xyz - input.position);
    float3 halfway = normalize(frame.toLight.xyz + toEye);
    float shine = max(dot(n, halfway), 0.0);
    output.specular = shine > 0.0 ? frame.specular.rgb * pow(shine, frame.specular.a)
                                  : float3(0.0);
    return output;
}
)msl";

// 質感の計算式（look_msl.inc）を差し込んで、1 つの文にする。
inline const char* ModelFragmentMsl() {
    static const std::string text =
        std::string(R"msl(
#include <metal_stdlib>
using namespace metal;
)msl") +
        kMslLookDefines +
        std::string(R"msl(
struct Material {
    float4 color; float4 switches; float4 toLight; float4 specular; float4 shade;
    float4 shadowColor; float4 shine; float4 rim; float4 extra; float4 edgeColor; float4 sss;
    float4 sssColor; float4 eyeTime; float4 cameraRight; float4 cameraUp; float4 through;
    float4 headFront; float4 headUp; float4 headRight; float4 headCenter;
    float4x4 lightMatrix; float4 shadowInfo;
    float4 lookData[LOOK_DATA_VECTORS];
    float4 fakeU; float4 fakeV; float4 fakeD; float4 fakeFront;
};
struct Input {
    float4 position [[position]];
    float2 uv;
    float2 subUv;
    float2 toonUv;
    float2 sphereUv;
    float3 specular;
    float3 normal;
    float3 toEye;
};

)msl") +
        kMslLookLibrary +
        std::string(R"msl(// 影の画像の奥行き（model.frag.hlsl の ShadowDepth と同じ）。
float ShadowDepth(constant Material& m, texture2d<float, access::read> shadowMap, float2 at) {
    float2 spot = at * m.shadowInfo.z - 0.5;
    float2 cell = floor(spot);
    float2 f = spot - cell;
    int last = int(m.shadowInfo.z) - 1;
    int2 low = clamp(int2(cell), int2(0), int2(last));
    int2 high = clamp(int2(cell) + int2(1), int2(0), int2(last));
    float top = mix(shadowMap.read(uint2(low.x, low.y)).r, shadowMap.read(uint2(high.x, low.y)).r, f.x);
    float bottom = mix(shadowMap.read(uint2(low.x, high.y)).r, shadowMap.read(uint2(high.x, high.y)).r, f.x);
    return mix(top, bottom, f.y);
}

// 落ち影の外なら 1（model.frag.hlsl の ShadowTerm と同じ）。
float ShadowTerm(constant Material& m, texture2d<float, access::read> shadowMap, float3 P, float soft, thread float& inside) {
    float4 z = m.lightMatrix * float4(P, 1.0);
    z /= z.w;
    float2 at = float2(1.0 + z.x, 1.0 - z.y) * 0.5;
    inside = any(saturate(at) != at) ? 0.0 : 1.0;
    float gain = m.shadowInfo.x > 1.5 ? 8000.0 * at.y : 1500.0;
    float open = 0.0;
    if (soft > 0.0) {
        const float2 spots[12] = {
            float2(0.0, 0.35), float2(0.303, -0.175), float2(-0.303, -0.175), float2(0.6, 0.0), float2(0.185, 0.571),
            float2(-0.485, 0.353), float2(-0.485, -0.353), float2(0.185, -0.571), float2(0.707, 0.707),
            float2(-0.966, 0.259), float2(-0.259, -0.966), float2(0.966, -0.259) };
        float gap = 0.0;
        float hits = 0.0;
        for (int i = 0; i < 12; i++) {
            float behind = z.z - ShadowDepth(m, shadowMap, at + spots[i] * (0.006 * soft));
            float hit = behind * gain > 0.3 ? 1.0 : 0.0;
            gap += behind * hit;
            hits += hit;
        }
        float reach = saturate(gap / max(hits, 1.0) * 120.0) * 0.006 * soft + 0.00025;
        for (int j = 0; j < 12; j++)
            open += (1.0 - saturate(max(z.z - ShadowDepth(m, shadowMap, at + spots[j] * reach), 0.0) * gain - 0.3)) / 12.0;
    } else {
        open = 1.0 - saturate(max(z.z - ShadowDepth(m, shadowMap, at), 0.0) * gain - 0.3);
    }
    return inside > 0.5 ? open : 1.0;
}

// 影のふちの帯（model.frag.hlsl の LookEdgeBand と同じ）。
float LookEdgeBand(float x, float peak) {
    float t = x < peak ? x / peak : (1.0 - x) / (1.0 - peak);
    return smoothstep(0.0, 1.0, saturate(t));
}

constant float2 kSpots[12] = {
    float2(0.0, 0.35), float2(0.303, -0.175), float2(-0.303, -0.175), float2(0.6, 0.0), float2(0.185, 0.571),
    float2(-0.485, 0.353), float2(-0.485, -0.353), float2(0.185, -0.571), float2(0.707, 0.707),
    float2(-0.966, 0.259), float2(-0.259, -0.966), float2(0.966, -0.259) };

constant float2 kWideSpots[24] = {
    float2(0.144, 0.000), float2(-0.184, 0.169), float2(0.028, -0.322), float2(0.232, 0.303),
    float2(-0.426, -0.075), float2(0.404, -0.257), float2(-0.135, 0.503), float2(-0.258, -0.496),
    float2(0.559, 0.204), float2(-0.582, 0.240), float2(0.280, -0.599), float2(0.207, 0.660),
    float2(-0.624, -0.362), float2(0.733, -0.161), float2(-0.447, 0.636), float2(-0.103, -0.797),
    float2(0.634, 0.534), float2(-0.853, 0.035), float2(0.622, -0.619), float2(-0.042, 0.900),
    float2(-0.592, -0.710), float2(0.938, 0.126), float2(-0.795, 0.553), float2(0.217, -0.965) };

// 面の傾き（model.frag.hlsl の LookSlope と同じ）。
float2 LookSlope(float2 at, float z) {
    float2 ax = dfdx(at), ay = dfdy(at);
    float zx = dfdx(z), zy = dfdy(z);
    float det = ax.x * ay.y - ax.y * ay.x;
    float2 slope = float2(zx * ay.y - ax.y * zy, ax.x * zy - ay.x * zx);
    return abs(det) > 1e-14 ? slope / det : float2(0.0, 0.0);
}

// 落ち影を、決まった広さでぼかして読む（model.frag.hlsl の ShadowWide と同じ）。
float ShadowWide(constant Material& m, texture2d<float, access::read> shadowMap, float3 P, float reach, float2 slope) {
    float4 z = m.lightMatrix * float4(P, 1.0);
    z /= z.w;
    float2 at = float2(1.0 + z.x, 1.0 - z.y) * 0.5;
    if (any(saturate(at) != at))
        return 1.0;
    float gain = m.shadowInfo.x > 1.5 ? 8000.0 * at.y : 1500.0;
    float open = 0.0;
    for (int i = 0; i < 24; ++i) {
        float2 off = kWideSpots[i] * reach;
        float mine = z.z + clamp(dot(off, slope), -0.004, 0.004);
        open += 1.0 - saturate(max(mine - ShadowDepth(m, shadowMap, at + off), 0.0) * gain - 0.3);
    }
    return open / 24.0;
}

// ずらした物が、自分より手前にあるか（model.frag.hlsl の FakeHit と同じ）。隣の 4 画素をならして読む。
float FakeHit(texture2d<float, access::read> fakeMap, float2 at, float mine) {
    int2 last = int2(int(fakeMap.get_width()) - 1, int(fakeMap.get_height()) - 1);
    float2 spot = at - 0.5;
    float2 cell = floor(spot);
    float2 f = spot - cell;
    int2 low = clamp(int2(cell), int2(0, 0), last);
    int2 top = clamp(int2(cell) + int2(1, 1), int2(0, 0), last);
    float a = fakeMap.read(uint2(low.x, low.y)).r < mine ? 1.0 : 0.0;
    float b = fakeMap.read(uint2(top.x, low.y)).r < mine ? 1.0 : 0.0;
    float c = fakeMap.read(uint2(low.x, top.y)).r < mine ? 1.0 : 0.0;
    float d = fakeMap.read(uint2(top.x, top.y)).r < mine ? 1.0 : 0.0;
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

// FakeCover を、広い幅で読む（model.frag.hlsl の FakeCoverWide と同じ）。
float FakeCoverWide(texture2d<float, access::read> fakeMap, float2 at, float mine, float reach, float2 slope) {
    float hit = 0.0;
    for (int i = 0; i < 24; ++i) {
        float2 off = kWideSpots[i] * reach;
        hit += FakeHit(fakeMap, at + off, mine + dot(off, slope));
    }
    return hit / 24.0;
}

// ずらした物が、自分より手前にある割合（model.frag.hlsl の FakeCover と同じ）。reach は画素。
float FakeCover(texture2d<float, access::read> fakeMap, float2 at, float mine, float reach, float2 slope) {
    float hit = FakeHit(fakeMap, at, mine);
    for (int i = 0; i < 12; ++i) {
        float2 off = kSpots[i] * reach;
        hit += FakeHit(fakeMap, at + off, mine + dot(off, slope));
    }
    return hit / 13.0;
}

// 中身は model.frag.hlsl と同じ（調整した見た目・自前の輪郭線を含む）。
static float LookHint(texture2d<float, access::read> image, float x) {
    uint2 size = uint2(image.get_width(), image.get_height());
    float2 spot = float2(x * float(size.x), 0.5 * float(size.y)) - 0.5;
    float2 cell = floor(spot), f = spot - cell;
    uint2 a = uint2(clamp(int2(cell), int2(0), int2(size) - 1)), b = uint2(clamp(int2(cell) + 1, int2(0), int2(size) - 1));
    return mix(mix(image.read(uint2(a.x, a.y)).r, image.read(uint2(b.x, a.y)).r, f.x),
               mix(image.read(uint2(a.x, b.y)).r, image.read(uint2(b.x, b.y)).r, f.x), f.y);
}
fragment float4 main0(Input input, constant Material& m [[buffer(0)]],
                      texture2d<float> toonTexture [[texture(0)]],
                      texture2d<float> baseTexture [[texture(1)]],
                      texture2d<float> sphereTexture [[texture(2)]],
                      sampler toonSampler [[sampler(0)]],
                      sampler baseSampler [[sampler(1)]],
                      sampler sphereSampler [[sampler(2)]])msl") +
        kMslLookArguments +
        std::string(R"msl(,
                      texture2d<float, access::read> throughTexture [[texture(16)]],
                      texture2d<float, access::read> shadowMap [[texture(17)]],
                      texture2d<float, access::read> fakeMap [[texture(18)]],
                      texture2d<float, access::read> lookImage_hint_texture [[texture(19)]]) {
    float4 base = baseTexture.sample(baseSampler, input.uv);
    float4 toon = toonTexture.sample(toonSampler, input.toonUv);
    float4 sphere = sphereTexture.sample(sphereSampler,
                                         m.switches.y > 2.5 ? input.subUv : input.sphereUv);
    float3 toonDark = toonTexture.sample(toonSampler, float2(0.5, 0.98)).rgb;

    if (m.switches.w > 1.5 && m.switches.w < 2.5) {
        float marked = m.color.a;
        if (m.switches.x > 0.5)
            marked *= base.a;
        if (marked < 0.3)
            discard_fragment();
        return float4(0.0);
    }

    if (m.switches.w > 0.5 && m.switches.w < 1.5) {
        float3 traced = m.color.rgb * 0.5;
        float alpha = m.color.a;
        if (m.switches.x > 0.5) {
            traced *= base.rgb;
            alpha *= base.a;
        }
        if (alpha < 1.0 / 255.0)
            discard_fragment();
        return float4(mix(m.edgeColor.rgb, traced, m.extra.w), alpha);
    }

    if (m.switches.z > 0.5) {
        if (look_fake_hide > 0.5)
            discard_fragment(); // 見せない（落とす影の形だけに使う）
        if (look_plane_shadow > 0.5) {
            float planeAmount = m.shade.z * (m.switches.x > 0.5 ? base.a : 1.0);
            return float4(mix(float3(1.0), m.shadowColor.rgb, planeAmount), 1.0);
        }
        float3 L = normalize(m.toLight.xyz);
        float3 N = normalize(input.normal);
        float3 V = normalize(input.toEye);
        float3 P = m.eyeTime.xyz - input.toEye;
        float2 uv = input.uv;
        float lookTime = m.eyeTime.w;
)msl") +
        kMslLookUv +
        std::string(R"msl(        float4 maskA = look_has_mask_texture > 0.5 ? lookImage_mask_texture.sample(lookSampler_mask_texture, uv) : float4(1.0);
        float4 maskB = look_has_mask2_texture > 0.5 ? lookImage_mask2_texture.sample(lookSampler_mask2_texture, uv) : float4(1.0);
)msl") +
        kMslLookNormal +
        std::string(R"msl(        N = normalize(mix(N, L, m.extra.z));
        float toward = saturate(dot(N, V));
        float2 seenN = float2(dot(N, m.cameraRight.xyz), dot(N, m.cameraUp.xyz));
        base = baseTexture.sample(baseSampler, uv);
        float open = 1.0;
        float4 albedo = m.color;
        if (m.switches.x > 0.5)
            albedo *= base;
        if (m.switches.y > 2.5)
            albedo *= sphere;
        else if (m.switches.y > 1.5)
            albedo.rgb += sphere.rgb * m.shine.w;
        else if (m.switches.y > 0.5)
            albedo.rgb *= mix(float3(1.0), sphere.rgb, saturate(m.shine.w));
)msl") +
        kMslLookAlbedo +
        std::string(R"msl(        float facing = dot(N, L) * 0.5 + 0.5;
        float sdfAmount = 0.0;
)msl") +
        kMslLookFacing +
        std::string(R"msl(        float softAt = m.shade.y;
        float edgeAt = 0.0;
        float edgeCut = 1.0;
)msl") +
        kMslLookSoft +
        std::string(R"msl(        float lit = saturate((facing - m.shade.x) / (softAt + 0.001) + 0.5);
        lit = lit * lit * (3.0 - 2.0 * lit);
        if (look_has_hint_texture > 0.5)
            lit = LookHint(lookImage_hint_texture, saturate(facing));
        float litRaw = lit;
)msl") +
        kMslLookLitmask +
        std::string(R"msl(        float openWide = 1.0;
        float4 castZ = m.lightMatrix * float4(P, 1.0);
        castZ /= abs(castZ.w) > 1e-6 ? castZ.w : 1.0;
        float2 castSlope = LookSlope(float2(1.0 + castZ.x, 1.0 - castZ.y) * 0.5, castZ.z);
        float2 fakeAt = float2(dot(P, m.fakeU.xyz) + m.fakeU.w, dot(P, m.fakeV.xyz) + m.fakeV.w);
        float fakeMine = dot(P, m.fakeD.xyz) + m.fakeD.w - look_fake_gap * m.fakeFront.w;
        float2 fakeSlope = clamp(LookSlope(fakeAt, fakeMine), -4.0, 4.0) / 4096.0;
        if (m.shadowInfo.x > 0.5 && m.shadowInfo.y > 0.5 && look_selfshadow > 0.0) {
            float inside;
            open = mix(1.0, ShadowTerm(m, shadowMap, P, look_cast_soft, inside), look_selfshadow);
            if (m.sss.x > 0.0)
                openWide = ShadowWide(m, shadowMap, P, 0.02 * m.sss.y * (1.0 + 14.0 * m.sss.w) + 0.003 * look_cast_soft, castSlope);
        }
        float litOwn = lit;
        float fakeLit = 1.0, fakeWide = 1.0, fakeAmount = 0.0;
        lit = min(lit, open);
        if (m.through.w > 0.5 && look_fake_strength > 0.0) {
            // 落とす影（model.frag.hlsl と同じ）: 顔の正面から見た絵で比べる。
            float fakeFacing = smoothstep(mix(-0.1, 0.45, look_fake_front), mix(0.2, 0.8, look_fake_front), dot(normalize(input.normal), m.fakeFront.xyz));
            if (any(saturate(fakeAt) != fakeAt))
                fakeFacing = 0.0;
            fakeAt *= 4096.0;
            fakeLit = 1.0 - FakeCover(fakeMap, fakeAt, fakeMine, look_fake_soft * 48.0, fakeSlope);
            fakeAmount = look_fake_strength * fakeFacing;
            if (m.sss.x > 0.0)
                fakeWide = 1.0 - FakeCoverWide(fakeMap, fakeAt, fakeMine, (look_fake_soft * 24.0 + m.sss.y * 120.0 * (1.0 + 14.0 * m.sss.w)) * 2.0, fakeSlope);
            lit = min(lit, 1.0 - (1.0 - fakeLit) * fakeAmount);
        }
        float3 tint = mix(m.shadowColor.rgb, m.shadowColor.rgb * albedo.rgb, m.shade.w);
        tint *= mix(float3(1.0), toonDark, m.shadowColor.a);
        float3 dark = albedo.rgb * mix(float3(1.0), tint, m.shade.z);
        if (look_has_shadow_texture > 0.5) {
            float3 drawn = lookImage_shadow_texture.sample(lookSampler_shadow_texture, uv).rgb * m.color.rgb;
            dark = mix(albedo.rgb, drawn * tint, m.shade.z);
        }
)msl") +
        kMslLookDark +
        std::string(R"msl(        float3 color = mix(dark, albedo.rgb, lit);
)msl") +
        kMslLookLit +
        std::string(R"msl(        if (m.sss.x > 0.0) {
            // 影の縁（影の側）に線を置き、影の内側へにじませる（model.frag.hlsl と同じ）。
            float reach = m.sss.y * (1.0 + 14.0 * m.sss.w);
            float sssFloor = 0.0, sssTop = 1.0; // 境目の下と上の明るさ
            float sssEdge = m.shade.x, sssSoft = softAt; // 明暗の境目の場所と、やわらかさ
            if (look_has_hint_texture > 0.5) {
                // ヒント画像の、明るさが変わる所を探す（暗い端と明るい端の中ほど）。
                float low = LookHint(lookImage_hint_texture, 0.0), rise = LookHint(lookImage_hint_texture, 1.0) - low, hop = 0.5;
                sssEdge = 0.0;
                for (int i = 0; i < 9; i++) {
                    sssEdge += LookHint(lookImage_hint_texture, sssEdge + hop) < low + rise * 0.55 ? hop : 0.0;
                    hop *= 0.5;
                }
                float slope = LookHint(lookImage_hint_texture, sssEdge + 0.03) - LookHint(lookImage_hint_texture, sssEdge - 0.03);
                sssSoft = clamp(0.09 * rise / max(slope, 0.001) - 0.07, 0.02, 1.0);
                // 境目のすぐ下の段の明るさ（段のあるヒント画像では、影の色はここまで）。
                sssFloor = LookHint(lookImage_hint_texture, max(sssEdge - sssSoft * 0.5, 0.0));
                sssTop = low + rise;
            }
            // ぼかした境目では、境目のまん中をいちばん濃くして、両側へなだらかに消す（blur はくっきりした影では 0）。
            float blur = max(sssSoft - 0.03, 0.0);
            // 途切れは細い線だけに効かせる（広くにじむ縁を途切れさせると、まだら模様になる）。
            float thinLine = saturate(0.08 / (reach + blur));
            edgeCut = mix(1.0, edgeCut, thinLine * thinLine);
            // にじみが影の奥より先まで届くと、影の全体が同じ色になるので、影の深さまでにする。
            float ownReach = min(reach, max(sssEdge, 0.05));
            float span = ownReach * mix(0.35, 1.0, edgeCut) + blur * 0.5;
            float deepOwn = saturate((sssEdge - facing + (sssSoft - blur) * 0.5) / span);
            float deepCast = saturate(1.0 - 2.0 * openWide) * step(0.001, look_selfshadow);
            float deepFake = saturate(1.0 - 2.0 * fakeWide) * step(0.001, fakeAmount);
            float solid = 0.9 * pow(1.0 - m.sss.w, 4.0) / (1.0 + 14.0 * m.sss.w) * (reach / (reach + blur));
            // 影のまん中より暗い所では、色をそのまま出す（影の濃さを下げた落ち影では、その分だけ薄くする）。
            // ぼかした境目は、明るい色、縁の色、影の色の順に、なめらかにつながるように混ぜる。
            float sssLitOwn = saturate((max(litRaw, litOwn) - sssFloor) / max(sssTop - sssFloor, 0.05));
            float sssDarkOwn = saturate(1.5 - 1.5 * sssLitOwn);
            sssDarkOwn *= sssDarkOwn * (3.0 - 2.0 * sssDarkOwn);
            // 落ち影・落とす影の縁にも付けるか（.fx と同じ。細い前髪の影では、両側の縁の線で 2 重に見えるので下げられる）。
            float sssDark = max(sssDarkOwn, min(look_selfshadow, (1.0 + look_cast_soft) * (1.0 - open)) * look_sss_cast);
            sssDark = max(sssDark, fakeAmount * saturate(2.0 - 2.0 * fakeLit) * look_sss_cast);
            float3 sssFade = 1.0 - saturate((float3(deepOwn, deepCast, deepFake) - solid) / (1.0 - solid));
            sssFade = mix(sssFade * sqrt(sssFade), sssFade * sssFade * (3.0 - 2.0 * sssFade), blur / (reach + blur));
            float sssGlow = min(max(sssFade.x, smoothstep(0.0, 1.0, saturate(3.0 * sssLitOwn))), min(sssFade.y, sssFade.z));
            float sssPaint = edgeAt * (1.0 - lit);
            float sssBand = max(sssGlow * sssDark, sssPaint);
            float3 sssUnder = max(color - (albedo.rgb - dark) * (max(min(lit, max(litRaw, litOwn)) - sssFloor, 0.0) * sssDarkOwn), min(color, dark));
            float gray = dot(albedo.rgb, float3(0.299, 0.587, 0.114));
            float3 vivid = saturate(gray + (albedo.rgb - gray) * 2.2);
            color = mix(color, mix(sssUnder, mix(albedo.rgb * m.sssColor.rgb, vivid, m.sss.z), sssBand), m.sss.x * edgeCut);
        }
        color += albedo.rgb * (m.extra.y * toward * toward * (1.0 - lit));
        float gloss = pow(max(dot(N, normalize(L + V)), 0.0), max(m.specular.a * m.shine.y, 0.01));
        gloss = mix(gloss, smoothstep(0.45, 0.55, gloss), m.shine.z);
        color += m.specular.rgb * (gloss * m.shine.x * mix(1.0, lit, sdfAmount));
)msl") +
        kMslLookGloss +
        std::string(R"msl(        float edge = smoothstep(1.0 - m.extra.x, 1.0, 1.0 - toward);
        color += m.rim.rgb * (edge * m.rim.a * (0.5 + 0.5 * lit));
        if (m.switches.w > 2.5) {
            if (albedo.a < 0.02)
                discard_fragment();
            float seenAlpha = saturate(albedo.a);
            return float4(saturate(color) * seenAlpha, seenAlpha);
        }
        if (m.through.x > 0.0) {
            float4 seen = throughTexture.read(min(uint2(input.position.xy), uint2(throughTexture.get_width(), throughTexture.get_height()) - 1));
            color = saturate(color) * (1.0 - seen.a * m.through.x) + seen.rgb * m.through.x;
        }
        if (albedo.a < 1.0 / 255.0)
            discard_fragment();
        return float4(color, albedo.a);
    }

    float4 result = m.shadowInfo.x > 0.5 ? m.color : m.color * toon;
    if (m.switches.x > 0.5)
        result *= base;
    if (m.switches.y > 2.5) {
        result *= sphere;
    } else if (m.switches.y > 1.5) {
        result = float4(result.rgb + sphere.rgb, result.a * sphere.a);
    } else if (m.switches.y > 0.5) {
        result *= sphere;
    }
    if (m.shadowInfo.x > 0.5) {
        float3 normal = normalize(input.normal);
        float3 light = normalize(m.toLight.xyz);
        float inside;
        float open = ShadowTerm(m, shadowMap, m.eyeTime.xyz - input.toEye, 0.0, inside);
        if (m.shadowInfo.y < 0.5)
            open = 1.0;
        float lit = inside > 0.5 ? min(saturate(dot(normal, light) * 3.0), open) : 1.0;
        float shine = pow(max(dot(normal, normalize(light + normalize(input.toEye))), 0.0), max(m.specular.a, 0.1));
        result.rgb = result.rgb * mix(toonDark, float3(1.0), lit) + saturate(m.specular.rgb * shine) * lit;
    } else {
        result.rgb += input.specular;
    }
    if (result.a < 1.0 / 255.0)
        discard_fragment();
    return result;
}
)msl");
    return text.c_str();
}

// セルフシャドウ用の奥行き（cast.vert.hlsl / cast.frag.hlsl と同じ内容）。
inline const char kCastVertexMsl[] = R"msl(
#include <metal_stdlib>
using namespace metal;

struct Frame { float4x4 lightMatrix; };
struct Input { float3 position [[attribute(0)]]; };
struct Output {
    float4 position [[position]];
    float2 depth;
};

vertex Output main0(Input input [[stage_in]], constant Frame& frame [[buffer(0)]]) {
    Output output;
    output.position = frame.lightMatrix * float4(input.position, 1.0);
    output.depth = output.position.zw;
    output.position.xy += float2(1.0, -1.0) / 2048.0 * output.position.w;
    return output;
}
)msl";

// 落とす影の形（fake.vert.hlsl と同じ内容）。
inline const char kFakeVertexMsl[] = R"msl(
#include <metal_stdlib>
using namespace metal;

struct Frame { float4x4 toScreen; float4 shiftClip; float4 shiftWorld; };
struct Input { float3 position [[attribute(0)]]; float3 normal [[attribute(1)]]; };
struct Output {
    float4 position [[position]];
    float2 depth;
};

vertex Output main0(Input input, constant Frame& frame [[buffer(0)]]) {
    Output output;
    output.position = frame.toScreen * float4(input.position, 1.0);
    output.depth = output.position.zw;
    float part = frame.shiftWorld.w < 0.0 ? (dot(input.normal, frame.shiftWorld.xyz) > 0.0 ? 1.0 : 0.0) : frame.shiftWorld.w;
    output.position.xy += frame.shiftClip.xy * part;
    return output;
}
)msl";

inline const char kCastFragmentMsl[] = R"msl(
#include <metal_stdlib>
using namespace metal;

struct Input {
    float4 position [[position]];
    float2 depth;
};

fragment float main0(Input input [[stage_in]]) {
    return input.depth.x / input.depth.y;
}
)msl";

// 輪郭線（edge.vert.hlsl / edge.frag.hlsl と同じ内容）。
inline const char kEdgeVertexMsl[] = R"msl(
#include <metal_stdlib>
using namespace metal;

struct Frame { float4x4 viewProjection; };
struct Input {
    float3 position [[attribute(0)]];
    float4 color [[attribute(1)]];
};
struct Output {
    float4 position [[position]];
    float4 color;
};

vertex Output main0(Input input [[stage_in]], constant Frame& frame [[buffer(0)]]) {
    Output output;
    output.position = frame.viewProjection * float4(input.position, 1.0);
    output.color = input.color.bgra;
    return output;
}
)msl";

inline const char kEdgeFragmentMsl[] = R"msl(
#include <metal_stdlib>
using namespace metal;

struct Input {
    float4 position [[position]];
    float4 color;
};

fragment float4 main0(Input input) {
    if (input.color.a < 1.0 / 255.0)
        discard_fragment();
    return input.color;
}
)msl";

// 地面の影（shadow.frag.hlsl と同じ内容。頂点は輪郭線のものを使う）。
inline const char kShadowFragmentMsl[] = R"msl(
#include <metal_stdlib>
using namespace metal;

struct Input {
    float4 position [[position]];
    float4 color;
};

fragment float4 main0(Input input) {
    if (input.color.a < 1.0 / 255.0)
        discard_fragment();
    float light = 154.0 / 255.0;
    return float4(light, light, light, input.color.a);
}
)msl";

} // namespace mdsviewer

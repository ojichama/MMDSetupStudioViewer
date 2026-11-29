// モデルのピクセルシェーダー（SDL_GPU の決まり: テクスチャは space2、ユニフォームは space3）。
// 本家（D3D9 の固定機能、セルフシャドウなし）の 3 段の合成と同じ順:
//   段 0: トゥーン × 頂点の色（環境色 + 拡散色 × 照明）
//   段 1: × 主テクスチャ
//   段 2: スフィア（乗算 / 加算 / サブテクスチャ）
//   最後にスペキュラを足す。アルファが 1/255 未満の画素は捨てる。
//
// switches.z が 1 のときは「シェーダー」カードで調整した見た目で描く。式は、アドオンの
// fx_shader.py が書き出す .fx のピクセルシェーダーと同じ（変えるときは両方）。
// セルフシャドウは、影の画像を ShadowTerm で読む（.fx の ShadowTerm・Gn_ShadowSoft と同じ）。
Texture2D<float4> toonTexture : register(t0, space2);
SamplerState toonSampler : register(s0, space2);
Texture2D<float4> baseTexture : register(t1, space2);
SamplerState baseSampler : register(s1, space2);
Texture2D<float4> sphereTexture : register(t2, space2);
SamplerState sphereSampler : register(s2, space2);
// 髪ごしに見せる眉・目のマスク。画面と同じ大きさなので、画素をそのまま読む（サンプラーつきの枠は 16 枚までで、
// トゥーン・主・スフィアと質感の画像 13 枚で使い切る）。
Texture2D<float4> throughTexture : register(t16, space2);
Texture2D<float4> lookImage_hint_texture : register(t19, space2); // 明暗のヒント画像（横 1 列を読むだけ）
Texture2D<float> shadowMap : register(t17, space2); // セルフシャドウ用の奥行き（画像の枠 0〜15 の次）
Texture2D<float> fakeMap : register(t18, space2);   // 髪の落とす影: ずらした髪の奥行き（3D の絵と同じ大きさ）

// 質感（肌・髪・瞳・布・金属など）の項目・画像・計算式。tools/gen_fx_templates.py がアドオンから作る。
#include "gen/declare.hlsli"

cbuffer Material : register(b0, space3) {
    float4 color;    // rgb = min(環境色 + 拡散色 × 照明, 1)、a = 拡散色のアルファ
    float4 switches; // x: 主テクスチャあり、y: スフィアの方式（0 なし 1 乗算 2 加算 3 サブ）、
                     // z: 調整した見た目で描く、w: 1 自前の輪郭線、
                     // 2 マスクを隠す回、3 マスクに見せる側を描く回
    float4 toLight;      // 光源へ向かう向き
    float4 specular;     // rgb = 材質のスペキュラ × 照明、a = 鋭さ
    float4 shade;        // 境目の位置、やわらかさ、影の濃さ、影に元の色を重ねる強さ
    float4 shadowColor;  // rgb = 影に掛ける色、a = トゥーンの色を使う強さ
    float4 shine;        // スペキュラの強さ、鋭さの倍率、くっきり、スフィアの強さ
    float4 rim;          // rgb = リムの色、a = リムの強さ
    float4 extra;        // リムの幅、フィルライト、法線を光へ寄せる強さ、輪郭線に材質の色
    float4 edgeColor;    // rgb = 自前の輪郭線の色
    float4 sss;          // 影の縁の色の強さ、幅、元の色の彩度を上げる割合、影の中へにじむ割合
    float4 sssColor;     // rgb = 影の縁に掛ける色
    float4 eyeTime;      // xyz = カメラの位置、w = 時刻（秒）
    float4 cameraRight;  // カメラの右向き
    float4 cameraUp;     // カメラの上向き
    float4 through;      // x: 眉・目を透かす強さ（髪だけ。0 で切）、yz: 1 / 描く先の大きさ、w: 髪の落とす影の画像があるか
    float4 headFront;    // 顔の前・上・キャラの右・頭のボーンの位置（顔の SDF 影）
    float4 headUp;
    float4 headRight;
    float4 headCenter;
    float4x4 lightMatrix; // 世界から影の画像へ
    float4 shadowInfo;    // x: セルフシャドウのモード（0 なし）、y: この材質が受けるか、z: 影の画像の一辺
    float4 lookData[LOOK_DATA_VECTORS]; // 質感の値（gen/declare.hlsli の名前で読む）
    float4 fakeU;     // 落とす影: 世界の場所から、顔の正面から見た絵の横（0〜1）へ（xyz を掛けて w を足す）
    float4 fakeV;     // 同じく、縦へ
    float4 fakeD;     // 同じく、奥行きへ（0 手前、1 奥）
    float4 fakeFront; // xyz: 顔の前、w: 長さ（MMD）から奥行きへの倍率
};

#include "gen/library.hlsli"

// 影の画像の奥行き。隣の 4 点をならす（本家の LINEAR と同じ。枠の外は端の値）。
float ShadowDepth(float2 at) {
    float2 spot = at * shadowInfo.z - 0.5;
    float2 cell = floor(spot);
    float2 f = spot - cell;
    int last = (int)shadowInfo.z - 1;
    int2 low = clamp((int2)cell, int2(0, 0), int2(last, last));
    int2 high = clamp((int2)cell + int2(1, 1), int2(0, 0), int2(last, last));
    float top = lerp(shadowMap.Load(int3(low.x, low.y, 0)), shadowMap.Load(int3(high.x, low.y, 0)), f.x);
    float bottom = lerp(shadowMap.Load(int3(low.x, high.y, 0)), shadowMap.Load(int3(high.x, high.y, 0)), f.x);
    return lerp(top, bottom, f.y);
}

// 落ち影の外なら 1（.fx の ShadowTerm と同じ。soft が 0 より大きければ Gn_ShadowSoft と同じ）。
// inside には、影の画像の中なら 1 が入る。
float ShadowTerm(float3 P, float soft, out float inside) {
    float4 z = mul(lightMatrix, float4(P, 1.0));
    z /= z.w;
    float2 at = float2(1.0 + z.x, 1.0 - z.y) * 0.5;
    inside = any(saturate(at) != at) ? 0.0 : 1.0;
    float gain = shadowInfo.x > 1.5 ? 8000.0 * at.y : 1500.0;
    float open = 0.0;
    if (soft > 0.0) {
        static const float2 spots[12] = {
            float2(0.0, 0.35), float2(0.303, -0.175), float2(-0.303, -0.175), float2(0.6, 0.0), float2(0.185, 0.571),
            float2(-0.485, 0.353), float2(-0.485, -0.353), float2(0.185, -0.571), float2(0.707, 0.707),
            float2(-0.966, 0.259), float2(-0.259, -0.966), float2(0.966, -0.259) };
        float gap = 0.0;
        float hits = 0.0;
        for (int i = 0; i < 12; i++) {
            float behind = z.z - ShadowDepth(at + spots[i] * (0.006 * soft));
            float hit = behind * gain > 0.3 ? 1.0 : 0.0;
            gap += behind * hit;
            hits += hit;
        }
        float reach = saturate(gap / max(hits, 1.0) * 120.0) * 0.006 * soft + 0.00025;
        for (int j = 0; j < 12; j++)
            open += (1.0 - saturate(max(z.z - ShadowDepth(at + spots[j] * reach), 0.0) * gain - 0.3)) / 12.0;
    } else {
        open = 1.0 - saturate(max(z.z - ShadowDepth(at), 0.0) * gain - 0.3);
    }
    return inside > 0.5 ? open : 1.0;
}

// 影のふちの帯（.fx の LookEdgeBand と同じ）: x（0 影〜1 光）が peak の所でいちばん強く、0 と 1 で消える。
float LookEdgeBand(float x, float peak) {
    float t = x < peak ? x / peak : (1.0 - x) / (1.0 - peak);
    return smoothstep(0.0, 1.0, saturate(t));
}

static const float2 kSpots[12] = {
    float2(0.0, 0.35), float2(0.303, -0.175), float2(-0.303, -0.175), float2(0.6, 0.0), float2(0.185, 0.571),
    float2(-0.485, 0.353), float2(-0.485, -0.353), float2(0.185, -0.571), float2(0.707, 0.707),
    float2(-0.966, 0.259), float2(-0.259, -0.966), float2(0.966, -0.259) };

#define FAKE_SIZE 4096.0 // 落とす影の絵の一辺（shader_look.hpp の kFakeSize と同じ）

// 円の中に、むらなく並べた 24 点（広い幅で読むとき、段が見えにくいように）。
static const float2 kWideSpots[24] = {
    float2(0.144, 0.000), float2(-0.184, 0.169), float2(0.028, -0.322), float2(0.232, 0.303),
    float2(-0.426, -0.075), float2(0.404, -0.257), float2(-0.135, 0.503), float2(-0.258, -0.496),
    float2(0.559, 0.204), float2(-0.582, 0.240), float2(0.280, -0.599), float2(0.207, 0.660),
    float2(-0.624, -0.362), float2(0.733, -0.161), float2(-0.447, 0.636), float2(-0.103, -0.797),
    float2(0.634, 0.534), float2(-0.853, 0.035), float2(0.622, -0.619), float2(-0.042, 0.900),
    float2(-0.592, -0.710), float2(0.938, 0.126), float2(-0.795, 0.553), float2(0.217, -0.965) };

// 面の傾き（.fx の LookSlope と同じ）: 画像の中の場所（at）が 1 動くと、奥行き（z）がどれだけ変わるか。
// まわりの点を読むとき、この分だけ比べる奥行きを直す（直さないと、傾いた面・へこんだ所で、まだらになる）。
float2 LookSlope(float2 at, float z) {
    float2 ax = ddx(at), ay = ddy(at);
    float zx = ddx(z), zy = ddy(z);
    float det = ax.x * ay.y - ax.y * ay.x;
    float2 slope = float2(zx * ay.y - ax.y * zy, ax.x * zy - ay.x * zx);
    return abs(det) > 1e-14 ? slope / det : float2(0.0, 0.0);
}

// 落ち影を、決まった広さ（reach）でぼかして読む（.fx の ShadowWide と同じ）。影のふちに色を付けるときの、ふちの場所に使う。
float ShadowWide(float3 P, float reach, float2 slope) {
    float4 z = mul(lightMatrix, float4(P, 1.0));
    z /= z.w;
    float2 at = float2(1.0 + z.x, 1.0 - z.y) * 0.5;
    if (any(saturate(at) != at))
        return 1.0;
    float gain = shadowInfo.x > 1.5 ? 8000.0 * at.y : 1500.0;
    float open = 0.0;
    for (int i = 0; i < 24; ++i) {
        float2 off = kWideSpots[i] * reach;
        float mine = z.z + clamp(dot(off, slope), -0.004, 0.004); // その場所での、自分の奥行き
        open += 1.0 - saturate(max(mine - ShadowDepth(at + off), 0.0) * gain - 0.3);
    }
    return open / 24.0;
}

// ずらした物が、自分（奥行き mine）より手前にあるか（.fx の FakeHit と同じ）。隣の 4 画素をならして読む。at は画素。
float FakeHit(float2 at, float mine) {
    uint wide, high;
    fakeMap.GetDimensions(wide, high);
    int2 last = int2((int)wide - 1, (int)high - 1);
    float2 spot = at - 0.5;
    float2 cell = floor(spot);
    float2 f = spot - cell;
    int2 low = clamp((int2)cell, int2(0, 0), last), top = clamp((int2)cell + int2(1, 1), int2(0, 0), last);
    float a = fakeMap.Load(int3(low.x, low.y, 0)) < mine ? 1.0 : 0.0;
    float b = fakeMap.Load(int3(top.x, low.y, 0)) < mine ? 1.0 : 0.0;
    float c = fakeMap.Load(int3(low.x, top.y, 0)) < mine ? 1.0 : 0.0;
    float d = fakeMap.Load(int3(top.x, top.y, 0)) < mine ? 1.0 : 0.0;
    return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
}

// FakeCover を、広い幅で読む（影の縁の色の、ふちの場所に使う。.fx の FakeCoverWide と同じ）。
float FakeCoverWide(float2 at, float mine, float reach, float2 slope) {
    float hit = 0.0;
    for (int i = 0; i < 24; ++i) {
        float2 off = kWideSpots[i] * reach;
        hit += FakeHit(at + off, mine + dot(off, slope));
    }
    return hit / 24.0;
}

// ずらした物が、自分より手前にある割合（.fx の FakeCover と同じ）。まん中と、まわりの 12 点を見る。reach は画素、
// slope は面の傾き（1 画素あたりの奥行き）。
float FakeCover(float2 at, float mine, float reach, float2 slope) {
    float hit = FakeHit(at, mine);
    for (int i = 0; i < 12; ++i) {
        float2 off = kSpots[i] * reach;
        hit += FakeHit(at + off, mine + dot(off, slope));
    }
    return hit / 13.0;
}

struct Input {
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
    float2 subUv : TEXCOORD1;
    float2 toonUv : TEXCOORD2;
    float2 sphereUv : TEXCOORD3;
    float3 specular : TEXCOORD4;
    float3 normal : TEXCOORD5;
    float3 toEye : TEXCOORD6;
};

// 明暗のヒント画像を、横の位置 x（0〜1）で読む。まん中の段を、となりの画素とならす。
float LookHint(float x) {
    uint wide, high;
    lookImage_hint_texture.GetDimensions(wide, high);
    float2 spot = float2(x * wide, 0.5 * high) - 0.5;
    float2 cell = floor(spot);
    float2 f = spot - cell;
    int2 last = int2(wide, high) - 1;
    int2 a = clamp((int2)cell, int2(0, 0), last), b = clamp((int2)cell + 1, int2(0, 0), last);
    float top = lerp(lookImage_hint_texture.Load(int3(a.x, a.y, 0)).r, lookImage_hint_texture.Load(int3(b.x, a.y, 0)).r, f.x);
    float low = lerp(lookImage_hint_texture.Load(int3(a.x, b.y, 0)).r, lookImage_hint_texture.Load(int3(b.x, b.y, 0)).r, f.x);
    return lerp(top, low, f.y);
}

float4 main(Input input) : SV_Target0 {
    float4 base = baseTexture.Sample(baseSampler, input.uv);
    float4 toon = toonTexture.Sample(toonSampler, input.toonUv);
    float4 sphere = sphereTexture.Sample(sphereSampler, switches.y > 2.5 ? input.subUv : input.sphereUv);
    // トゥーン画像のいちばん下の色（.fx では MME がくれる「トゥーンの色」）。
    float3 toonDark = toonTexture.Sample(toonSampler, float2(0.5, 0.98)).rgb;

    if (switches.w > 1.5 && switches.w < 2.5) {
        // マスクの中で、手前に来た材質が目を隠す（.fx の OccluderPS と同じ）。
        float marked = color.a;
        if (switches.x > 0.5)
            marked *= base.a;
        if (marked < 0.3)
            discard;
        return float4(0.0, 0.0, 0.0, 0.0);
    }

    if (switches.w > 0.5 && switches.w < 1.5) {
        // 自前の輪郭線（.fx の Gn_EdgePS と同じ）。
        float3 traced = color.rgb * 0.5;
        float alpha = color.a;
        if (switches.x > 0.5) {
            traced *= base.rgb;
            alpha *= base.a;
        }
        if (alpha < 1.0 / 255.0)
            discard;
        return float4(lerp(edgeColor.rgb, traced, extra.w), alpha);
    }

    if (switches.z > 0.5) {
        // 調整した見た目（.fx の Gn_PS と同じ）。
        if (look_fake_hide > 0.5)
            discard; // 見せない（落とす影の形だけに使う）
        if (look_plane_shadow > 0.5) {
            // 影の板: 板の形のまま、下の色に影色を掛ける（パイプラインで乗算にしてある。.fx の影の板と同じ）
            float planeAmount = shade.z * (switches.x > 0.5 ? base.a : 1.0);
            return float4(lerp(float3(1.0, 1.0, 1.0), shadowColor.rgb, planeAmount), 1.0);
        }
        float3 L = normalize(toLight.xyz);
        float3 N = normalize(input.normal);
        float3 V = normalize(input.toEye);
        float3 P = eyeTime.xyz - input.toEye;
        float2 uv = input.uv;
        float lookTime = eyeTime.w;
#include "gen/uv.hlsli"
        float4 maskA = look_has_mask_texture > 0.5 ? lookImage_mask_texture.Sample(lookSampler_mask_texture, uv) : float4(1.0, 1.0, 1.0, 1.0);
        float4 maskB = look_has_mask2_texture > 0.5 ? lookImage_mask2_texture.Sample(lookSampler_mask2_texture, uv) : float4(1.0, 1.0, 1.0, 1.0);
#include "gen/normal.hlsli"
        N = normalize(lerp(N, L, extra.z));
        float toward = saturate(dot(N, V));
        float2 seenN = float2(dot(N, cameraRight.xyz), dot(N, cameraUp.xyz));
        base = baseTexture.Sample(baseSampler, uv);
        float open = 1.0; // 落ち影の外なら 1

        float4 albedo = color;
        if (switches.x > 0.5)
            albedo *= base;
        if (switches.y > 2.5)
            albedo *= sphere;
        else if (switches.y > 1.5)
            albedo.rgb += sphere.rgb * shine.w;
        else if (switches.y > 0.5)
            albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), sphere.rgb, saturate(shine.w));

#include "gen/albedo.hlsli"
        float facing = dot(N, L) * 0.5 + 0.5;
        float sdfAmount = 0.0; // SDF が明暗を決めている割合（顔の SDF 影が書く）
#include "gen/facing.hlsli"
        float softAt = shade.y; // 境目のやわらかさ
        float edgeAt = 0.0;
        float edgeCut = 1.0; // 影の縁の色を残す割合（「縁の途切れ」が書き換える）
#include "gen/soft.hlsli"
        float lit = saturate((facing - shade.x) / (softAt + 0.001) + 0.5);
        lit = lit * lit * (3.0 - 2.0 * lit);
        if (look_has_hint_texture > 0.5) // 明暗のヒント画像
            lit = LookHint(saturate(facing));
        float litRaw = lit; // 描いた影などを重ねる前の明暗
#include "gen/litmask.hlsli"
        float openWide = 1.0; // 落ち影を、影の縁の幅でぼかして読んだもの
        // 面の傾き（まわりの点を読むときに使う）。枝分かれの外で出しておく。
        float4 castZ = mul(lightMatrix, float4(P, 1.0));
        castZ /= abs(castZ.w) > 1e-6 ? castZ.w : 1.0;
        float2 castSlope = LookSlope(float2(1.0 + castZ.x, 1.0 - castZ.y) * 0.5, castZ.z);
        float2 fakeAt = float2(dot(P, fakeU.xyz) + fakeU.w, dot(P, fakeV.xyz) + fakeV.w);
        float fakeMine = dot(P, fakeD.xyz) + fakeD.w - look_fake_gap * fakeFront.w;
        float2 fakeSlope = clamp(LookSlope(fakeAt, fakeMine), -4.0, 4.0) / FAKE_SIZE; // 絵の 1 画素あたり
        if (shadowInfo.x > 0.5 && shadowInfo.y > 0.5 && look_selfshadow > 0.0) {
            float inside;
            open = lerp(1.0, ShadowTerm(P, look_cast_soft, inside), look_selfshadow);
            if (sss.x > 0.0)
                openWide = ShadowWide(P, 0.02 * sss.y * (1.0 + 14.0 * sss.w) + 0.003 * look_cast_soft, castSlope);
        }
        float litOwn = lit; // 面の向きで決まる明暗（落ち影を重ねる前）
        float fakeLit = 1.0, fakeWide = 1.0, fakeAmount = 0.0; // 落とす影: 光の当たる割合、縁の幅でぼかしたもの、濃さ
        lit = min(lit, open);
        if (through.w > 0.5 && look_fake_strength > 0.0) {
            // 落とす影（.fx の受ける側と同じ）: 顔の正面から見て、ずらした物が自分より決めた距離以上手前にあれば影。
            // 13 点を見て、ふちをなじませる。絵の値は、顔の前後の位置（0 手前、1 奥）。
            // 顔の正面を向いていない面（後ろ頭など）には落とさない。絵の外にも落とさない。
            // 影は顔の正面から写すので、正面に対して寝た面では、形が奥行きの向きに引き伸ばされる。そこでは影を消す。
            float fakeFacing = smoothstep(lerp(-0.1, 0.45, look_fake_front), lerp(0.2, 0.8, look_fake_front), dot(normalize(input.normal), fakeFront.xyz));
            if (any(saturate(fakeAt) != fakeAt))
                fakeFacing = 0.0;
            fakeAt *= FAKE_SIZE;
            fakeLit = 1.0 - FakeCover(fakeAt, fakeMine, look_fake_soft * 24.0 * (FAKE_SIZE / 2048.0), fakeSlope);
            fakeAmount = look_fake_strength * fakeFacing;
            if (sss.x > 0.0)
                fakeWide = 1.0 - FakeCoverWide(fakeAt, fakeMine, (look_fake_soft * 24.0 + sss.y * 120.0 * (1.0 + 14.0 * sss.w)) * (FAKE_SIZE / 2048.0), fakeSlope);
            lit = min(lit, 1.0 - (1.0 - fakeLit) * fakeAmount);
        }

        float3 tint = lerp(shadowColor.rgb, shadowColor.rgb * albedo.rgb, shade.w);
        tint *= lerp(float3(1.0, 1.0, 1.0), toonDark, shadowColor.a);
        float3 dark = albedo.rgb * lerp(float3(1.0, 1.0, 1.0), tint, shade.z);
        if (look_has_shadow_texture > 0.5) { // 影の色の画像
            float3 drawn = lookImage_shadow_texture.Sample(lookSampler_shadow_texture, uv).rgb * color.rgb;
            dark = lerp(albedo.rgb, drawn * tint, shade.z);
        }
#include "gen/dark.hlsli"
        float3 result = lerp(dark, albedo.rgb, lit);
        {
            // 計算式の中では、色の名前は color（材質の色と同じ名前なので、ここだけ置き換える）。
#define color result
#include "gen/lit.hlsli"
#undef color
        }

        // 影の縁の色: 明暗の境目に帯を作り、彩度の高い色を重ねる（表面下散乱・白飛び。.fx と同じ）。
        if (sss.x > 0.0) {
            // 影の縁（影の側）に線を置く。光の側には出さない。「影の中へにじむ」（sss.w）を上げると、影の内側へ広がる。
            // 面の向きの影・落ち影・落とす影を合わせた影の、縁からの深さ（0 縁〜1 届く端）で決める（.fx と同じ）。
            float reach = sss.y * (1.0 + 14.0 * sss.w);
            float sssFloor = 0.0, sssTop = 1.0; // 境目の下と上の明るさ
            float sssEdge = shade.x, sssSoft = softAt; // 明暗の境目の場所と、やわらかさ
            if (look_has_hint_texture > 0.5) {
                // ヒント画像の、明るさが変わる所を探す（暗い端と明るい端の中ほど）。
                float low = LookHint(0.0), rise = LookHint(1.0) - low, hop = 0.5;
                sssEdge = 0.0;
                for (int i = 0; i < 9; i++) {
                    sssEdge += LookHint(sssEdge + hop) < low + rise * 0.55 ? hop : 0.0;
                    hop *= 0.5;
                }
                float slope = LookHint(sssEdge + 0.03) - LookHint(sssEdge - 0.03);
                sssSoft = clamp(0.09 * rise / max(slope, 0.001) - 0.07, 0.02, 1.0);
                // 境目のすぐ下の段の明るさ（段のあるヒント画像では、影の色はここまで）。
                sssFloor = LookHint(max(sssEdge - sssSoft * 0.5, 0.0));
                sssTop = low + rise;
            }
            // ぼかした境目では、境目のまん中をいちばん濃くして、両側へなだらかに消す（blur はくっきりした影では 0）。
            float blur = max(sssSoft - 0.03, 0.0);
            // 途切れは細い線だけに効かせる（広くにじむ縁を途切れさせると、まだら模様になる）。
            float thinLine = saturate(0.08 / (reach + blur));
            edgeCut = lerp(1.0, edgeCut, thinLine * thinLine);
            // にじみが影の奥より先まで届くと、影の全体が同じ色になるので、影の深さまでにする。
            float ownReach = min(reach, max(sssEdge, 0.05));
            float span = ownReach * lerp(0.35, 1.0, edgeCut) + blur * 0.5;
            float deepOwn = saturate((sssEdge - facing + (sssSoft - blur) * 0.5) / span);
            float deepCast = saturate(1.0 - 2.0 * openWide) * step(0.001, look_selfshadow);
            float deepFake = saturate(1.0 - 2.0 * fakeWide) * step(0.001, fakeAmount);
            // にじみ 0 なら同じ濃さの線。上げると、縁がいちばん濃く、そこからすぐ薄れていく。
            float solid = 0.9 * pow(1.0 - sss.w, 4.0) / (1.0 + 14.0 * sss.w) * (reach / (reach + blur));
            // 影のまん中より暗い所では、色をそのまま出す（影の濃さを下げた落ち影では、その分だけ薄くする）。
            // ぼかした境目は、明るい色、縁の色、影の色の順に、なめらかにつながるように混ぜる。
            float sssLitOwn = saturate((max(litRaw, litOwn) - sssFloor) / max(sssTop - sssFloor, 0.05));
            float sssDarkOwn = saturate(1.5 - 1.5 * sssLitOwn);
            sssDarkOwn *= sssDarkOwn * (3.0 - 2.0 * sssDarkOwn);
            // 落ち影・落とす影の縁にも付けるか（.fx と同じ。細い前髪の影では、両側の縁の線で 2 重に見えるので下げられる）。
            float sssDark = max(sssDarkOwn, min(look_selfshadow, (1.0 + look_cast_soft) * (1.0 - open)) * look_sss_cast);
            sssDark = max(sssDark, fakeAmount * saturate(2.0 - 2.0 * fakeLit) * look_sss_cast);
            float3 sssFade = 1.0 - saturate((float3(deepOwn, deepCast, deepFake) - solid) / (1.0 - solid));
            sssFade = lerp(sssFade * sqrt(sssFade), sssFade * sssFade * (3.0 - 2.0 * sssFade), blur / (reach + blur));
            float sssGlow = min(max(sssFade.x, smoothstep(0.0, 1.0, saturate(3.0 * sssLitOwn))), min(sssFade.y, sssFade.z));
            float sssPaint = edgeAt * (1.0 - lit);
            float sssBand = max(sssGlow * sssDark, sssPaint);
            float3 sssUnder = max(result - (albedo.rgb - dark) * (max(min(lit, max(litRaw, litOwn)) - sssFloor, 0.0) * sssDarkOwn), min(result, dark));
            float gray = dot(albedo.rgb, float3(0.299, 0.587, 0.114));
            float3 vivid = saturate(gray + (albedo.rgb - gray) * 2.2);
            result = lerp(result, lerp(sssUnder, lerp(albedo.rgb * sssColor.rgb, vivid, sss.z), sssBand), sss.x * edgeCut);
        }

        result += albedo.rgb * (extra.y * toward * toward * (1.0 - lit));

        float gloss = pow(max(dot(N, normalize(L + V)), 0.0), max(specular.a * shine.y, 0.01));
        gloss = lerp(gloss, smoothstep(0.45, 0.55, gloss), shine.z);
        // 顔の SDF 影が明暗を決める所では、影の側のハイライトを消す（.fx と同じ）。
        result += specular.rgb * (gloss * shine.x * lerp(1.0, lit, sdfAmount));
        {
#define color result
#include "gen/gloss.hlsli"
#undef color
        }

        float edge = smoothstep(1.0 - extra.x, 1.0, 1.0 - toward);
        result += rim.rgb * (edge * rim.a * (0.5 + 0.5 * lit));

        if (switches.w > 2.5) {
            // マスクに見せる側を描く（.fx の Gn_ShownPS と同じ。アルファを掛けて重ねる）。
            if (albedo.a < 0.02)
                discard;
            float seenAlpha = saturate(albedo.a);
            return float4(saturate(result) * seenAlpha, seenAlpha);
        }
        if (through.x > 0.0) {
            // 髪: 眉・目のマスクを混ぜる（.fx の髪と同じ）。
            uint throughWide, throughHigh;
            throughTexture.GetDimensions(throughWide, throughHigh);
            float4 seen = throughTexture.Load(int3(min(int2(input.position.xy), int2(throughWide, throughHigh) - 1), 0));
            result = saturate(result) * (1.0 - seen.a * through.x) + seen.rgb * through.x;
        }
        if (albedo.a < 1.0 / 255.0)
            discard;
        return float4(result, albedo.a);
    }

    // 標準の見た目。セルフシャドウを入れると、本家は別の描き方になる（トゥーン画像の色の移り変わりを使わず、
    // 影になる割合でトゥーンの暗い色を混ぜる。スペキュラは画素ごと）。
    float4 result = shadowInfo.x > 0.5 ? color : color * toon;
    if (switches.x > 0.5)
        result *= base;
    if (switches.y > 2.5) {
        result *= sphere;
    } else if (switches.y > 1.5) {
        result = float4(result.rgb + sphere.rgb, result.a * sphere.a);
    } else if (switches.y > 0.5) {
        result *= sphere;
    }
    if (shadowInfo.x > 0.5) {
        float3 normal = normalize(input.normal);
        float3 light = normalize(toLight.xyz);
        float inside;
        float open = ShadowTerm(eyeTime.xyz - input.toEye, 0.0, inside);
        if (shadowInfo.y < 0.5)
            open = 1.0;
        float lit = inside > 0.5 ? min(saturate(dot(normal, light) * 3.0), open) : 1.0;
        float shine = pow(max(dot(normal, normalize(light + normalize(input.toEye))), 0.0), max(specular.a, 0.1));
        result.rgb = result.rgb * lerp(toonDark, float3(1.0, 1.0, 1.0), lit) + saturate(specular.rgb * shine) * lit;
    } else {
        result.rgb += input.specular;
    }
    if (result.a < 1.0 / 255.0)
        discard;
    return result;
}

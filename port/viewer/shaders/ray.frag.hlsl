// ray-mmd と同じ見え方で描く、モデルのピクセルシェーダー（ray モード）。
//
// 光の計算は ray-mmd 1.5.2（MIT License、Copyright (C) 2016-2018 Rui。https://github.com/ray-cast/ray-mmd）の
// shader/BRDF.fxsub・ShadingMaterials.fxsub・ibl.fxsub・skylighting.fxsub・ColorGrading.fxsub・math.fxsub から移した。
// ライセンスの全文は licenses/ray-mmd.txt。
//
// ray-mmd は、材質の値を画像にためてから後でまとめて光を当てる。ここでは 1 回で描く。式は同じ。
// まだ入れていないもの: すき間の暗さ（SSDO）、肌のにじみ（SSSS）、にじむ光（ブルーム）、映り込み（SSR）、
// ray-mmd 自前の影と輪郭線、追加のライト、霧。影は、ビューアのセルフシャドウの画像を使う。
Texture2D<float4> baseTexture : register(t0, space2);
SamplerState baseSampler : register(s0, space2);
Texture2D<float4> envDiffuse : register(t1, space2);  // 空の明かり（ぼかしたもの）。RGBT で入っている
SamplerState envDiffuseSampler : register(s1, space2);
Texture2D<float4> envSpecular : register(t2, space2); // 空の映り込み（粗さごとの縮小版つき）。RGBT
SamplerState envSpecularSampler : register(s2, space2);
Texture2D<float4> brdfLut : register(t3, space2);     // 映り込みの強さの表（shader/textures/BRDF.tga）
SamplerState brdfSampler : register(s3, space2);
// 材質の画像（無ければ白をつなぐ。使うかどうかは mapOn で決める）。
Texture2D<float4> normalMap : register(t4, space2);
SamplerState normalSampler : register(s4, space2);
Texture2D<float4> normalSubMap : register(t5, space2);
SamplerState normalSubSampler : register(s5, space2);
Texture2D<float4> smoothnessMap : register(t6, space2);
SamplerState smoothnessSampler : register(s6, space2);
Texture2D<float4> metalnessMap : register(t7, space2);
SamplerState metalnessSampler : register(s7, space2);
Texture2D<float4> occlusionMap : register(t8, space2);
SamplerState occlusionSampler : register(s8, space2);
Texture2D<float4> emissiveMap : register(t9, space2);
SamplerState emissiveSampler : register(s9, space2);
Texture2D<float4> sdfMap : register(t10, space2);     // 顔の SDF 影（ray-mmd には無い枠）
SamplerState sdfSampler : register(s10, space2);
Texture2D<float> shadowMap : register(t11, space2);   // セルフシャドウ用の奥行き（サンプラーの枠の次）

cbuffer Material : register(b0, space3) {
    float4 diffuse;     // 材質の拡散色（rgb）とアルファ
    float4 switches;    // x: 主テクスチャあり
    float4 toLight;     // 光源へ向かう向き
    float4 sun;         // rgb: 照明の色 × 強さ、a: 露出
    float4 eye;         // xyz: カメラの位置
    float4 surface;     // なめらかさ、金属らしさ、反射の強さ（0.5 がふつう）、質感の種類（CUSTOM_ENABLE の番号）
    float4 custom;      // x: 種類ごとの値 A、yzw: 種類ごとの値 B
    float4 emissive;    // rgb: 光る色、a: 強さ
    float4 albedoScale; // rgb: 色に掛ける値
    float4 env;         // x: 映り込みの縮小版のいちばん粗い番号、y: 空の明かりの強さ、z: 空の映り込みの強さ、w: 肌へ透ける光の強さ
    float4x4 lightMatrix; // 世界から影の画像へ
    float4 shadowInfo;    // x: セルフシャドウのモード（0 なし）、y: この材質が受けるか、z: 影の画像の一辺、w: 影の濃さの係数（0 なら MMD の決まり）
    float4 shadowColor;   // rgb: 影に足す色（ray_controller の SunShadow を 2 乗したもの）
    float4 cameraRight;   // カメラの右・上・前（向きのあるつやは、ray-mmd と同じくカメラから見た向きで計算する）
    float4 cameraUp;
    float4 cameraForward;
    float4 mapOn;      // 画像を使うか: ノーマル、細部のノーマル、なめらかさ、金属
    float4 mapOn2;     // 陰、光る所、なめらかさの画像の中身（0 なめらかさ、1 粗さの平方根、2 1 から引く）
    float4 mapLoop;    // 繰り返し: ノーマル、細部のノーマル、なめらかさ、金属
    float4 mapLoop2;   // 繰り返し: 陰、光る所。zw: ノーマルの強さ（主・細部）
    float4 sdfInfo;    // 顔の SDF 影。x: 使うか、y: 境目のやわらかさ、z: 左右を入れ替える、w: 画像の中身（0 赤、1 赤と緑の平均）
    float4 headFront;  // 顔の前・上・キャラの右（頭のボーンの向き）
    float4 headUp;
    float4 headRight;
};

static const float PI = 3.14159265358979323846;
static const float InvPIE = 0.31830988618379067153;

#define SHADINGMODELID_DEFAULT 0
#define SHADINGMODELID_SKIN 1
#define SHADINGMODELID_EMISSIVE 2
#define SHADINGMODELID_ANISOTROPY 3
#define SHADINGMODELID_GLASS 4
#define SHADINGMODELID_CLOTH 5
#define SHADINGMODELID_CLEAR_COAT 6
#define SHADINGMODELID_SUBSURFACE 7
#define SHADINGMODELID_CEL 8
#define SHADINGMODELID_TONEBASED 9

// ---- math.fxsub ----
float pow2(float x) { return x * x; }
float pow5(float x) { float xx = x * x; return xx * xx * x; }
float luminance(float3 rgb) { return dot(rgb, float3(0.299, 0.587, 0.114)); }

float3 srgb2linear(float3 rgb) {
    const float ALPHA = 0.055;
    float3 low = rgb / 12.92;
    float3 high = pow((max(rgb, 1e-5) + ALPHA) / (1.0 + ALPHA), 2.4);
    return float3(rgb.r < 0.04045 ? low.r : high.r, rgb.g < 0.04045 ? low.g : high.g, rgb.b < 0.04045 ? low.b : high.b);
}

float3 linear2srgb(float3 srgb) {
    srgb = max(6.10352e-5, srgb);
    return min(srgb * 12.92, pow(max(srgb, 0.00313067), 1.0 / 2.4) * 1.055 - 0.055);
}

float3 DecodeRGBT(float4 rgbt) {
    const float range = 1024.0;
    rgbt.a = rgbt.a / (1.0 + 1.0 / range - rgbt.a);
    return rgbt.rgb * rgbt.a;
}

// 向きから、空の画像の中の場所（IBL_QUALITY 1 の式）。
float2 ComputeSphereCoord(float3 normal) {
    normal = clamp(normal, -1.0, 1.0);
    return float2(1.0 - (atan2(normal.x, normal.z) * InvPIE * 0.5 + 0.5), acos(normal.y) * InvPIE);
}

float SmoothnessToRoughness(float smoothness) { return (1.0 - smoothness) * (1.0 - smoothness); }

// ---- BRDF.fxsub ----
float ComputeSpecularMicroOcclusion(float3 f0) { return saturate(dot(f0, 0.33333) * 50.0); }
float3 fresnelSchlick(float3 f0, float3 f9, float vh) { return lerp(f0, f9, pow5(1.0 - vh)); }
float fresnelSchlick1(float f0, float f9, float vh) { return lerp(f0, f9, pow5(1.0 - vh)); }

float BurleyBRDF(float nl, float nv, float vh, float roughness) {
    float energyBias = 0.5 * roughness;
    float energyFactor = lerp(1.0, 1.0 / 1.51, roughness);
    float Fd90 = energyBias + 2.0 * vh * vh * roughness;
    float FdV = lerp(1.0, Fd90, pow5(1.0 - max(nv, 0.1)));
    float FdL = lerp(1.0, Fd90, pow5(1.0 - nl));
    return FdV * FdL * energyFactor;
}

float3 SpecularBRDF_GGX(float nh, float nl, float vh, float nv, float roughness, float3 specular) {
    float m2 = roughness * roughness;
    float spec = (nh * m2 - nh) * nh + 1.0;
    spec = m2 / (spec * spec);
    float Gv = nl * (nv * (1.0 - roughness) + roughness);
    float Gl = nv * (nl * (1.0 - roughness) + roughness);
    spec *= 0.5 / (Gv + Gl);
    float3 f0 = specular;
    float f90 = ComputeSpecularMicroOcclusion(f0);
    return fresnelSchlick(f0, float3(f90, f90, f90), vh) * spec;
}

float3 SpecularBRDF_Sheen(float nh, float nl, float vh, float nv, float roughness, float3 specular) {
    float sin2 = (1.0 - nh * nh);
    float spec = (2.0 + 1.0 / roughness) * pow(sin2, 0.5 / roughness) / 2.0;
    float G = 4.0 * (nl + nv - nl * nv);
    spec /= G;
    return fresnelSchlick(specular, float3(1.0, 1.0, 1.0), vh) * spec;
}

float4 SpecularBRDF_ClearCoat(float nh, float nl, float vh, float nv, float roughness, float specular) {
    float m2 = roughness * roughness;
    float spec = (nh * m2 - nh) * nh + 1.0;
    spec = m2 / (spec * spec);
    float G = (4.0 * vh * vh + 1e-5);
    spec /= G;
    return float4(spec, spec, spec, fresnelSchlick1(specular, 1.0, vh));
}

// 向きのあるつや（髪など）。N・H は、カメラから見た向き。
float3 SpecularBRDF_GGXAniso(float3 N, float3 H, float nh, float nl, float vh, float nv, float3 specular, float roughness,
                             float anisotropic, float shift) {
    float3 X = normalize(cross(N, float3(0.0, 1.0, 0.0)) + N * shift);
    float3 Y = normalize(cross(N, X) + N * shift);
    float aspect = rsqrt(1.0 - anisotropic * 0.9);
    float ax = 1.0 / (roughness * aspect);
    float ay = aspect / roughness;
    float spec = pow2(dot(X, H) * ax) + pow2(dot(Y, H) * ay) + nh * nh;
    spec = (ax * ay) / (spec * spec);
    float Gv = nl * (nv * (1.0 - roughness) + roughness);
    float Gl = nv * (nl * (1.0 - roughness) + roughness);
    spec *= 0.5 / (Gv + Gl);
    return spec * fresnelSchlick(specular, float3(1.0, 1.0, 1.0), vh);
}

// ガラスのつや。
float3 SpecularBRDF_Blinn(float nh, float smoothness) {
    float alpha = exp2(10.0 * smoothness + 1.0);
    float D = ((alpha + 2.0) / 8.0) * pow(nh, alpha);
    return float3(D, D, D);
}

float3 SubsurfaceShadingPennerSkin(float curvature, float3 color, float3 N, float3 L) {
    float nl = dot(N, L);
    float pndl = saturate(nl);
    float nndl = saturate(-nl);
    float ir = curvature;
    return color * pow2(1.0 - pndl) * pow(1.0 - nndl, 3.0 / (ir + 0.001)) * saturate(ir - 0.04);
}

// トゥーン（ray.conf の TOON_ENABLE が 1 か 2 のとき）。影の色（customB）と、境目・かたさ（customA）で決まる。
float3 ToonBasedShading(float nl, float vh, float nv, float3 shadowColor, float3 specular, float shadow, float roughness, float hardness) {
    float3 f0 = specular;
    float f90 = ComputeSpecularMicroOcclusion(f0);
    float3 fresnel = fresnelSchlick(f0, float3(f90, f90, f90), vh);
    return lerp(shadowColor, float3(1.0, 1.0, 1.0), saturate(nl * hardness + 1.0 - hardness) * shadow) * (1.0 - fresnel);
}

float3 CelShading(float nl, float3 shadowColor, float shadow, float threshold) {
    float bias = 0.02;
    float x = threshold;
    float darkness = (nl * 0.5 + 0.5) * shadow;
    return lerp(shadowColor, float3(1.0, 1.0, 1.0), smoothstep(x - bias, x, darkness));
}

// ---- material_common_2.0.fxsub（ノーマルマップ）----
// 接線の向きを、画面の隣の画素との差から作って、ノーマルマップの向きを世界の向きへ直す。
float3 ComputeTangentBinormalNormal(float3 N, float3 P, float2 coord, float3 tangentNormal) {
    float3 dp1 = ddx(P);
    float3 dp2 = ddy(P);
    float2 duv1 = ddx(coord);
    float2 duv2 = ddy(coord);
    float3 c1 = cross(dp2, N), c2 = cross(N, dp1);
    float3 T = c1 * duv1.x + c2 * duv2.x;
    float3 B = c1 * duv1.y + c2 * duv2.y;
    float scaleT = 1.0 / (dot(T, T) + 1e-6);
    float scaleB = 1.0 / (dot(B, B) + 1e-6);
    float3 t = normalize(T * scaleT), b = -normalize(B * scaleB);
    return normalize(t * tangentNormal.x + b * tangentNormal.y + N * tangentNormal.z);
}

float3 RNMBlendUnpacked(float3 n1, float3 n2) {
    n1 += float3(0.0, 0.0, 1.0);
    n2 *= float3(-1.0, -1.0, 1.0);
    return normalize(n1 * dot(n1, n2) / n1.z - n2);
}

float ComputeAmbientMicroOcclusion(float nl, float ao) {
    return saturate(abs(nl) + 2.0 * ao - 1.0);
}

float ComputeSpecularOcclusion(float nv, float ao, float smoothness) {
    return saturate(pow(nv + ao, smoothness) - 1.0 + ao);
}

// ---- ibl.fxsub ----
float3 EnvironmentSpecularCloth(float nv, float smoothness, float3 specular) {
    const float4 c0 = float4(0.24, 0.93, 0.01, 0.20);
    const float4 c1 = float4(2.00, -1.30, 0.40, 0.03);
    float s = 1.0 - nv;
    float e = s - c0.y;
    float g = c0.x * exp2(-(e * e) / (2.0 * c0.z)) + s * c0.w;
    float n = (1.0 - smoothness) * c1.x + c1.y;
    float r = max(1.0 - n * n, c1.z) * g;
    return specular * r + r * c1.w;
}

float3 FresnelSchlickGlass(float3 N, float3 V, float smoothness, float3 specular) {
    return lerp(specular, float3(1.0, 1.0, 1.0), pow5(1.0 - saturate(dot(N, V))) / (40.0 - 39.0 * smoothness));
}

// 向きのあるつやの、空の映り込みを読む向き（skylighting.fxsub）。
float3 ComputeAnisotropyDominantDir(float3 N, float3 V, float anisotropy, float shift) {
    float3 X = normalize(cross(N, float3(0.0, 1.0, 0.0)) + N * shift);
    float3 Y = normalize(cross(N, X) + N * shift);
    float3 ax = cross(-V, Y);
    float3 ay = cross(ax, Y);
    float3 bentNormal = normalize(lerp(N, ay, anisotropy * anisotropy));
    return reflect(-V, bentNormal);
}

float FresnelSchlickClearCoat(float nv, float smoothness, float specular) {
    return specular + (max(smoothness, specular) - specular) * pow5(1.0 - nv);
}

// ---- ColorGrading.fxsub ----
float3 TonemapHejl2015(float3 hdr, float whitePt) {
    float4 vh = float4(hdr, whitePt);
    float4 va = 1.425 * vh + 0.05;
    float4 vf = (vh * va + 0.004) / (vh * (va + 0.55) + 0.0491) - 0.0821;
    return vf.rgb / vf.www;
}

// ---- セルフシャドウ（ビューアの影の画像。model.frag.hlsl の ShadowDepth・ShadowTerm のくっきり版と同じ）----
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

float ShadowTerm(float3 P) {
    float4 z = mul(lightMatrix, float4(P, 1.0));
    z /= z.w;
    float2 at = float2(1.0 + z.x, 1.0 - z.y) * 0.5;
    if (any(saturate(at) != at))
        return 1.0;
    float gain = shadowInfo.w > 0.0 ? shadowInfo.w : (shadowInfo.x > 1.5 ? 8000.0 * at.y : 1500.0);
    // 影の画像の 1 画素が、寄ると大きく見えて、縁が階段になる。まわりの 5×5 か所で別々に
    // 「影か、影でないか」を決めてから、中央ほど重くして平均する（縁が、影の画像の 2 画素ぶんほどぼける）。
    // ray-mmd の影も、縁をぼかしてある（shadow の PCF）。
    float texel = 1.0 / shadowInfo.z;
    // 細かく写した影では、遮る物までの近さで影の濃さを決める（0.04 から出はじめ、0.3 離れると、いっぱい）。
    // 顔の鼻筋のように、形のうえでは光の裏へ回りかけた面が、くっきり半分だけ暗くなるのを和らげる。
    float start = shadowInfo.w > 0.0 ? 0.154 : 0.3;
    // 光に対して傾いた面では、隣の場所は奥行きが違う。面の傾き（奥行きが、影の画像の上でどれだけ変わるか）を
    // 画面の隣の画素との差から出して、見る場所ごとに自分の奥行きを直す。直さないと、傾いた面が全部うっすら影になる。
    float2 ax = ddx(at), ay = ddy(at);
    float zx = ddx(z.z), zy = ddy(z.z);
    float det = ax.x * ay.y - ax.y * ay.x;
    float2 slope = abs(det) > 1e-12 ? float2(zx * ay.y - zy * ax.y, zy * ax.x - zx * ay.x) / det : float2(0.0, 0.0);
    float limit = 3.0 / gain / texel; // 縁の画素などで、傾きが飛ぶのを抑える（1 画素で、影の境目の幅の 3 倍まで）
    slope = clamp(slope, -limit, limit);
    float sum = 0.0, weight = 0.0;
    for (int y = -2; y <= 2; ++y)
        for (int x = -2; x <= 2; ++x) {
            float w = (3.0 - abs((float)x)) * (3.0 - abs((float)y));
            float2 offset = float2((float)x, (float)y) * texel;
            float depth = ShadowDepth(at + offset);
            sum += w * (1.0 - saturate(max(z.z + dot(slope, offset) - depth, 0.0) * gain - start));
            weight += w;
        }
    return sum / weight;
}

// ---- 顔の SDF 影（書き出す material_common_sdf.fxsub の SdfShade と同じ式）----
float SdfValue(float s) { return s + 0.5 * saturate(s * 40.0 - 39.0) - 0.5 * saturate(1.0 - s * 40.0); }

// 画像の値の段（1/255 刻み）をならし、境目をぼかすほど影の形もぼかす（書き出す .fx と同じ式。gen/facing.hlsli も同じ）。
float4 SdfSmooth(float2 uv, float soft, bool alpha) {
    float4 center = sdfMap.Sample(sdfSampler, uv);
    float reach = min(0.03 + 0.35 * soft, 0.1), range = 1.0 / (0.012 + 0.3 * soft + 40.0 * soft * soft);
    float4 sum = center * 0.001, all = float4(0.001, 0.001, 0.001, 0.001);
    for (int i = 0; i < 40; ++i) {
        float part = (float(i) + 0.5) / 40.0, turn = float(i) * 2.39996;
        float2 off = float2(cos(turn), sin(turn)) * (sqrt(part) * reach);
        float4 value = sdfMap.SampleGrad(sdfSampler, uv + off, float2(reach * 0.095, 0.0), float2(0.0, reach * 0.095));
        float4 away = (value - center) * range;
        float4 w = saturate(1.0 - away * away * 0.25);
        w *= w * (exp(-2.0 * part) * saturate((alpha ? value.a : max(max(value.r, value.g), value.b)) * 40.0));
        sum += value * w;
        all += w;
    }
    return sum / all;
}
// 1 で明るい、0 で影。光が顔の正面から横へ回るほど、画像の値が小さい所から影になる。
float SdfShade(float2 coord, float3 L) {
    float3 F = headFront.xyz, U = headUp.xyz, R = headRight.xyz;
    float2 back = float2(1.0 - coord.x, coord.y);
    float4 rawHere = sdfMap.Sample(sdfSampler, coord), rawThere = sdfMap.Sample(sdfSampler, back);
    float4 here = SdfSmooth(coord, sdfInfo.y, false), there = SdfSmooth(back, sdfInfo.y, false);
    float lightUp = dot(L, U);
    float lightRight = dot(L, R);
    float k = saturate(lightRight / 0.06 * 0.5 + 0.5);
    if (sdfInfo.z > 0.5)
        k = 1.0 - k;
    float fromLeft = sdfInfo.w > 0.5 ? (here.r + here.g) * 0.5 : here.r;
    float fromRight = sdfInfo.w > 0.5 ? (there.r + there.g) * 0.5 : there.r;
    float seen = sdfInfo.w > 0.5 ? max(max(rawHere.r, rawHere.g), max(rawThere.r, rawThere.g)) : max(rawHere.r, rawThere.r);
    float3 H = L - U * lightUp;
    float size = length(H);
    float angle = acos(clamp(dot(H, F) / max(size, 0.0001), -1.0, 1.0)) / 3.14159265 * saturate(size * 20.0);
    float edge = lerp(SdfValue(fromLeft), SdfValue(fromRight), k) - angle;
    float lit = smoothstep(-sdfInfo.y, sdfInfo.y, edge);
    // 画像に何も描いていない所（顔の外）は、影にしない。
    return lerp(1.0, lit, saturate(seen * 40.0));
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

float4 main(Input input) : SV_Target0 {
    // 材質の値（material_common_2.0.fxsub の GetAlbedo・GetSpecular・EncodeGbuffer と同じ決まり）。
    float4 base = switches.x > 0.5 ? baseTexture.Sample(baseSampler, input.uv) : float4(1.0, 1.0, 1.0, 1.0);
    float alpha = base.a * diffuse.a;
    if (alpha < 1.0 / 255.0)
        discard;
    float3 albedoColor = switches.x > 0.5 ? base.rgb * diffuse.rgb : diffuse.rgb;
    albedoColor = srgb2linear(albedoColor) * albedoScale.rgb;
    float smoothness = surface.x, metalness = surface.y;
    // 質感の画像（GetSmoothness・GetMetalness・GetOcclusion）。つまみは倍率。
    if (mapOn.z > 0.5) {
        float value = smoothnessMap.Sample(smoothnessSampler, input.uv * mapLoop.z).r;
        if (mapOn2.z > 1.5)
            value = 1.0 - value;
        else if (mapOn2.z > 0.5)
            value = 1.0 - sqrt(value);
        smoothness = saturate(value * surface.x);
    }
    if (mapOn.w > 0.5)
        metalness = saturate(metalnessMap.Sample(metalnessSampler, input.uv * mapLoop.w).r * surface.y);
    float visibility = mapOn2.x > 0.5 ? saturate(occlusionMap.Sample(occlusionSampler, input.uv * mapLoop2.x).r) : 1.0;
    if (sdfInfo.x > 0.5)
        visibility *= SdfShade(input.uv, normalize(toLight.xyz));
    int lightModel = (int)(surface.w + 0.5);
    bool lit = any(emissive.rgb * emissive.a > 0.0);
    if (lit && lightModel == SHADINGMODELID_DEFAULT)
        lightModel = SHADINGMODELID_EMISSIVE;
    float f0 = saturate(0.08 * surface.z);
    float3 albedo = albedoColor * (1.0 - metalness);
    float3 specular = lerp(float3(f0, f0, f0), max(0.02, albedoColor), metalness);
    float customA = custom.x;
    float3 customB = custom.yzw;
    if (lightModel != SHADINGMODELID_DEFAULT) {
        // 種類のある材質では、反射の色は明るさだけになる（ray-mmd は画像の枠が足りないので、そうしている）。
        float gray = luminance(specular);
        specular = float3(gray, gray, gray);
        if (lightModel != SHADINGMODELID_GLASS)
            customB *= (1.0 - metalness);
    }

    float3 P = eye.xyz - input.toEye;
    float3 V = normalize(input.toEye);
    float3 N = normalize(input.normal);
    // ノーマルマップ（GetNormal）。
    if (mapOn.x > 0.5 || mapOn.y > 0.5) {
        float3 tangentNormal = float3(0.0, 0.0, 1.0);
        if (mapOn.x > 0.5) {
            tangentNormal = normalMap.Sample(normalSampler, input.uv * mapLoop.x).rgb * 2.0 - 1.0;
            tangentNormal.rg *= mapLoop2.z;
            tangentNormal = normalize(tangentNormal);
        }
        if (mapOn.y > 0.5) {
            float3 detail = normalSubMap.Sample(normalSubSampler, input.uv * mapLoop.y).rgb * 2.0 - 1.0;
            detail.rg *= mapLoop2.w;
            detail = normalize(detail);
            tangentNormal = mapOn.x > 0.5 ? RNMBlendUnpacked(tangentNormal, detail) : detail;
        }
        N = ComputeTangentBinormalNormal(N, P, input.uv, tangentNormal);
    }
    float3 L = normalize(toLight.xyz);
    float3 H = normalize(V + L);
    float nh = saturate(dot(N, H));
    float nl = saturate(dot(N, L));
    float vh = saturate(dot(V, H));
    float nv = abs(dot(N, V)) + 1e-5;
    float roughness = max(SmoothnessToRoughness(smoothness), 0.001);

    float shadow = 1.0;
    if (shadowInfo.x > 0.5 && shadowInfo.y > 0.5)
        // 細かく写した影では、面を法線の向きへ少し浮かせてから調べる。顔のように、陰影用の法線を形より平らに
        // 直してあるモデルで、光に対して寝た面が自分の影に入って、顔の半分が暗くなるのを防ぐ。
        shadow = ShadowTerm(P + (shadowInfo.w > 0.0 ? normalize(input.normal) * 0.08 : float3(0.0, 0.0, 0.0)));

    // ---- 照明（ShadingMaterial・SurfaceEnergy）----
    // 陰の画像は、照明にも効く（SurfaceEnergy の occlusion）。
    float occlusion = ComputeAmbientMicroOcclusion(nl, visibility) * shadow;
    float3 sunDiffuse = BurleyBRDF(nl, nv, vh, roughness) * nl * occlusion;
    if (lightModel == SHADINGMODELID_CEL)
        sunDiffuse = CelShading(dot(N, L), customB, occlusion, customA);
    else if (lightModel == SHADINGMODELID_TONEBASED)
        sunDiffuse = ToonBasedShading(dot(N, L), vh, nv, customB, specular, visibility * shadow, roughness, customA);
    float3 sunSpecular;
    if (lightModel == SHADINGMODELID_CLOTH) {
        float3 spec1 = SpecularBRDF_GGX(nh, nl, vh, nv, roughness, specular);
        float3 spec2 = SpecularBRDF_Sheen(nh, nl, vh, nv, roughness, customB);
        sunSpecular = lerp(spec1, spec2, customA);
    } else if (lightModel == SHADINGMODELID_CLEAR_COAT) {
        float clearcoat = max(SmoothnessToRoughness(customA), 0.001);
        float3 spec1 = SpecularBRDF_GGX(nh, nl, vh, nv, roughness, specular);
        float4 spec2 = SpecularBRDF_ClearCoat(nh, nl, vh, nv, clearcoat, 0.04);
        sunSpecular = lerp(spec1, spec2.rgb, spec2.a);
    } else if (lightModel == SHADINGMODELID_GLASS) {
        sunSpecular = SpecularBRDF_Blinn(nh, smoothness);
    } else if (lightModel == SHADINGMODELID_ANISOTROPY) {
        // ray-mmd は、カメラから見た向きで計算する（上の向きが、画面の上）。
        float3 viewN = float3(dot(N, cameraRight.xyz), dot(N, cameraUp.xyz), dot(N, cameraForward.xyz));
        float3 viewH = float3(dot(H, cameraRight.xyz), dot(H, cameraUp.xyz), dot(H, cameraForward.xyz));
        sunSpecular = SpecularBRDF_GGXAniso(viewN, viewH, nh, nl, vh, nv, specular, roughness, customA, customB.r);
    } else {
        sunSpecular = SpecularBRDF_GGX(nh, nl, vh, nv, roughness, specular);
    }
    sunSpecular *= nl * occlusion;
    float3 subsurface = float3(0.0, 0.0, 0.0);
    if (lightModel == SHADINGMODELID_SKIN || lightModel == SHADINGMODELID_SUBSURFACE)
        subsurface = SubsurfaceShadingPennerSkin(customA, customB, N, L);
    float3 lightDiffuse = (sunDiffuse + subsurface * shadow) * sun.rgb;
    lightDiffuse += shadowColor.rgb * (1.0 - shadow); // 影の色（ShadingMaterial の mColorShadowSunP）
    float3 lightSpecular = sunSpecular * sun.rgb;

    // ---- 空の明かり（skylighting.fxsub の ShadingMaterial）----
    float3 R = reflect(-V, N);
    float mip = lerp(env.x, 0.0, smoothness * smoothness);
    float3 fresnel;
    if (lightModel == SHADINGMODELID_CLOTH) {
        fresnel = EnvironmentSpecularCloth(nv, smoothness, customB);
    } else {
        // 表は sRGB の画像として読まれる（ray-mmd の SRGBTexture = TRUE）。
        float2 brdf = srgb2linear(brdfLut.SampleLevel(brdfSampler, float2(nv, smoothness), 0.0).rgb).rg;
        fresnel = specular * brdf.r + brdf.g;
    }
    if (lightModel == SHADINGMODELID_ANISOTROPY)
        R = ComputeAnisotropyDominantDir(N, V, customA, customB.r);
    float3 prefilteredDiffuse = DecodeRGBT(envDiffuse.SampleLevel(envDiffuseSampler, ComputeSphereCoord(N), 0.0));
    float2 coordR = ComputeSphereCoord(R);
    float3 prefilteredSpecular = DecodeRGBT(envSpecular.SampleLevel(envSpecularSampler, coordR, mip));
    float3 skyDiffuse = prefilteredDiffuse * env.y;
    float3 skySpecular = prefilteredSpecular * fresnel;
    if (lightModel == SHADINGMODELID_CLEAR_COAT) {
        float level = lerp(env.x, 0.0, customA * customA);
        float coat = FresnelSchlickClearCoat(nv, customA, 0.04);
        skySpecular = lerp(skySpecular, DecodeRGBT(envSpecular.SampleLevel(envSpecularSampler, coordR, level)), coat);
    } else if (lightModel == SHADINGMODELID_SKIN || lightModel == SHADINGMODELID_SUBSURFACE || lightModel == SHADINGMODELID_GLASS) {
        float3 scattering = prefilteredDiffuse + DecodeRGBT(envDiffuse.SampleLevel(envDiffuseSampler, ComputeSphereCoord(-N), 0.0));
        skyDiffuse += scattering * customB * customA * 0.5 * env.w;
    }
    skySpecular *= env.z;
    // 陰の画像は、空の明かりと映り込みにも効く（ShadingImageBasedLighting）。
    skyDiffuse *= visibility;
    skySpecular *= ComputeSpecularOcclusion(nv, visibility, smoothness);

    float3 lighting = (lightDiffuse + skyDiffuse) * albedo + lightSpecular + skySpecular;
    if (lightModel == SHADINGMODELID_GLASS) {
        // ガラス（ShadingTransparentPS）: 向こうの絵を、屈折（customA）でずらして透かす。
        // ビューアは 1 回で描くので、向こうの絵のかわりに、その向きの空を読む（後ろにあるモデルは透けて見えない）。
        float3 behind = normalize(-V - (N - V * dot(N, V)) * customA * 0.04 * 8.0);
        float3 prefilteredRefract = DecodeRGBT(envSpecular.SampleLevel(envSpecularSampler, ComputeSphereCoord(behind), 0.0));
        float3 dielectricColor = max(0.02, albedo);
        float3 trans = lerp(specular, float3(1.0, 1.0, 1.0), 1.0 - saturate(dot(normalize((L + V) / 2.0), -L)));
        float3 glassFresnel = FresnelSchlickGlass(N, V, smoothness, specular);
        lighting = lerp(prefilteredRefract * dielectricColor, lighting, glassFresnel * alpha);
        lighting += customA * customB * trans * saturate(dot(N, -L));
        alpha = 1.0; // 透かした絵を、もう混ぜてある
    }
    // 光る所の画像（GetEmissiveColor）: 画像の色を使い、「光る色」を掛ける。
    float3 glow = srgb2linear(emissive.rgb);
    if (mapOn2.y > 0.5) {
        float4 picture = emissiveMap.Sample(emissiveSampler, input.uv * mapLoop2.y);
        glow = srgb2linear(picture.rgb * picture.a) * emissive.rgb;
    }
    if (lightModel == SHADINGMODELID_EMISSIVE)
        lighting += glow * emissive.a * lerp(float3(1.0, 1.0, 1.0), float3(0.6, 0.45, 0.25), pow(1.0 - saturate(dot(N, V)), 2.5));

    // ---- 露出・トーン・色空間（PostProcessHDR.fxsub。HDR_TONEMAP_OPERATOR 4）----
    float3 color = lighting * sun.a;
    color = saturate(TonemapHejl2015(color, 4.0));
    color = linear2srgb(color);
    return float4(color, alpha);
}

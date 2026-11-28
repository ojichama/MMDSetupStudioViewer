// AlternativeFull と同じ見え方で描く、モデルのピクセルシェーダー（AlternativeFull モード）。
// 計算の順番と値の意味は AlternativeFull（MME のエフェクト）に合わせてある。式はここで書き直したもので、
// エフェクトのコードは入っていない。書き出す .fx は、ユーザーの手元の AlternativeFull.fxsub を読み込む。
//
// 違う所: 影は、MMD標準のほかの種類でも、ビューアのセルフシャドウの画像で描く（ExcellentShadow は、濃さとぼけ方を合わせてある）。
// ExShadowSSAO（すき間の影）は、ぼかしの代わりに、読む点を増やしてある。エッジの太さには効かない。
Texture2D<float4> baseTexture : register(t0, space2);
SamplerState baseSampler : register(s0, space2);
Texture2D<float4> toonTexture : register(t1, space2);
SamplerState toonSampler : register(s1, space2);
Texture2D<float4> sphereTexture : register(t2, space2);
SamplerState sphereSampler : register(s2, space2);
Texture2D<float4> hintTexture : register(t3, space2); // シェーディングヒント。rgb: 明暗、a: ハイライト（小さいほど光る）
SamplerState hintSampler : register(s3, space2);
Texture2D<float4> shadowColorTexture : register(t4, space2);
SamplerState shadowColorSampler : register(s4, space2);
Texture2D<float4> highlightTexture : register(t5, space2);
SamplerState highlightSampler : register(s5, space2);
Texture2D<float4> biasTexture : register(t6, space2);
SamplerState biasSampler : register(s6, space2);
Texture2D<float4> normalTexture : register(t7, space2);
SamplerState normalSampler : register(s7, space2);
Texture2D<float4> edgeTexture : register(t8, space2);
SamplerState edgeSampler : register(s8, space2);
Texture2D<float4> sdfMap : register(t9, space2);      // 顔の SDF 影（AlternativeFull には無い枠）
SamplerState sdfSampler : register(s9, space2);
Texture2D<float> shadowMap : register(t10, space2);
Texture2D<float4> dropMask : register(t11, space2); // 2D ドロップシャドウ（3D の絵と同じ大きさ。赤が影）
Texture2D<float> mmdShadowMap : register(t13, space2); // MMD標準の影の画像（拡張ExcellentShadow が一緒に使う）
Texture2D<float> aoMap : register(t14, space2);        // すき間の影（3D の絵と同じ大きさ）
Texture2D<float4> depthMap : register(t12, space2); // 面の向きと、カメラからの奥行き（3D の絵と同じ大きさ。奥行き 0 は背景）

cbuffer Material : register(b0, space3) {
    float4 color;         // 環境色 + 拡散色 × 照明（1 で頭打ち）、アルファ
    float4 toLight;
    float4 eye;
    float4 specular;      // rgb: スペキュラ × 照明、a: 鋭さ
    float4 cameraRight;
    float4 cameraUp;
    float4 shadowTint;    // rgb: 影の傾向色、a: 照明の色
    float4x4 lightMatrix;
    float4 shadowInfo;    // x: セルフシャドウのモード（0 なら、影なしの計算）、y: 影の種類、z: 影の画像の一辺、w: 影の濃さの係数（0 なら MMD の決まり）
    float4 base;          // x: テクスチャあり、y: スフィア（0 なし、1 乗算、2 加算）、z: ドロップシャドウ、w: 半透明の所をぼかさずに読む
    float4 highlight;     // x: 強調、y: 地味、z: 強さ、w: 画像あり
    float4 selfMul;       // x: 使う、y: 強さ、z: 影色と乗算しない、w: 明るさを 1 で止める
    float4 reflection;    // x: スペキュラ、y: 金属的、z: 倍率、w: スフィアの倍率（0 ならスフィアなし）
    float4 images;        // x: シャドウテクスチャ、y: 影傾向、z: 法線、w: ヒント画像あり
    float4 normalInfo;    // x: くり返し、y: 視差（0 なら無し）、z: 影傾向の強さ（1 - モーフ）、w: 法線を光へ寄せる量
    float4 edge;          // x: エッジを描く回、y: 色の濃さ、z: 色の暗さ、w: エッジの色の画像
    float4 shadowUse;     // x: 影の濃さ、y: 簡易ソフト（0 なら無し）、z: ヒント計算後に処理
    float4 lighting;      // x: ランバート、y: 係数、z: 反対の面まで諧調、w: リム
    float4 fills;         // x: フィル 1（0 なら無し）、y: フィル 2、z: リムの強さ、w: リムの鋭さ
    float4 fillOn;        // x: フィル 1、y: フィル 2
    float4 sdfA;          // x: 使う割合（0 なら無し）、y: 画像の入れ方、z: 値の決まり、w: 左右を入れ替える
    float4 sdfB;          // x: 影の来る早さ、y: 正面のなじませ、z: 上下の光、w: 真っ黒な所は普通の影
    float4 sdfC;          // x: やわらかさ、y: ほかの影を落とさない、z: 2D ドロップシャドウの形を絵に出す
    float4x4 mmdMatrix;   // MMD標準の影の行列
    float4 esInfo;        // x: ぼかしの倍率、y: Si、z: MMD標準の影も重ねる、w: トゥーンの影の効き方
    float4 mmdLight;      // MMD の照明（toLight は、拡張ExcellentShadow では別の光）
    float4 aoInfo;        // x: すき間の影の濃さ（0 なら無し）、y: 判定強度、z: 判定減衰度
    float4 pane;          // このビューの、絵の中の場所（左・上・幅・高さ）
    float4 headFront;     // 顔の前・上・キャラの右・頭のボーンの位置
    float4 headUp;
    float4 headRight;
    float4 headCenter;
};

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

float Largest(float3 v) { return max(v.r, max(v.g, v.b)); }
float Power(float x, float p) { return pow(max(x, 1e-6), p); }
float3 Power3(float3 x, float p) { return pow(max(x, 1e-6), p); }

// ---- 影の画像 ----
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

// MMD標準のシャドウの、その場所の影の量（0 なし、1 影）。
float Blocked(float z, float2 at, float gain) { return saturate(max(z - ShadowDepth(at), 0.0) * gain - 0.3); }

// MMD標準: 影の中の量。簡易ソフトシャドウなら、まわり 8 か所の重みつきの平均。
float MmdShadow(float3 P) {
    float4 z = mul(lightMatrix, float4(P, 1.0));
    z /= z.w;
    float2 at = float2(1.0 + z.x, 1.0 - z.y) * 0.5;
    if (any(saturate(at) != at))
        return 0.0;
    bool second = shadowInfo.x > 1.5;
    float gain = second ? 8000.0 * at.y : 1500.0;
    if (shadowUse.y <= 0.0)
        return Blocked(z.z, at, gain);
    float reach = shadowUse.y / 8192.0;
    float sum = 2.0 * Blocked(z.z, second ? at + float2(reach, 0.0) : at, gain);
    for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x) {
            if (x == 0 && y == 0)
                continue;
            if (second && x == 1 && y == 0)
                continue;
            sum += Blocked(z.z, at + float2(x, y) * reach, gain);
        }
    return saturate(sum / 9.0);
}

// ほかの種類: 写っている所に合わせた細かい影の画像を、縁をならして読む（ray.frag.hlsl の ShadowTerm と同じ考え方）。
float SmoothShadow(float3 P) {
    float4 z = mul(lightMatrix, float4(P, 1.0));
    z /= z.w;
    float2 at = float2(1.0 + z.x, 1.0 - z.y) * 0.5;
    float2 ax = ddx(at), ay = ddy(at);
    float zx = ddx(z.z), zy = ddy(z.z);
    if (any(saturate(at) != at))
        return 0.0;
    float gain = shadowInfo.w > 0.0 ? shadowInfo.w : (shadowInfo.x > 1.5 ? 8000.0 * at.y : 1500.0);
    float start = shadowInfo.w > 0.0 ? 0.154 : 0.3, texel = 1.0 / shadowInfo.z;
    float det = ax.x * ay.y - ax.y * ay.x;
    float2 slope = abs(det) > 1e-12 ? float2(zx * ay.y - zy * ax.y, zy * ax.x - zx * ay.x) / det : float2(0.0, 0.0);
    float limit = 3.0 / gain / texel;
    slope = clamp(slope, -limit, limit);
    float sum = 0.0, weight = 0.0;
    for (int y = -2; y <= 2; ++y)
        for (int x = -2; x <= 2; ++x) {
            float w = (3.0 - abs((float)x)) * (3.0 - abs((float)y));
            float2 offset = float2((float)x, (float)y) * texel;
            sum += w * saturate(max(z.z + dot(slope, offset) - ShadowDepth(at + offset), 0.0) * gain - start);
            weight += w;
        }
    return sum / weight;
}

// ExcellentShadow: 影の画像は粗く（1 点が約 0.085）、影は遮る物から離れるほど濃くなり、縁は離れるほどぼける。
// 光の当たる割合を返す（1 当たる）。
float MmdGap(float3 z, float2 at) {
    float2 spot = at * shadowInfo.z - 0.5;
    int last = (int)shadowInfo.z - 1;
    int2 cell = (int2)floor(spot);
    float2 f = spot - floor(spot);
    int2 a = clamp(cell, 0, last), b = clamp(cell + 1, 0, last);
    float d = lerp(lerp(mmdShadowMap.Load(int3(a, 0)), mmdShadowMap.Load(int3(b.x, a.y, 0)), f.x),
                   lerp(mmdShadowMap.Load(int3(a.x, b.y, 0)), mmdShadowMap.Load(int3(b, 0)), f.x), f.y);
    return 1.0 - saturate(max(z.z - d, 0.0) * (shadowInfo.x > 1.5 ? 8000.0 * at.y - 0.3 : 1499.7));
}

// MMD標準の影を重ねる（ExcellentShadow の MMDSHADOW_USING。近くでは、こちらのほうが細かい）。
float WithMmdShadow(float lit, float gap, float3 P, float3 N, float3 V) {
    float4 z = mul(mmdMatrix, float4(P, 1.0));
    z /= z.w;
    float2 at = float2(1.0 + z.x, 1.0 - z.y) * 0.5;
    if (any(saturate(at) != at) || z.z > 1.0)
        return lit;
    float grain = 1.0 / 3000.0;
    float comp = (MmdGap(z.xyz, at) + MmdGap(z.xyz, at + float2(grain, 0.0)) + MmdGap(z.xyz, at - float2(grain, 0.0)) +
                  MmdGap(z.xyz, at + float2(0.0, grain)) + MmdGap(z.xyz, at - float2(0.0, grain))) / 5.0;
    float mixed = saturate(4.0 * (1.0 - length(z.xy)));
    comp = lerp(lerp(lit, comp, mixed), min(lit, lerp(1.0, comp, mixed)), saturate(gap * 0.0462));
    return lerp(lit, comp, pow(saturate(dot(V, N) * 1.7), 0.7));
}

float EsShadow(float3 P, float3 N, float3 V, float away) {
    float4 z = mul(lightMatrix, float4(P, 1.0));
    z /= z.w;
    float2 at = float2(1.0 + z.x, 1.0 - z.y) * 0.5;
    float2 ax = ddx(at), ay = ddy(at);
    float zx = ddx(z.z), zy = ddy(z.z);
    float lit = 1.0;
    if (shadowInfo.w <= 0.0) {
        lit = 1.0 - SmoothShadow(P); // 影の画像が、写っている所に合っていない
    } else if (!any(saturate(at) != at)) {
        float2 uvUnit = float2(length(lightMatrix[0].xyz), length(lightMatrix[1].xyz)) * 0.5; // 世界の 1 あたり
        float zUnit = length(lightMatrix[2].xyz);
        float det = ax.x * ay.y - ax.y * ay.x;
        float2 slope = abs(det) > 1e-12 ? float2(zx * ay.y - zy * ax.y, zy * ax.x - zx * ay.x) / det : float2(0.0, 0.0);
        slope = clamp(slope, -4.0 * zUnit / uvUnit.x, 4.0 * zUnit / uvUnit.x);
        float grain = (esInfo.z > 0.5 ? 0.0635 : 0.085) * esInfo.y, wide = 0.0379 * esInfo.x * max(1.0, esInfo.y);
        float reach = sqrt(grain * grain * 0.25 + wide * wide * 4.8);
        float gap = 0.0, weight = 0.0;
        int i;
        for (i = 0; i < 16; ++i) {
            float part = (i + 0.5) / 16.0, turn = i * 2.39996, w = exp(-2.0 * part);
            float2 off = float2(cos(turn), sin(turn)) * (sqrt(part) * 2.0 * reach) * uvUnit;
            gap += w * max(z.z + dot(slope, off) - ShadowDepth(at + off), 0.0);
            weight += w;
        }
        gap /= weight * zUnit;
        float soft = wide * (sqrt(0.01154 * gap / pow(esInfo.y, 2.5)) + 0.0006 * away);
        reach = sqrt(grain * grain * 0.36 + soft * soft);
        float sum = 0.0;
        weight = 0.0;
        for (i = 0; i < 32; ++i) {
            float part = (i + 0.5) / 32.0, turn = i * 2.39996, w = exp(-2.0 * part);
            float2 off = float2(cos(turn), sin(turn)) * (sqrt(part) * 2.0 * reach) * uvUnit;
            sum += w * saturate(max(z.z + dot(slope, off) - ShadowDepth(at + off), 0.0) / zUnit * 0.577 / esInfo.y);
            weight += w;
        }
        lit = 1.0 - sum / weight;
        if (esInfo.z > 0.5)
            lit = WithMmdShadow(lit, gap, P, N, V);
    }
    return min(lit, saturate(dot(N, mmdLight.xyz) * esInfo.w)); // トゥーンのある材質では、光に背いた面も影
}

// すき間の影（alt_ao.frag が描いたもの）を、同じ面の近くの点とならして読む。
float Crevice(float2 pixel) {
    int2 at = int2(pixel);
    float4 here = depthMap.Load(int3(at, 0));
    float sum = aoMap.Load(int3(at, 0)), weight = 1.0;
    if (here.w <= 0.0)
        return 0.0;
    int2 low = int2(pane.xy), high = int2(pane.xy + pane.zw) - 1;
    for (int y = -4; y <= 4; ++y)
        for (int x = -4; x <= 4; ++x) {
            int2 spot = clamp(at + int2(x, y), low, high);
            float4 there = depthMap.Load(int3(spot, 0));
            float w = exp(-(x * x + y * y) / 12.0) * step(abs(there.w - here.w), 0.03 * here.w) * step(0.4, dot(there.xyz, here.xyz));
            sum += w * aoMap.Load(int3(spot, 0));
            weight += w;
        }
    return sum / weight;
}

// ---- 反射 ----
// 金属的: Beckmann の分布（粗さ 0.35）、幾何減衰、屈折率 20 のフレネル。
float3 MetalReflection(float3 L, float3 N, float3 V, float3 tint) {
    float3 H = normalize(L + V);
    float nv = dot(N, V), nh = dot(N, H), vh = dot(V, H), nl = dot(N, L), lh = dot(L, H);
    float m2 = 0.35 * 0.35, c2 = nh * nh;
    float spread = exp((c2 - 1.0) / (m2 * c2)) / (4.0 * m2 * c2 * c2);
    float masking = min(1.0, min(2.0 * nh * nv / vh, 2.0 * nh * nl / vh));
    float g = sqrt(400.0 + lh * lh - 1.0);
    float a = (g - lh) / (g + lh), b = (lh * (g + lh) - 1.0) / (lh * (g - lh) + 1.0);
    float value = 0.5 * a * a * (1.0 + b * b) * spread * masking / nv;
    return value > 0.0 ? value * tint : float3(0.0, 0.0, 0.0); // 割れない値は 0
}

// ---- 法線 ----
// 画面の隣の画素との差から作る、UV の向きの枠。
float3x3 UvFrame(float3 N, float3 V, float2 uv) {
    float3 vx = ddx(V), vy = ddy(V);
    float2 ux = ddx(uv), uy = ddy(uv);
    float3 across = cross(vx, vy);
    float3 r0 = cross(vy, across), r1 = cross(across, vx);
    return float3x3(normalize(ux.x * r0 + uy.x * r1), normalize(ux.y * r0 + uy.y * r1), N);
}

// ---- 顔の SDF 影（書き出す AlternativeFull_sdf.fxsub の SdfShade と同じ式）----
float SdfAngleOf(float v) {
    float s = v;
    if (sdfA.z > 1.5)
        s = acos(clamp(2.0 * v - 1.0, -1.0, 1.0)) / 3.14159265;
    else if (sdfA.z > 0.5)
        s = acos(clamp(1.0 - 2.0 * v, -1.0, 1.0)) / 3.14159265;
    return s + 0.5 * saturate(s * 40.0 - 39.0) - 0.5 * saturate(1.0 - s * 40.0);
}
float SdfTurn(float3 F, float3 H) {
    float size = length(H);
    return acos(clamp(dot(H, F) / max(size, 0.0001), -1.0, 1.0)) / 3.14159265 * saturate(size * 20.0);
}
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
float2 SdfShade(float2 uv, float3 P, float3 L) {
    float3 F = headFront.xyz, U = headUp.xyz, R = headRight.xyz;
    float2 back = float2(1.0 - uv.x, uv.y);
    float4 rawHere = sdfMap.Sample(sdfSampler, uv), rawThere = sdfMap.Sample(sdfSampler, back);
    bool alpha = sdfA.y > 3.5 && sdfA.y < 4.5;
    float4 here = SdfSmooth(uv, sdfC.x, alpha), there = SdfSmooth(back, sdfC.x, alpha);
    float lightUp = dot(L, U), lightRight = dot(L, R);
    float k = saturate(lightRight / sdfB.y * 0.5 + 0.5);
    if (sdfA.w > 0.5)
        k = 1.0 - k;
    float mode = sdfA.y;
    float fromLeft = here.r, fromRight = here.g, seen = max(rawHere.r, rawHere.g);
    if (mode > 4.5) {
        fromLeft = (here.r + here.g) * 0.5;
        fromRight = (there.r + there.g) * 0.5;
        seen = max(max(rawHere.r, rawHere.g), max(rawThere.r, rawThere.g));
    } else if (mode > 3.5) {
        fromLeft = here.a;
        fromRight = there.a;
        seen = max(rawHere.a, rawThere.a);
    } else if (mode > 2.5) {
        float side = saturate(dot(P - headCenter.xyz, R) * 20.0 + 0.5);
        fromLeft = lerp(here.r, here.g, side);
        fromRight = lerp(here.g, here.r, side);
    } else if (mode > 0.5 && mode < 1.5) {
        fromRight = there.r;
        seen = max(rawHere.r, rawThere.r);
    }
    float edgeAt = lerp(SdfAngleOf(fromLeft), SdfAngleOf(fromRight), k) - SdfTurn(F, L - U * lightUp) - sdfB.x;
    float four = mode > 1.5 && mode < 2.5 ? 1.0 : 0.0;
    float kv = lerp(1.0, saturate(lightUp / sdfB.y * 0.5 + 0.5), four);
    float tall = lerp(SdfAngleOf(here.a), SdfAngleOf(here.b), kv) - SdfTurn(F, L - R * lightRight) - sdfB.x;
    float keep = lerp(saturate(lightUp), 1.0, four) * saturate(1.0 - abs(lightRight));
    edgeAt = lerp(edgeAt, min(edgeAt, tall), keep * sdfB.z);
    return float2(smoothstep(-sdfC.x, sdfC.x, edgeAt), sdfA.x * lerp(1.0, saturate(seen * 40.0), sdfB.w));
}

float4 Hint(float d) {
    float at = saturate(d);
    if (images.w < 0.5)
        return float4(at, at, at, 1.0); // 画像が無い: そのままの諧調
    return hintTexture.Sample(hintSampler, float2(at, 0.0));
}

float4 main(Input input) : SV_Target0 {
    float2 uv = input.uv;
    if (edge.x > 0.5 && edge.w > 0.5)
        return saturate(edgeTexture.Sample(edgeSampler, uv));
    float3 L = normalize(toLight.xyz);
    float3 N = normalize(lerp(normalize(input.normal), L, normalInfo.w));
    float3 V = normalize(input.toEye);
    float3 P = eye.xyz - input.toEye;
    bool casting = shadowInfo.x > 0.5; // MMD の「セルフシャドウあり」の計算をするか

    if (images.z > 0.5) {
        float3x3 frame = UvFrame(N, V, uv);
        if (normalInfo.y > 0.0) {
            float height = normalTexture.Sample(normalSampler, uv * normalInfo.x).a;
            float3 tangentEye = normalize(mul(V, frame));
            uv += normalInfo.y * height * tangentEye.xy;
        }
        N = normalize(mul(normalTexture.Sample(normalSampler, uv * normalInfo.x).rgb * 2.0 - 1.0, frame));
    }

    // ---- 明るさ d ----
    bool wrap = lighting.z > 0.5; // 光と反対の面まで諧調を拡張する
    float nl = dot(N, L), nv = dot(N, V);
    float d = wrap ? (1.0 + nl) * 0.5 : saturate(nl);
    float2 sdfLight = float2(0.0, 0.0);
    if (sdfA.x > 0.0) {
        sdfLight = SdfShade(uv, P, normalize(mmdLight.xyz));
        d = lerp(d, sdfLight.x, sdfLight.y);
    }
    float ds = 1.0;
    if (casting) {
        if (shadowInfo.y < 0.5)
            ds = 1.0 - MmdShadow(P) * shadowUse.x;
        else if (shadowInfo.y < 1.5)
            ds = lerp(d, 1.0 - SmoothShadow(P), shadowUse.x); // AbsoluteShadow
        else if (shadowInfo.y < 3.5)
            ds = lerp(1.0, EsShadow(P, N, V, length(input.toEye)), shadowUse.x); // ExcellentShadow・拡張ExcellentShadow
        else
            ds = 1.0 - SmoothShadow(P) * shadowUse.x;
    }
    float drop = 1.0;
    if (base.z > 0.5)
        drop = 1.0 - dropMask.Load(int3(int2(input.position.xy), 0)).r * shadowUse.x;
    ds *= drop;
    if (sdfC.y > 0.5)
        ds = lerp(ds, drop, sdfLight.y);
    if (!casting)
        d *= drop;
    else if (shadowUse.z < 0.5)
        d *= ds;
    if (lighting.x > 0.5) {
        float soft = d * lighting.y + (1.0 - lighting.y);
        d = soft * soft;
    }
    d = max(d, 0.0);
    float other = dot(normalize(N * float3(-1.0, -1.0, 1.0)), L); // 光の、左右と上下が反対の向き
    bool wide = casting && wrap;
    if (fillOn.x > 0.5) {
        if (!casting)
            d = max(d, nv * fills.x);
        else
            d += wide ? (1.0 + nv) * 0.5 * fills.x * 0.1 : max(0.0, nv * fills.x);
    }
    if (fillOn.y > 0.5)
        d += wide ? (1.0 + other) * 0.5 * fills.y * 0.1 : max(0.0, other * fills.y);
    if (lighting.w > 0.5) {
        float turned = (1.0 + nv) * 0.5;
        float rim = wide ? saturate((1.0 - turned * turned) * fills.z * 0.1) : (1.0 - nv * nv) * fills.z;
        if (casting)
            rim = saturate(rim);
        d += Power(rim, fills.w);
    }

    // ---- 明るい所の色 lit と、影の色 dark ----
    float4 lit = color;
    float3 dark = color.rgb;
    if (base.x > 0.5) {
        float4 texel = baseTexture.Sample(baseSampler, uv);
        if (base.w > 0.5 && texel.a < 0.97) { // 半透明の所は、ぼかさずに読む
            uint w, h;
            baseTexture.GetDimensions(w, h);
            texel = baseTexture.Load(int3(int2(frac(uv) * float2(w, h)), 0));
        }
        dark *= images.x > 0.5 ? shadowColorTexture.Sample(shadowColorSampler, uv).rgb : texel.rgb;
        lit *= texel;
    }
    if (images.x < 0.5) { // シャドウテクスチャがあるときは、トゥーンの色も傾向色も使わない
        dark *= toonTexture.Sample(toonSampler, float2(0.5, 0.98)).rgb;
        if (selfMul.z < 0.5 || selfMul.x < 0.5)
            dark *= shadowTint.rgb;
    }
    if (aoInfo.x > 0.0)
        lit.rgb = lerp(lit.rgb, dark, saturate(Crevice(input.position.xy) * 0.4));
    if (selfMul.x > 0.5) {
        float3 own = Power3(saturate(lit.rgb - 0.01), selfMul.y);
        dark = selfMul.z > 0.5 ? own : dark * own;
    }
    if (reflection.x > 0.5) {
        float3 shine;
        if (reflection.y > 0.5) {
            float3 tint = casting ? specular.rgb : color.rgb;
            shine = MetalReflection(L, N, V, tint);
            if (fillOn.x > 0.5)
                shine += MetalReflection(V, N, V, tint * fills.x);
            if (fillOn.y > 0.5)
                shine += MetalReflection(normalize(L * float3(-1.0, -1.0, 1.0)), N, V, tint * fills.y);
            if (lighting.w > 0.5)
                shine += MetalReflection(1.0 - V, N, V, tint * fills.z);
            shine *= 0.1 * shadowTint.a;
        } else {
            shine = Power(dot(normalize(V + L), N), specular.a) * specular.rgb;
        }
        shine *= reflection.z;
        lit.rgb += shine;
        dark += shine;
        d += Largest(shine);
    }
    if (base.y > 0.5 && reflection.w > 0.0) {
        float2 at = float2(dot(N, cameraRight.xyz) * 0.5 + 0.5, 0.5 - 0.5 * dot(N, cameraUp.xyz));
        float3 sphere = sphereTexture.Sample(sphereSampler, at).rgb * reflection.w;
        if (base.y > 1.5) {
            lit.rgb += sphere;
            dark += sphere;
            d += Largest(sphere);
        } else {
            lit.rgb *= sphere;
            dark *= sphere;
            d *= Largest(sphere);
        }
    }
    if (images.y > 0.5)
        d += (biasTexture.Sample(biasSampler, uv).r * 2.0 - 1.0) * normalInfo.z;

    float4 hint = Hint(d);
    if (casting && shadowUse.z > 0.5)
        hint *= Hint(ds);

    // ---- ハイライト（ヒント画像のアルファが小さい所）----
    if (edge.x < 0.5) {
        float gone = 1.0 - hint.a;
        if (highlight.w > 0.5) {
            float3 drawn = highlightTexture.Sample(highlightSampler, uv).rgb;
            lit.rgb = lerp(drawn, lit.rgb, hint.a);
            if (highlight.x > 0.5)
                lit.rgb = lerp(drawn * max((1.2 - hint.a * 0.2) * highlight.z * 0.5, 1.1), lit.rgb, hint.a);
        } else if (highlight.x > 0.5) {
            if (highlight.y < 0.5) { // 派手
                float gain = gone > 0.0 ? 1.0 + Power(gone, 1.0 / max(highlight.z, 0.0001)) : 1.0;
                lit.rgb = lerp(lit.rgb * gain, lit.rgb, hint.a);
            } else { // 地味
                float3 bright = Power3(lit.rgb, 1.0 / (1.0 + gone)) * (1.0 + highlight.z * highlight.z * highlight.z * 0.01);
                lit.rgb = lerp(bright, lit.rgb, hint.a);
            }
        }
    }
    float4 result = float4(lerp(dark, lit.rgb, hint.rgb), lit.a);
    if (sdfC.z > 0.5) // 影の形を見る: 影になる所は赤、受けない材質は暗い灰色
        return float4(lerp(Largest(result.rgb).xxx * (base.z > 0.5 ? 0.7 : 0.35), float3(1.0, 0.25, 0.15), dropMask.Load(int3(int2(input.position.xy), 0)).r * 0.85), result.a);
    if (edge.x > 0.5)
        return saturate(float4(Power3(result.rgb, edge.y) * edge.z, result.a));
    return selfMul.w > 0.5 ? saturate(result) : result;
}

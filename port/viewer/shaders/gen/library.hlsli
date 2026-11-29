// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
// ---- 質感の部品（Blender アドオンの fx_surface.py と同じ式）----
// 整数の計算だけで作る（sin を使うと、D3D9 と D3D12 で精度が違って別の模様になる）。p は 0.1 きざみ。
float lookMod289(float x) {
    return x - floor((x + 0.5) / 289.0) * 289.0;
}
float lookMix289(float x) {
    return lookMod289((34.0 * x + 1.0) * x);
}
float lookHash(float2 p) {
    float x = lookMod289(floor(p.x * 10.0 + 0.5));
    float y = lookMod289(floor(p.y * 10.0 + 0.5));
    return lookMix289(lookMod289(lookMix289(lookMod289(lookMix289(x) + y)) + x)) / 289.0;
}
// 0〜1 のなめらかな雑音（1 方向）。
float lookNoise(float x) {
    float cell = floor(x);
    float f = x - cell;
    return lerp(lookHash(float2(cell, 7.3)), lookHash(float2(cell + 1.0, 7.3)), f * f * (3.0 - 2.0 * f));
}
// 0〜1 のなめらかな雑音（2 方向）。
float lookNoise2(float2 p) {
    float2 cell = floor(p);
    float2 f = p - cell;
    f = f * f * (float2(3.0, 3.0) - 2.0 * f);
    float low = lerp(lookHash(cell), lookHash(cell + float2(1.0, 0.0)), f.x);
    float high = lerp(lookHash(cell + float2(0.0, 1.0)), lookHash(cell + float2(1.0, 1.0)), f.x);
    return lerp(low, high, f.y);
}
// 色相（1 で 1 周）と彩度を変える。
float3 lookHue(float3 c, float hue, float sat) {
    float angle = hue * 6.2831853;
    float3 k = float3(0.57735, 0.57735, 0.57735);
    float3 turned = c * cos(angle) + cross(k, c) * sin(angle) + k * (dot(k, c) * (1.0 - cos(angle)));
    float gray = dot(turned, float3(0.299, 0.587, 0.114));
    return saturate(lerp(float3(gray, gray, gray), turned, sat));
}
// 画像の横（u の増える向き）と縦（v の増える向き）が、表面のどちらを向くか。
float3 lookTangent(float3 N, float3 P, float2 uv, float alongV) {
    float3 dp1 = ddx(P);
    float3 dp2 = ddy(P);
    float2 d1 = ddx(uv);
    float2 d2 = ddy(uv);
    float side = dot(N, cross(dp1, dp2)) < 0.0 ? -1.0 : 1.0;
    float3 a = cross(dp2, N);
    float3 b = cross(N, dp1);
    float3 t = alongV > 0.5 ? a * d1.y + b * d2.y : a * d1.x + b * d2.x;
    return t * (side / sqrt(dot(t, t) + 0.000000000001));
}
// 接線の向きの凹凸 m（x 右、y 上、z 手前）で、法線を曲げる。
float3 lookBend(float3 N, float3 P, float2 uv, float3 m) {
    float3 t = lookTangent(N, P, uv, 0.0);
    float3 b = lookTangent(N, P, uv, 1.0);
    return normalize(t * m.x - b * m.y + N * m.z);
}
// 丸いハイライト（GGX）。rough が小さいほど鋭い。
// 画像の、決めた色を読む（0 R、1 G、2 B、3 A）。
float lookPick(float4 image, float channel) {
    return channel > 2.5 ? image.a : (channel > 1.5 ? image.b : (channel > 0.5 ? image.g : image.r));
}
// 粗さのマップから、粗さを出す。invert: 滑らかさの画像なら 1。scale: 「粗さ」のつまみ（倍率）。
float lookRough(float4 image, float channel, float invert, float scale) {
    float v = lookPick(image, channel);
    if (invert > 0.5)
        v = 1.0 - v;
    return clamp(v * scale, 0.05, 1.0);
}
float lookGgx(float3 N, float3 L, float3 V, float rough) {
    float3 H = normalize(L + V);
    float nh = saturate(dot(N, H));
    float lh = saturate(dot(L, H));
    float a = rough * rough;
    float d = nh * nh * (a * a - 1.0) + 1.0001;
    return min(a * a / (d * d * max(0.1, lh * lh) * (a * 4.0 + 2.0)), 24.0);
}
// 帯のつや（異方性）。T は毛や糸の流れ。shift で帯の位置をずらす。
float lookBand(float3 N, float3 V, float3 T, float3 from, float shift, float width) {
    float3 t = normalize(T + N * shift);
    float d = dot(t, normalize(V + from));
    float s = sqrt(saturate(1.0 - d * d));
    return pow(s, 6.0 / (width * width * 0.9 + 0.004)) * smoothstep(-1.0, 0.0, d);
}
// まわりの映り込み（空と地面の 2 色と、地平の明るい帯）。
float3 lookEnv(float3 R, float rough, float3 sky, float3 ground) {
    float soft = 0.06 + rough * 0.6;
    float3 c = lerp(ground, sky, saturate(R.y / (soft * 2.0) + 0.5)); // smoothstep だと、クリアコートと一緒のとき MME のコンパイラが落ちる
    float band = (R.y - 0.12) / (0.1 + rough * 0.5);
    return c + sky * (exp(-band * band) * 0.6 * (1.0 - rough * 0.7));
}
// 重ね方: 0 加算、1 乗算、2 スクリーン、3 置き換え。
float3 lookBlend(float3 base, float3 top, float mode, float amount) {
    float3 result = base + top;
    if (mode > 2.5)
        result = top;
    else if (mode > 1.5)
        result = base + top - base * top;
    else if (mode > 0.5)
        result = base * top;
    return lerp(base, result, amount);
}
// 画像が無いときの MatCap（左上からの柔らかい照り）。
float3 lookBall(float2 n) {
    float2 d = n - float2(-0.35, 0.45);
    float core = saturate(1.0 - dot(d, d) * 2.6);
    float glow = core * core * 0.9 + saturate(n.y * 0.5 + 0.2) * 0.15;
    return float3(glow, glow, glow);
}
// 顔の SDF の値を「影に入る角度（0 正面の光でも影、1 真後ろの光でも影にならない）」に直す。
// kind: 0 角度に比例（黒がいつも影）、1 余弦（黒がいつも影）、2 余弦（白がいつも影）。
// 両端は、境目のぼかしの中に残らないように少し外へ出す。
float lookSdfValue(float v, float kind) {
    float s = v;
    if (kind > 1.5)
        s = acos(clamp(2.0 * v - 1.0, -1.0, 1.0)) / 3.14159265;
    else if (kind > 0.5)
        s = acos(clamp(1.0 - 2.0 * v, -1.0, 1.0)) / 3.14159265;
    return s + 0.5 * saturate(s * 40.0 - 39.0) - 0.5 * saturate(1.0 - s * 40.0);
}
// 画像のぼかしに使う、読む細かさ（1 辺 g の升目）。
#ifndef LOOK_GRAD
#define LOOK_GRAD(g) float2(g, 0.0), float2(0.0, g)
#endif
// 光の向き H が、正面 F から何度ずれているか（0 正面、1 真後ろ）。向きが決まらないほど 0 に寄せる。
float lookSdfAngle(float3 F, float3 H) {
    float size = length(H);
    return acos(clamp(dot(H, F) / max(size, 0.0001), -1.0, 1.0)) / 3.14159265 * saturate(size * 20.0);
}
// 影の板の「照明を受ける」: 板が、自分のグループの明暗で影になる所なら 1、光の当たる所なら 0。
// 明暗は法線と光の向き、SDF の画像があれば顔の SDF 影と同じ式（ならし・上下の光・平らな所のぼかしは使わない）。
// sdfH・sdfT は、その場所と左右を返した場所の SDF の画像の値。F・U・R・C は顔の前・上・キャラの右・頭の位置。
// a は (入れ方, 値の種類, 左右を入れ替える, 正面のなじませ)、b は (影の来る早さ, 強度, 真っ黒な所は普通の影, 影の範囲)。
// c は (決め方, 出し始める角度)。決め方 1 は「光の角度（左右）」: 顔の中心から見てキャラの右にある所は、光が左から
// 角度より大きく回り込んだときだけ影（左にある所は、その逆）。SDF の画像も法線も使わない。
float lookPlateDark(float3 N, float3 L, float3 P, float hasSdf, float4 sdfH, float4 sdfT, float3 F, float3 U, float3 R, float3 C,
                    float4 a, float4 b, float2 c) {
    // 横から回り込んだ量は、光の向きそのままで測る（真上・真下の光は横へ回っていないので、左右とも影にしない）。
    float3 flatLight = L - U * dot(L, U);
    if (c.x > 0.5) {
        float plateSide = dot(P - C, R) >= 0.0 ? 1.0 : -1.0;
        return plateSide * dot(flatLight, R) < -sin(radians(c.y)) ? 1.0 : 0.0;
    }
    // グループの明暗で決めるときも、真上・真下から 10 度までの光では影にしない（左右の判定が決まらず、両側に出る）。
    if (length(flatLight) < 0.17)
        return 0.0;
    float facing = dot(N, L) * 0.5 + 0.5;
    if (hasSdf > 0.5) {
        float k = saturate(dot(L, R) / a.w * 0.5 + 0.5);
        if (a.z > 0.5)
            k = 1.0 - k;
        float fromLeft = sdfH.r;
        float fromRight = sdfH.g;
        float seen = max(sdfH.r, sdfH.g);
        if (a.x > 4.5) {
            fromLeft = (sdfH.r + sdfH.g) * 0.5;
            fromRight = (sdfT.r + sdfT.g) * 0.5;
            seen = max(max(sdfH.r, sdfH.g), max(sdfT.r, sdfT.g));
        } else if (a.x > 3.5) {
            fromLeft = sdfH.a;
            fromRight = sdfT.a;
            seen = max(sdfH.a, sdfT.a);
        } else if (a.x > 2.5) {
            float across = saturate(dot(P - C, R) * 20.0 + 0.5);
            fromLeft = lerp(sdfH.r, sdfH.g, across);
            fromRight = lerp(sdfH.g, sdfH.r, across);
        } else if (a.x > 0.5 && a.x < 1.5) {
            fromRight = sdfT.r;
            seen = max(sdfH.r, sdfT.r);
        }
        float side = lerp(lookSdfValue(fromLeft, a.y), lookSdfValue(fromRight, a.y), k);
        float plateSign = side - lookSdfAngle(F, L - U * dot(L, U)) - b.x;
        float use = b.y;
        if (b.z > 0.5)
            use *= saturate(seen * 40.0);
        facing = lerp(facing, 0.5 + plateSign, use);
    }
    return facing < b.w ? 1.0 : 0.0;
}
// 瞳の中心から見た位置（半径 1）。瞳が 2 つあるときは、近いほうの中心を使う。
// mode: 0 1 つ、1 2 つ（u = 0.5 で左右対称）、2 2 つ（2 つ目の中心は u2, v2）。
float2 lookEye(float2 uv, float u, float v, float radius, float mode, float u2, float v2) {
    float2 a = uv - float2(u, v);
    float2 b = uv - (mode > 1.5 ? float2(u2, v2) : float2(1.0 - u, v));
    return (mode > 0.5 && dot(b, b) < dot(a, a) ? b : a) / radius;
}

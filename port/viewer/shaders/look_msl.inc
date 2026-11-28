// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。

inline const char kMslLookDefines[] =
    R"FX(#define lerp mix
#define frac fract
#define ddx dfdx
#define ddy dfdy
#define LOOK_GRAD(g) gradient2d(float2(g, 0.0), float2(0.0, g))
#define LOOK_DATA_VECTORS 70
#define look_shade_pos m.lookData[0].x
#define look_shade_soft m.lookData[0].y
#define look_shadow_strength m.lookData[0].z
#define look_shadow_color m.lookData[1].xyz
#define look_shadow_self m.lookData[2].x
#define look_toon_mix m.lookData[2].y
#define look_sss_strength m.lookData[2].z
#define look_sss_color m.lookData[3].xyz
#define look_sss_width m.lookData[4].x
#define look_sss_vivid m.lookData[4].y
#define look_sss_bleed m.lookData[4].z
#define look_selfshadow m.lookData[4].w
#define look_spec_scale m.lookData[5].x
#define look_spec_power m.lookData[5].y
#define look_spec_toon m.lookData[5].z
#define look_spec_own m.lookData[5].w
#define look_spec_color m.lookData[6].xyz
#define look_sphere_scale m.lookData[7].x
#define look_rim_color m.lookData[8].xyz
#define look_rim_strength m.lookData[9].x
#define look_rim_width m.lookData[9].y
#define look_fill_strength m.lookData[9].z
#define look_edge_own m.lookData[9].w
#define look_edge_width m.lookData[10].x
#define look_edge_color m.lookData[11].xyz
#define look_edge_trace m.lookData[12].x
#define look_normal_follow m.lookData[12].y
#define look_through_show m.lookData[12].z
#define look_through_hair m.lookData[12].w
#define look_fake_cast m.lookData[13].x
#define look_fake_strength m.lookData[13].y
#define look_fake_offset m.lookData[13].z
#define look_fake_x m.lookData[13].w
#define look_fake_soft m.lookData[14].x
#define look_fake_gap m.lookData[14].y
#define look_fake_hide m.lookData[14].z
#define look_fake_front m.lookData[14].w
#define look_plane_shadow m.lookData[15].x
#define look_shade2_strength m.lookData[15].y
#define look_shade2_pos m.lookData[15].z
#define look_shade2_soft m.lookData[15].w
#define look_shade2_color m.lookData[16].xyz
#define look_shadow_hue m.lookData[17].x
#define look_shadow_sat m.lookData[17].y
#define look_bounce_strength m.lookData[17].z
#define look_bounce_color m.lookData[18].xyz
#define look_ramp_strength m.lookData[19].x
#define look_soft_max m.lookData[19].y
#define look_soft_vary m.lookData[19].z
#define look_soft_vary_scale m.lookData[19].w
#define look_sss_break m.lookData[20].x
#define look_sss_break_scale m.lookData[20].y
#define look_soft_curve m.lookData[20].z
#define look_fade_strength m.lookData[20].w
#define look_fade_mode m.lookData[21].x
#define look_fade_width m.lookData[21].y
#define look_paint_strength m.lookData[21].z
#define look_cast_soft m.lookData[21].w
#define look_normal_strength m.lookData[22].x
#define look_normal_flip m.lookData[22].y
#define look_detail_strength m.lookData[22].z
#define look_detail_tile m.lookData[22].w
#define look_weave_strength m.lookData[23].x
#define look_weave_scale m.lookData[23].y
#define look_ao_strength m.lookData[23].z
#define look_ao_dark m.lookData[23].w
#define look_pbr_strength m.lookData[24].x
#define look_pbr_metal m.lookData[24].y
#define look_pbr_rough m.lookData[24].z
#define look_metal_channel m.lookData[24].w
#define look_rough_channel m.lookData[25].x
#define look_rough_invert m.lookData[25].y
#define look_pbr_toon m.lookData[25].z
#define look_env_strength m.lookData[25].w
#define look_env_sky m.lookData[26].xyz
#define look_env_ground m.lookData[27].xyz
#define look_coat_strength m.lookData[28].x
#define look_coat_rough m.lookData[28].y
#define look_matcap1_strength m.lookData[28].z
#define look_matcap1_mode m.lookData[28].w
#define look_matcap1_color m.lookData[29].xyz
#define look_matcap2_strength m.lookData[30].x
#define look_matcap2_mode m.lookData[30].y
#define look_matcap2_color m.lookData[31].xyz
#define look_ring_strength m.lookData[32].x
#define look_ring_color m.lookData[33].xyz
#define look_ring_pos m.lookData[34].x
#define look_ring_width m.lookData[34].y
#define look_ring_follow m.lookData[34].z
#define look_ring_jag m.lookData[34].w
#define look_ring_jag_scale m.lookData[35].x
)FX"
    R"FX(#define look_ring_uv m.lookData[35].y
#define look_ring2_strength m.lookData[35].z
#define look_ring2_color m.lookData[36].xyz
#define look_ring2_pos m.lookData[37].x
#define look_grad_strength m.lookData[37].y
#define look_grad_mode m.lookData[37].z
#define look_grad_from m.lookData[37].w
#define look_grad_to m.lookData[38].x
#define look_grad_start m.lookData[39].xyz
#define look_grad_end m.lookData[40].xyz
#define look_trans_strength m.lookData[41].x
#define look_trans_color m.lookData[42].xyz
#define look_trans_power m.lookData[43].x
#define look_thin_strength m.lookData[43].y
#define look_thin_color m.lookData[44].xyz
#define look_wet_strength m.lookData[45].x
#define look_wet_drops m.lookData[45].y
#define look_blush_strength m.lookData[45].z
#define look_blush_color m.lookData[46].xyz
#define look_sheen_strength m.lookData[47].x
#define look_sheen_color m.lookData[48].xyz
#define look_sheen_power m.lookData[49].x
#define look_satin_strength m.lookData[49].y
#define look_satin_width m.lookData[49].z
#define look_satin_turn m.lookData[49].w
#define look_stock_strength m.lookData[50].x
#define look_stock_color m.lookData[51].xyz
#define look_stock_power m.lookData[52].x
#define look_glitter_strength m.lookData[52].y
#define look_glitter_color m.lookData[53].xyz
#define look_glitter_scale m.lookData[54].x
#define look_glitter_amount m.lookData[54].y
#define look_film_strength m.lookData[54].z
#define look_film_scale m.lookData[54].w
#define look_gem_strength m.lookData[55].x
#define look_gem_color m.lookData[56].xyz
#define look_gem_facets m.lookData[57].x
#define look_eye_parallax m.lookData[57].y
#define look_eye_wobble m.lookData[57].z
#define look_eye_wobble_speed m.lookData[57].w
#define look_eye_caustic m.lookData[58].x
#define look_eye_caustic_color m.lookData[59].xyz
#define look_eye_lid m.lookData[60].x
#define look_eye_lid_color m.lookData[61].xyz
#define look_eye_u m.lookData[62].x
#define look_eye_v m.lookData[62].y
#define look_eye_radius m.lookData[62].z
#define look_eye_mirror m.lookData[62].w
#define look_eye2_u m.lookData[63].x
#define look_eye2_v m.lookData[63].y
#define look_sdf_strength m.lookData[63].z
#define look_sdf_mode m.lookData[63].w
#define look_sdf_value m.lookData[64].x
#define look_sdf_flip m.lookData[64].y
#define look_sdf_offset m.lookData[64].z
#define look_sdf_side m.lookData[64].w
#define look_sdf_vert m.lookData[65].x
#define look_sdf_blank m.lookData[65].y
#define look_has_hint_texture m.lookData[65].z
#define look_has_shadow_texture m.lookData[65].w
#define look_has_paint_texture m.lookData[66].x
#define look_has_soft_texture m.lookData[66].y
#define look_has_ramp_texture m.lookData[66].z
#define look_has_normal_texture m.lookData[66].w
#define look_has_detail_texture m.lookData[67].x
#define look_has_matcap1_texture m.lookData[67].y
#define look_has_matcap2_texture m.lookData[67].z
#define look_has_mask_texture m.lookData[67].w
#define look_has_mask2_texture m.lookData[68].x
#define look_has_rough_texture m.lookData[68].y
#define look_has_metal_texture m.lookData[68].z
#define look_has_blush_morph m.lookData[68].w
#define look_has_sdf_texture m.lookData[69].x
#define look_has_sdf_bone m.lookData[69].y
#define look_sdfFront m.headFront.xyz
#define look_sdfUp m.headUp.xyz
#define look_sdfRight m.headRight.xyz
#define look_sdfCenter m.headCenter.xyz
#define look_eyeFront m.headFront.xyz
)FX";

inline const char kMslLookLibrary[] =
    R"FX(// ---- 質感の部品（Blender アドオンの fx_surface.py と同じ式）----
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
)FX"
    R"FX(    float3 c = lerp(ground, sky, saturate(R.y / (soft * 2.0) + 0.5)); // smoothstep だと、クリアコートと一緒のとき MME のコンパイラが落ちる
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
// 瞳の中心から見た位置（半径 1）。瞳が 2 つあるときは、近いほうの中心を使う。
// mode: 0 1 つ、1 2 つ（u = 0.5 で左右対称）、2 2 つ（2 つ目の中心は u2, v2）。
float2 lookEye(float2 uv, float u, float v, float radius, float mode, float u2, float v2) {
    float2 a = uv - float2(u, v);
    float2 b = uv - (mode > 1.5 ? float2(u2, v2) : float2(1.0 - u, v));
    return (mode > 0.5 && dot(b, b) < dot(a, a) ? b : a) / radius;
}
)FX";

inline const char kMslLookArguments[] =
    R"FX(,
                      texture2d<float> lookImage_shadow_texture [[texture(3)]],
                      sampler lookSampler_shadow_texture [[sampler(3)]],
                      texture2d<float> lookImage_paint_texture [[texture(4)]],
                      sampler lookSampler_paint_texture [[sampler(4)]],
                      texture2d<float> lookImage_soft_texture [[texture(5)]],
                      sampler lookSampler_soft_texture [[sampler(5)]],
                      texture2d<float> lookImage_ramp_texture [[texture(6)]],
                      sampler lookSampler_ramp_texture [[sampler(6)]],
                      texture2d<float> lookImage_normal_texture [[texture(7)]],
                      sampler lookSampler_normal_texture [[sampler(7)]],
                      texture2d<float> lookImage_detail_texture [[texture(8)]],
                      sampler lookSampler_detail_texture [[sampler(8)]],
                      texture2d<float> lookImage_matcap1_texture [[texture(9)]],
                      sampler lookSampler_matcap1_texture [[sampler(9)]],
                      texture2d<float> lookImage_matcap2_texture [[texture(10)]],
                      sampler lookSampler_matcap2_texture [[sampler(10)]],
                      texture2d<float> lookImage_mask_texture [[texture(11)]],
                      sampler lookSampler_mask_texture [[sampler(11)]],
                      texture2d<float> lookImage_mask2_texture [[texture(12)]],
                      sampler lookSampler_mask2_texture [[sampler(12)]],
                      texture2d<float> lookImage_rough_texture [[texture(13)]],
                      sampler lookSampler_rough_texture [[sampler(13)]],
                      texture2d<float> lookImage_metal_texture [[texture(14)]],
                      sampler lookSampler_metal_texture [[sampler(14)]],
                      texture2d<float> lookImage_sdf_texture [[texture(15)]],
                      sampler lookSampler_sdf_texture [[sampler(15)]])FX";

inline const char kMslLookUv[] =
    R"FX(    if (look_eye_parallax > 0.0) { // 瞳の視差
    float2 eyeAt = lookEye(uv, look_eye_u, look_eye_v, look_eye_radius, look_eye_mirror, look_eye2_u, look_eye2_v);
    float eyeIn = saturate(1.0 - dot(eyeAt, eyeAt)); // 縁では動かさない
    // 顔の正面から見たときは絵を動かさない（瞳の面は外を向いているので、V をそのまま使うと寄り目になる）。
    float3 eyeGaze = V - look_eyeFront;
    float2 eyeSee = float2(dot(eyeGaze, lookTangent(N, P, uv, 0.0)), dot(eyeGaze, lookTangent(N, P, uv, 1.0)));
    // 動く量は半径の半分まで。縁で 0 になるので、瞳の絵の外は拾わない。
    float2 eyeMove = eyeSee * (look_eye_parallax * 4.0 / max(dot(N, V), 0.35));
    eyeMove *= min(1.0, 0.5 / max(length(eyeMove), 0.0001));
    uv -= eyeMove * (look_eye_radius * eyeIn);
    }
    if (look_eye_wobble > 0.0) { // ハイライトのゆれ
    float wobbleAt = lookTime * 6.2831853 * look_eye_wobble_speed;
    uv += float2(sin(wobbleAt + uv.y * 9.0), cos(wobbleAt * 1.37 + uv.x * 7.0)) * (0.02 * look_eye_wobble * look_eye_radius);
    }
)FX";

inline const char kMslLookNormal[] =
    R"FX(    if (look_has_normal_texture > 0.5 && look_normal_strength > 0.0) { // ノーマルマップ
    float3 bump = (lookImage_normal_texture.sample(lookSampler_normal_texture, uv).xyz * 2.0 - 1.0) * float3(look_normal_strength, look_normal_strength, 1.0);
    if (look_normal_flip > 0.5)
        bump.y = -bump.y;
    N = lookBend(N, P, uv, float3(bump.x, bump.y, max(bump.z, 0.05)));
    }
    if (look_has_detail_texture > 0.5 && look_detail_strength > 0.0) { // 細部ノーマル
    float3 fine = (lookImage_detail_texture.sample(lookSampler_detail_texture, uv * look_detail_tile).xyz * 2.0 - 1.0) * float3(look_detail_strength, look_detail_strength, 1.0);
    if (look_normal_flip > 0.5)
        fine.y = -fine.y;
    N = lookBend(N, P, uv, float3(fine.x, fine.y, max(fine.z, 0.05)));
    }
)FX";

inline const char kMslLookAlbedo[] =
    R"FX(    if (look_grad_strength > 0.0) { // 色のグラデーション
    float gradAt = look_grad_mode > 0.5 ? P.y : uv.y;
    float gradT = saturate((gradAt - look_grad_from) / (abs(look_grad_to - look_grad_from) < 0.001 ? 0.001 : look_grad_to - look_grad_from));
    albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), lerp(look_grad_start, look_grad_end, gradT * gradT * (3.0 - 2.0 * gradT)), look_grad_strength);
    }
    if (look_weave_strength > 0.0) { // 織り目
    float2 weave = uv * look_weave_scale;
    float weaveFade = saturate(1.6 - 2.0 * max(fwidth(weave.x), fwidth(weave.y)));
    float2 cross2 = frac(weave) - float2(0.5, 0.5);
    float over = frac((floor(weave.x) + floor(weave.y)) * 0.5) < 0.25 ? 1.0 : 0.0;
    float thread = lerp(cos(cross2.x * 3.14159) * (0.7 + 0.3 * cos(cross2.y * 3.14159)), cos(cross2.y * 3.14159) * (0.7 + 0.3 * cos(cross2.x * 3.14159)), over);
    float grain = lookHash(floor(weave)) * 0.25;
    albedo.rgb *= 1.0 - (0.55 - 0.45 * thread + grain * 0.4) * 0.5 * look_weave_strength * weaveFade;
    }
    if (look_blush_strength > 0.0 && look_has_blush_morph < 0.5) { // 赤み
    albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), look_blush_color, look_blush_strength * maskB.b);
    }
    if (look_blush_strength > 0.0 && look_has_blush_morph > 0.5) { // 赤み（モーフで動かす）
    albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), look_blush_color, look_blush_strength * maskB.b * 1.0);
    }
    if (look_stock_strength > 0.0) { // ストッキング
    float stockSheer = pow(toward + 0.0001, look_stock_power);
    albedo.rgb = lerp(albedo.rgb, lerp(look_stock_color, albedo.rgb * (look_stock_color * 0.45 + float3(0.55, 0.55, 0.55)), stockSheer * 0.8), look_stock_strength);
    }
    if (look_wet_strength > 0.0) { // 濡れ（色）
    albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), float3(0.86, 0.83, 0.82), look_wet_strength * maskA.r);
    }
)FX";

inline const char kMslLookFacing[] =
    R"FX(    if (look_has_sdf_texture > 0.5 && look_sdf_strength > 0.0) { // 顔の SDF 影
    float3 sdfF = look_sdfFront;
    float3 sdfU = look_sdfUp;
    float3 sdfR = look_sdfRight;
    float4 sdfHere = lookImage_sdf_texture.sample(lookSampler_sdf_texture, uv);
    float4 sdfThere = lookImage_sdf_texture.sample(lookSampler_sdf_texture, float2(1.0 - uv.x, uv.y));
    float sdfSeen = max(sdfHere.r, sdfHere.g);
    // 画像の値の段（1/255 刻み）が、ぼかした影では縞に見える。まわりの 40 か所の、値の近い所をならす。
    // 影の境目をぼかすほど、広く、値の離れた所までならすので、影の形（鼻・まぶた・顔の中央の線）も一緒にぼける。
    float sdfBlur = look_shade_soft * 0.5;
    float sdfReach = min(0.03 + 0.35 * sdfBlur, 0.1);
    float sdfRange = 1.0 / (0.012 + 0.3 * sdfBlur + 40.0 * sdfBlur * sdfBlur);
    float4 sdfSumH = sdfHere * 0.001, sdfSumT = sdfThere * 0.001;
    float4 sdfAllH = float4(0.001, 0.001, 0.001, 0.001), sdfAllT = sdfAllH;
    for (int sdfI = 0; sdfI < 40; sdfI++) {
        float sdfPart = (float(sdfI) + 0.5) / 40.0;
        float sdfTurn = float(sdfI) * 2.39996;
        float2 sdfOff = float2(cos(sdfTurn), sin(sdfTurn)) * (sqrt(sdfPart) * sdfReach);
        float4 sdfA = lookImage_sdf_texture.sample(lookSampler_sdf_texture, uv + sdfOff, LOOK_GRAD(sdfReach * 0.095));
        float4 sdfB = lookImage_sdf_texture.sample(lookSampler_sdf_texture, float2(1.0 - uv.x, uv.y) + sdfOff, LOOK_GRAD(sdfReach * 0.095));
        float4 sdfDa = (sdfA - sdfHere) * sdfRange, sdfDb = (sdfB - sdfThere) * sdfRange;
        float4 sdfWa = saturate(1.0 - sdfDa * sdfDa * 0.25), sdfWb = saturate(1.0 - sdfDb * sdfDb * 0.25);
        // 真っ黒な所（顔の外）は混ぜない。
        float sdfNear = exp(-2.0 * sdfPart);
        float sdfMa = saturate((look_sdf_mode > 3.5 && look_sdf_mode < 4.5 ? sdfA.a : max(max(sdfA.r, sdfA.g), sdfA.b)) * 40.0);
        float sdfMb = saturate((look_sdf_mode > 3.5 && look_sdf_mode < 4.5 ? sdfB.a : max(max(sdfB.r, sdfB.g), sdfB.b)) * 40.0);
        sdfWa *= sdfWa * (sdfNear * sdfMa);
        sdfWb *= sdfWb * (sdfNear * sdfMb);
        sdfSumH += sdfA * sdfWa;
        sdfAllH += sdfWa;
        sdfSumT += sdfB * sdfWb;
        sdfAllT += sdfWb;
    }
    float4 sdfRawH = sdfHere, sdfRawT = sdfThere;
    sdfHere = sdfSumH / sdfAllH;
    sdfThere = sdfSumT / sdfAllT;
    float lightUp = dot(L, sdfU);
    float lightRight = dot(L, sdfR);
    float sdfK = saturate(lightRight / look_sdf_side * 0.5 + 0.5);
    if (look_sdf_flip > 0.5)
        sdfK = 1.0 - sdfK;
    float sdfFromLeft = sdfHere.r;
    float sdfFromRight = sdfHere.g;
    if (look_sdf_mode > 4.5) {
        // 値を 2 つに分けて入れた 1 枚（R が明るい半分、G が暗い半分。細かい段が出にくい）。
        sdfFromLeft = (sdfHere.r + sdfHere.g) * 0.5;
        sdfFromRight = (sdfThere.r + sdfThere.g) * 0.5;
        sdfSeen = max(max(sdfRawH.r, sdfRawH.g), max(sdfRawT.r, sdfRawT.g));
    } else if (look_sdf_mode > 3.5) {
        sdfFromLeft = sdfHere.a;
        sdfFromRight = sdfThere.a;
        sdfSeen = max(sdfRawH.a, sdfRawT.a);
    } else if (look_sdf_mode > 2.5) {
        float sdfHalf = saturate(dot(P - look_sdfCenter, sdfR) * 20.0 + 0.5);
        sdfFromLeft = lerp(sdfHere.r, sdfHere.g, sdfHalf);
        sdfFromRight = lerp(sdfHere.g, sdfHere.r, sdfHalf);
    } else if (look_sdf_mode > 0.5 && look_sdf_mode < 1.5) {
        sdfFromRight = sdfThere.r;
        sdfSeen = max(sdfRawH.r, sdfRawT.r);
    }
    float sdfSide = lerp(lookSdfValue(sdfFromLeft, look_sdf_value), lookSdfValue(sdfFromRight, look_sdf_value), sdfK);
    float sdfSign = sdfSide - lookSdfAngle(sdfF, L - sdfU * lightUp) - look_sdf_offset;
    if (look_sdf_vert > 0.0) {
        float sdfFour = look_sdf_mode > 1.5 && look_sdf_mode < 2.5 ? 1.0 : 0.0;
        float sdfKv = lerp(1.0, saturate(lightUp / look_sdf_side * 0.5 + 0.5), sdfFour);
)FX"
    R"FX(        float sdfTall = lerp(lookSdfValue(sdfHere.a, look_sdf_value), lookSdfValue(sdfHere.b, look_sdf_value), sdfKv)
            - lookSdfAngle(sdfF, L - sdfR * lightRight) - look_sdf_offset;
        float sdfKeep = lerp(saturate(lightUp), 1.0, sdfFour) * saturate(1.0 - abs(lightRight));
        sdfSign = lerp(sdfSign, min(sdfSign, sdfTall), sdfKeep * look_sdf_vert);
    }
    float sdfUse = look_sdf_strength;
    if (look_sdf_blank > 0.5)
        sdfUse *= saturate(sdfSeen * 40.0);
    facing = lerp(facing, 0.5 + sdfSign, sdfUse);
    }
    if (look_has_mask_texture > 0.5 && look_ao_strength > 0.0) { // 凹みの影
    facing -= (1.0 - maskA.b) * 0.6 * look_ao_strength;
    albedo.rgb *= lerp(1.0, 0.5 + 0.5 * maskA.b, look_ao_strength * look_ao_dark);
    }
)FX";

inline const char kMslLookSoft[] =
    R"FX(    if (look_soft_curve > 0.0) { // 平らな所ほどぼかす
    float bend = length(fwidth(N)) / max(length(fwidth(P)), 0.00001);
    softAt = lerp(softAt, look_soft_max, saturate(1.1 - bend * 0.3) * look_soft_curve);
    }
    if (look_sss_break > 0.0) { // 縁の途切れ
    float cut1 = lookNoise2(uv * look_sss_break_scale + float2(3.1, 7.7)) * 0.65 + lookNoise2(uv * look_sss_break_scale * 2.7 + float2(5.3, 2.9)) * 0.35;
    edgeCut = lerp(1.0, smoothstep(0.0, 1.0, saturate((cut1 - look_sss_break * 0.58) * 4.0 + 0.5)), saturate(look_sss_break * 4.0));
    }
    if (look_soft_vary > 0.0) { // ぼかしのむら
    float patch1 = lookNoise2(uv * look_soft_vary_scale) * 0.7 + lookNoise2(uv * look_soft_vary_scale * 2.3 + float2(5.2, 1.3)) * 0.3;
    softAt = lerp(softAt, look_soft_max, saturate((patch1 - 0.36) * 3.6) * look_soft_vary);
    }
    if (look_has_soft_texture > 0.5) { // ぼかしの画像
    softAt = lerp(softAt, look_soft_max, (lookImage_soft_texture.sample(lookSampler_soft_texture, uv).r));
    }
)FX";

inline const char kMslLookLitmask[] =
    R"FX(    if (look_fade_strength > 0.0) { // 片ぼかし
    float fadeAt = look_fade_mode > 0.5 ? (facing - look_shade_pos) / look_fade_width : (look_shade_pos - facing) / look_fade_width;
    float fadeT = saturate(fadeAt);
    fadeT = fadeT * fadeT * (3.0 - 2.0 * fadeT);
    lit = look_fade_mode > 0.5 ? lit * lerp(1.0, fadeT, look_fade_strength) : max(lit, fadeT * look_fade_strength);
    }
    if (look_has_paint_texture > 0.5 && look_paint_strength > 0.0) { // 描いた影
    float painted = (lookImage_paint_texture.sample(lookSampler_paint_texture, uv).r) * look_paint_strength;
    lit = min(lit, 1.0 - painted);
    edgeAt = 1.6 * painted * (1.0 - painted);
    }
)FX";

inline const char kMslLookDark[] =
    R"FX(    if (look_shade2_strength > 0.0) { // 2 段目の影
    float lit2 = smoothstep(look_shade2_pos - look_shade2_soft * 0.5 - 0.0005, look_shade2_pos + look_shade2_soft * 0.5 + 0.0005, facing);
    dark *= lerp(float3(1.0, 1.0, 1.0), lerp(look_shade2_color, float3(1.0, 1.0, 1.0), lit2), look_shade2_strength);
    }
    if ((look_shadow_hue != 0.0 || look_shadow_sat != 1.0)) { // 影の色相と彩度
    dark = lookHue(dark, look_shadow_hue, look_shadow_sat);
    }
)FX";

inline const char kMslLookLit[] =
    R"FX(    if (look_has_ramp_texture > 0.5 && look_ramp_strength > 0.0) { // ランプ画像
    float rampAt = min(saturate(facing), 0.02 + 0.96 * max(open, saturate(facing) * 0.4));
    color = lerp(color, albedo.rgb * (lookImage_ramp_texture.sample(lookSampler_ramp_texture, float2(rampAt, 0.5)).rgb), look_ramp_strength);
    }
    if (look_bounce_strength > 0.0) { // 影の照り返し
    color += albedo.rgb * look_bounce_color * ((0.35 + 0.65 * saturate(0.5 - 0.5 * N.y)) * (1.0 - lit) * look_bounce_strength * 0.6);
    }
    if (look_thin_strength > 0.0) { // 薄い布の透け
    color = lerp(color, albedo.rgb * look_thin_color, saturate(-dot(N, L)) * look_thin_strength * maskA.a);
    }
)FX";

inline const char kMslLookGloss[] =
    R"FX(    if (look_trans_strength > 0.0) { // 厚みの透け
    float through = pow(saturate(dot(V, normalize(N * 0.35 - L))) + 0.0001, look_trans_power);
    color += (albedo.rgb * 0.6 + float3(0.4, 0.4, 0.4)) * look_trans_color * (through * look_trans_strength * maskA.a * (0.12 + 0.88 * (1.0 - toward)));
    }
    if (look_pbr_strength > 0.0 && look_has_metal_texture < 0.5 && look_has_rough_texture < 0.5) { // 金属とつや
    float metal = look_pbr_metal * maskA.g;
    float gloss = lookGgx(N, L, V, look_pbr_rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open);
    gloss = lerp(gloss, smoothstep(0.7, 0.95, gloss) * 1.6, look_pbr_toon);
    color = color * (1.0 - metal * 0.55 * saturate(look_pbr_strength)) + lerp(float3(0.22, 0.22, 0.22), albedo.rgb, metal) * (gloss * look_pbr_strength * maskA.r);
    }
    if (look_pbr_strength > 0.0 && look_has_metal_texture < 0.5 && look_has_rough_texture > 0.5) { // 金属とつや（粗さのマップ）
    float metal = look_pbr_metal * maskA.g;
    float rough = lookRough(lookImage_rough_texture.sample(lookSampler_rough_texture, uv), look_rough_channel, look_rough_invert, look_pbr_rough);
    float gloss = lookGgx(N, L, V, rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open);
    gloss = lerp(gloss, smoothstep(0.7, 0.95, gloss) * 1.6, look_pbr_toon);
    color = color * (1.0 - metal * 0.55 * saturate(look_pbr_strength)) + lerp(float3(0.22, 0.22, 0.22), albedo.rgb, metal) * (gloss * look_pbr_strength * maskA.r);
    }
    if (look_pbr_strength > 0.0 && look_has_metal_texture > 0.5 && look_has_rough_texture < 0.5) { // 金属とつや（金属度のマップ）
    float metal = look_pbr_metal * maskA.g * lookPick(lookImage_metal_texture.sample(lookSampler_metal_texture, uv), look_metal_channel);
    float gloss = lookGgx(N, L, V, look_pbr_rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open);
    gloss = lerp(gloss, smoothstep(0.7, 0.95, gloss) * 1.6, look_pbr_toon);
    color = color * (1.0 - metal * 0.55 * saturate(look_pbr_strength)) + lerp(float3(0.22, 0.22, 0.22), albedo.rgb, metal) * (gloss * look_pbr_strength * maskA.r);
    }
    if (look_pbr_strength > 0.0 && look_has_metal_texture > 0.5 && look_has_rough_texture > 0.5) { // 金属とつや（金属度・粗さのマップ）
    float metal = look_pbr_metal * maskA.g * lookPick(lookImage_metal_texture.sample(lookSampler_metal_texture, uv), look_metal_channel);
    float rough = lookRough(lookImage_rough_texture.sample(lookSampler_rough_texture, uv), look_rough_channel, look_rough_invert, look_pbr_rough);
    float gloss = lookGgx(N, L, V, rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open);
    gloss = lerp(gloss, smoothstep(0.7, 0.95, gloss) * 1.6, look_pbr_toon);
    color = color * (1.0 - metal * 0.55 * saturate(look_pbr_strength)) + lerp(float3(0.22, 0.22, 0.22), albedo.rgb, metal) * (gloss * look_pbr_strength * maskA.r);
    }
    if (look_env_strength > 0.0 && look_has_metal_texture < 0.5 && look_has_rough_texture < 0.5) { // 映り込み
    float metal = look_pbr_metal * maskA.g;
    float edge = pow(1.0 - toward + 0.0001, 5.0);
    float3 tone = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metal);
    color += lookEnv(reflect(-V, N), look_pbr_rough, look_env_sky, look_env_ground) * (tone + (float3(1.0, 1.0, 1.0) - tone) * (edge * (1.0 - look_pbr_rough))) * (look_env_strength * maskA.r);
    }
    if (look_env_strength > 0.0 && look_has_metal_texture < 0.5 && look_has_rough_texture > 0.5) { // 映り込み（粗さのマップ）
    float metal = look_pbr_metal * maskA.g;
    float rough = lookRough(lookImage_rough_texture.sample(lookSampler_rough_texture, uv), look_rough_channel, look_rough_invert, look_pbr_rough);
    float edge = pow(1.0 - toward + 0.0001, 5.0);
    float3 tone = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metal);
)FX"
    R"FX(    color += lookEnv(reflect(-V, N), rough, look_env_sky, look_env_ground) * (tone + (float3(1.0, 1.0, 1.0) - tone) * (edge * (1.0 - rough))) * (look_env_strength * maskA.r);
    }
    if (look_env_strength > 0.0 && look_has_metal_texture > 0.5 && look_has_rough_texture < 0.5) { // 映り込み（金属度のマップ）
    float metal = look_pbr_metal * maskA.g * lookPick(lookImage_metal_texture.sample(lookSampler_metal_texture, uv), look_metal_channel);
    float edge = pow(1.0 - toward + 0.0001, 5.0);
    float3 tone = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metal);
    color += lookEnv(reflect(-V, N), look_pbr_rough, look_env_sky, look_env_ground) * (tone + (float3(1.0, 1.0, 1.0) - tone) * (edge * (1.0 - look_pbr_rough))) * (look_env_strength * maskA.r);
    }
    if (look_env_strength > 0.0 && look_has_metal_texture > 0.5 && look_has_rough_texture > 0.5) { // 映り込み（金属度・粗さのマップ）
    float metal = look_pbr_metal * maskA.g * lookPick(lookImage_metal_texture.sample(lookSampler_metal_texture, uv), look_metal_channel);
    float rough = lookRough(lookImage_rough_texture.sample(lookSampler_rough_texture, uv), look_rough_channel, look_rough_invert, look_pbr_rough);
    float edge = pow(1.0 - toward + 0.0001, 5.0);
    float3 tone = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metal);
    color += lookEnv(reflect(-V, N), rough, look_env_sky, look_env_ground) * (tone + (float3(1.0, 1.0, 1.0) - tone) * (edge * (1.0 - rough))) * (look_env_strength * maskA.r);
    }
    if (look_ring_strength > 0.0) { // 帯のつや（天使の輪）
    float3 flow = float3(0.0, 1.0, 0.0) - N * N.y;
    flow = look_ring_uv > 0.5 ? lookTangent(N, P, uv, 1.0) : flow / sqrt(dot(flow, flow) + 0.0001);
    float jag = (lookNoise(uv.x * look_ring_jag_scale) - 0.5) * look_ring_jag * 0.5;
    float3 from = lerp(L, float3(0.0, 0.35, 0.0), look_ring_follow);
    color += look_ring_color * (lookBand(N, V, flow, from, jag - look_ring_pos, look_ring_width) * look_ring_strength * maskA.r * (0.35 + 0.65 * lit));
    }
    if (look_ring2_strength > 0.0) { // 帯のつや 2 本目
    float3 flow = float3(0.0, 1.0, 0.0) - N * N.y;
    flow = look_ring_uv > 0.5 ? lookTangent(N, P, uv, 1.0) : flow / sqrt(dot(flow, flow) + 0.0001);
    float jag = (lookNoise(uv.x * look_ring_jag_scale + 17.0) - 0.5) * look_ring_jag * 0.5;
    float3 from = lerp(L, float3(0.0, 0.35, 0.0), look_ring_follow);
    color += albedo.rgb * look_ring2_color * (lookBand(N, V, flow, from, jag - look_ring2_pos, saturate(look_ring_width * 1.6)) * look_ring2_strength * maskA.r * (0.35 + 0.65 * lit));
    }
    if (look_sheen_strength > 0.0) { // ベルベットのつや
    color += look_sheen_color * (pow(1.0 - toward + 0.0001, look_sheen_power) * look_sheen_strength * maskA.r * (0.35 + 0.65 * lit));
    }
    if (look_satin_strength > 0.0) { // サテンのつや
    float3 thread = lookTangent(N, P, uv, look_satin_turn > 0.5 ? 0.0 : 1.0);
    color += (albedo.rgb * 0.7 + float3(0.15, 0.15, 0.15)) * (lookBand(N, V, thread, L, 0.0, look_satin_width) * look_satin_strength * maskA.r * (0.25 + 0.75 * lit));
    }
    if (look_matcap1_strength > 0.0 && look_has_matcap1_texture > 0.5) { // MatCap 1（画像）
    float3 cap = (lookImage_matcap1_texture.sample(lookSampler_matcap1_texture, seenN * float2(0.49, -0.49) + float2(0.5, 0.5)).rgb) * look_matcap1_color;
    color = lookBlend(color, cap, look_matcap1_mode, look_matcap1_strength * maskB.r);
    }
    if (look_matcap1_strength > 0.0 && look_has_matcap1_texture < 0.5) { // MatCap 1（画像なし）
    color = lookBlend(color, lookBall(seenN) * look_matcap1_color, look_matcap1_mode, look_matcap1_strength * maskB.r);
    }
    if (look_matcap2_strength > 0.0 && look_has_matcap2_texture > 0.5) { // MatCap 2（画像）
    float3 cap = (lookImage_matcap2_texture.sample(lookSampler_matcap2_texture, seenN * float2(0.49, -0.49) + float2(0.5, 0.5)).rgb) * look_matcap2_color;
)FX"
    R"FX(    color = lookBlend(color, cap, look_matcap2_mode, look_matcap2_strength * maskB.g);
    }
    if (look_matcap2_strength > 0.0 && look_has_matcap2_texture < 0.5) { // MatCap 2（画像なし）
    color = lookBlend(color, lookBall(seenN) * look_matcap2_color, look_matcap2_mode, look_matcap2_strength * maskB.g);
    }
    if (look_film_strength > 0.0) { // 薄膜の虹色
    float filmAt = look_film_scale * (1.0 - toward) * 6.2831853;
    float3 film = float3(0.5, 0.5, 0.5) + 0.5 * cos(float3(filmAt, filmAt + 2.0944, filmAt + 4.18879));
    color += film * (look_film_strength * maskB.a * (0.15 + 0.85 * (1.0 - toward)) * (0.4 + 0.6 * lit));
    }
    if (look_coat_strength > 0.0) { // クリアコート
    float coatEdge = 0.04 + 0.96 * pow(1.0 - toward + 0.0001, 5.0);
    float coatSpot = lookGgx(N, L, V, look_coat_rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open) * 0.3;
    color = color * (1.0 - coatEdge * 0.5 * look_coat_strength) + (float3(coatSpot, coatSpot, coatSpot) + lookEnv(reflect(-V, N), look_coat_rough, look_env_sky, look_env_ground) * coatEdge) * (look_coat_strength * maskA.r);
    }
    if (look_wet_strength > 0.0) { // 濡れ（つや）
    float wetSpot = lookGgx(N, L, V, 0.28) * saturate(dot(N, L) * 2.0) * 0.25 + pow(1.0 - toward + 0.0001, 4.0) * 0.35;
    float2 dropGrid = float2(uv.x * 34.0 + uv.y * 11.0, uv.y * 34.0 - uv.x * 11.0);
    float2 dropCell = floor(dropGrid);
    float dropSize = 0.06 + 0.16 * lookHash(dropCell + float2(8.8, 3.4));
    float2 dropAt = frac(dropGrid) - float2(0.25 + 0.5 * lookHash(dropCell), 0.25 + 0.5 * lookHash(dropCell + float2(5.1, 9.2)));
    float drop = lookHash(dropCell + float2(2.7, 1.3)) < look_wet_drops * 0.45 ? saturate(1.0 - length(dropAt) / dropSize) : 0.0;
    drop = drop * 0.35 + smoothstep(0.35, 0.6, drop) * saturate(1.0 - length(dropAt - float2(-0.03, -0.04)) / (dropSize * 0.5));
    color += float3(1.0, 1.0, 1.0) * ((wetSpot + drop * (0.35 + 0.65 * lit)) * look_wet_strength * maskA.r);
    }
    if (look_glitter_strength > 0.0) { // ラメ
    float2 gridAt = uv * look_glitter_scale;
    float2 grid = floor(gridAt);
    float3 tilt = float3(lookHash(grid), lookHash(grid + float2(3.1, 8.7)), lookHash(grid + float2(7.7, 1.9))) * 2.0 - float3(1.0, 1.0, 1.0);
    float2 spot = frac(gridAt) - float2(0.35 + 0.3 * lookHash(grid + float2(1.7, 6.1)), 0.35 + 0.3 * lookHash(grid + float2(9.2, 2.3)));
    float seed = lookHash(grid + float2(11.3, 4.2)) < look_glitter_amount ? 1.0 : 0.0;
    float flash = pow(saturate(dot(normalize(N + tilt * 0.45), normalize(L + V))) + 0.0001, 60.0) + 0.08 * pow(saturate(dot(normalize(tilt + V * 0.4), V)) + 0.0001, 24.0);
    float fade = saturate(1.5 - max(fwidth(gridAt.x), fwidth(gridAt.y)));
    color += look_glitter_color * (flash * seed * saturate(1.0 - dot(spot, spot) * 9.0) * fade * look_glitter_strength * maskB.a);
    }
    if (look_gem_strength > 0.0) { // 宝石・爪
    float3 ray = reflect(-V, N) * look_gem_facets;
    float3 facet = floor(ray + float3(0.5, 0.5, 0.5));
    float bright = lookHash(facet.xy + float2(facet.z * 3.7, facet.z * 1.9));
    float inner = pow(bright, 5.0) * 1.4 + pow(1.0 - toward + 0.0001, 3.0) * 0.6;
    float gemSpot = lookGgx(N, L, V, 0.12) * saturate(dot(N, L) * 2.0) * 0.12;
    color += (look_gem_color * (albedo.rgb * 0.7 + float3(0.3, 0.3, 0.3)) * inner + float3(gemSpot, gemSpot, gemSpot)) * (look_gem_strength * maskB.a * (0.45 + 0.55 * lit));
    }
    if (look_eye_caustic > 0.0) { // 虹彩の集光
    float2 eyeAt = lookEye(uv, look_eye_u, look_eye_v, look_eye_radius, look_eye_mirror, look_eye2_u, look_eye2_v);
    float2 glance = float2(dot(L, lookTangent(N, P, uv, 0.0)), dot(L, lookTangent(N, P, uv, 1.0)));
    float away = length(eyeAt);
    float against = saturate(-dot(eyeAt, glance) / (away * length(glance) + 0.001));
)FX"
    R"FX(    color += albedo.rgb * look_eye_caustic_color * (against * against * smoothstep(0.15, 0.6, away) * (1.0 - smoothstep(0.8, 1.05, away)) * look_eye_caustic * 1.5);
    }
    if (look_eye_lid > 0.0) { // まぶたの影
    float2 eyeAt = lookEye(uv, look_eye_u, look_eye_v, look_eye_radius, look_eye_mirror, look_eye2_u, look_eye2_v);
    color *= lerp(float3(1.0, 1.0, 1.0), look_eye_lid_color, smoothstep(0.05, 0.75, -eyeAt.y + 0.1 * eyeAt.x * eyeAt.x) * look_eye_lid);
    }
)FX";

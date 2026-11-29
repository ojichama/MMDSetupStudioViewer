// 落とす影の形を描くピクセルシェーダー（.fx の FakePS・Gn_FakeLightPS と同じ）。
// 材質のアルファ × 画像のアルファが limit より薄い所は描かない（アルファで形を抜いた板は、その形だけが影になる）。
// 照明を受ける影の板は、自分のグループの明暗（影の範囲と SDF）で光の当たる所も描かない。
#include "gen/library.hlsli"

Texture2D<float4> baseTexture : register(t0, space2);
SamplerState baseSampler : register(s0, space2);
Texture2D<float4> sdfTexture : register(t1, space2); // 照明を受ける影の板の、グループの SDF の画像
SamplerState sdfSampler : register(s1, space2);

cbuffer Material : register(b0, space3) {
    float4 cut;   // x: 材質のアルファ、y: 画像があれば 1、z: これより薄い所は描かない（limit）、w: 画像のアルファがこれより薄い所は描かない（shape）
    float4 light; // xyz: 光の来る向き、w: 照明を受けるなら 1
    float4 sdfA;  // 入れ方, 値の種類, 左右を入れ替える, 正面のなじませ
    float4 sdfB;  // 影の来る早さ, 強度, 真っ黒な所は普通の影, 影の範囲
    float4 front; // xyz: 顔の前、w: SDF の画像があれば 1
    float4 up;
    float4 right;
    float4 center;
    float4 plate; // x: 照明の決め方（1 で光の角度）、y: 出し始める角度（度）
};

float main(float4 position : SV_Position, float2 depth : TEXCOORD0, float2 uv : TEXCOORD1, float3 normal : TEXCOORD2,
           float3 at : TEXCOORD3) : SV_Target0 {
    float alpha = cut.x;
    if (cut.y > 0.5) {
        float image = baseTexture.Sample(baseSampler, uv).a;
        alpha *= image;
        if (image < cut.w)
            discard;
    }
    if (alpha < cut.z)
        discard;
    if (light.w > 0.5) {
        float4 sdfH = front.w > 0.5 ? sdfTexture.SampleLevel(sdfSampler, uv, 0.0) : float4(0.0, 0.0, 0.0, 0.0);
        float4 sdfT = front.w > 0.5 ? sdfTexture.SampleLevel(sdfSampler, float2(1.0 - uv.x, uv.y), 0.0) : float4(0.0, 0.0, 0.0, 0.0);
        if (lookPlateDark(normalize(normal), normalize(light.xyz), at, front.w, sdfH, sdfT, front.xyz, up.xyz, right.xyz, center.xyz,
                          sdfA, sdfB, plate.xy) < 0.5)
            discard;
    }
    return depth.x / depth.y;
}

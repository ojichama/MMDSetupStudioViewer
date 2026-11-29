// 落とす影の形を描くピクセルシェーダー（.fx の FakePS と同じ）。
// 材質のアルファ × 画像のアルファが limit より薄い所は描かない（アルファで形を抜いた板は、その形だけが影になる）。
Texture2D<float4> baseTexture : register(t0, space2);
SamplerState baseSampler : register(s0, space2);

cbuffer Material : register(b0, space3) {
    float4 cut; // x: 材質のアルファ、y: 画像があれば 1、z: これより薄い所は描かない（limit）、w: 画像のアルファがこれより薄い所は描かない（shape）
};

float main(float4 position : SV_Position, float2 depth : TEXCOORD0, float2 uv : TEXCOORD1) : SV_Target0 {
    float alpha = cut.x;
    if (cut.y > 0.5) {
        float image = baseTexture.Sample(baseSampler, uv).a;
        alpha *= image;
        if (image < cut.w)
            discard;
    }
    if (alpha < cut.z)
        discard;
    return depth.x / depth.y;
}

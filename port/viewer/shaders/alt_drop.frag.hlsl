// AlternativeFull モードの 2D ドロップシャドウのマスクを描くピクセルシェーダー。
// 影の元（髪など）は白で、ほかの物は黒で描く。黒は、手前の物が影の元を隠すときに要る。
Texture2D<float4> baseTexture : register(t0, space2);
SamplerState baseSampler : register(s0, space2);

cbuffer Material : register(b0, space3) {
    float4 info; // x: 1 なら影の元、y: テクスチャあり、z: 材質のアルファ
};

float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target0 {
    if (info.x < 0.5)
        return float4(0.0, 0.0, 0.0, 1.0);
    float alpha = info.z;
    if (info.y > 0.5)
        alpha *= baseTexture.Sample(baseSampler, uv).a;
    return float4(1.0, 1.0, 1.0, alpha);
}

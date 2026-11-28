// AlternativeFull モードの、すき間の影（ExShadowSSAO）用に、面の向きとカメラからの奥行きを描くピクセルシェーダー。
Texture2D<float4> baseTexture : register(t0, space2);
SamplerState baseSampler : register(s0, space2);

cbuffer Material : register(b0, space3) {
    float4 info;    // x: テクスチャあり、y: 材質のアルファ
    float4 forward; // カメラの向き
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

float4 main(Input input) : SV_Target0 {
    float alpha = info.y;
    if (info.x > 0.5)
        alpha *= baseTexture.Sample(baseSampler, input.uv).a;
    if (alpha < 0.5)
        discard;
    return float4(normalize(input.normal), -dot(input.toEye, forward.xyz));
}

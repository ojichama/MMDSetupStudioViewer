// セルフシャドウ用の奥行き。テクスチャが透明な所は描かない（AlternativeFull の USE_TEXTURE_ALPHA_CLIP_SHADOW と同じ）。
Texture2D<float4> baseTexture : register(t0, space2);
SamplerState baseSampler : register(s0, space2);

float main(float4 position : SV_Position, float2 depth : TEXCOORD0, float2 uv : TEXCOORD1) : SV_Target0 {
    if (baseTexture.Sample(baseSampler, uv).a < 0.01)
        discard;
    return depth.x / depth.y;
}

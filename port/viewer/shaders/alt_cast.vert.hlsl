// セルフシャドウ用の奥行きを、テクスチャの透明な所を切り抜いて描く頂点シェーダー（cast.vert.hlsl に UV を足したもの）。
cbuffer Frame : register(b0, space1) {
    float4x4 lightMatrix;
};

struct Output {
    float4 position : SV_Position;
    float2 depth : TEXCOORD0;
    float2 uv : TEXCOORD1;
};

Output main(float3 position : TEXCOORD0, float3 normal : TEXCOORD1, float2 uv : TEXCOORD2, float4 uv1 : TEXCOORD3) {
    Output output;
    output.position = mul(lightMatrix, float4(position, 1.0));
    output.depth = output.position.zw;
    output.uv = uv;
    output.position.xy += float2(1.0, -1.0) / 2048.0 * output.position.w;
    return output;
}

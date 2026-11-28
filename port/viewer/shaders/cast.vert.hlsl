// セルフシャドウ用の奥行きを描く頂点シェーダー（.fx の ZplotVS と同じ）。
cbuffer Frame : register(b0, space1) {
    float4x4 lightMatrix; // 世界から影の画像へ
};

struct Output {
    float4 position : SV_Position;
    float2 depth : TEXCOORD0;
};

Output main(float3 position : TEXCOORD0) {
    Output output;
    output.position = mul(lightMatrix, float4(position, 1.0));
    output.depth = output.position.zw;
    // 本家（D3D9）は、描く位置が半画素ずれる。影の縁の刻みまで同じになるように、その分をずらす。
    output.position.xy += float2(1.0, -1.0) / 2048.0 * output.position.w;
    return output;
}

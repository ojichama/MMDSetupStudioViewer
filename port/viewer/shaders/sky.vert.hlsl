// ray モードの空（背景）を描く頂点シェーダー。頂点バッファは使わず、画面を覆う三角形 1 枚を番号から作る。
struct Output {
    float4 position : SV_Position;
    float2 screen : TEXCOORD0; // 画面の中の場所（-1〜1。上が +1）
};

Output main(uint id : SV_VertexID) {
    Output output;
    float2 at = float2((id << 1) & 2, id & 2);
    output.screen = at * 2.0 - 1.0;
    output.position = float4(output.screen, 1.0, 1.0); // いちばん奥
    return output;
}

// ワイヤーフレームのピクセルシェーダー。線の色をそのまま出す（頂点側はモデルと同じ model.vert）。
cbuffer Wire : register(b0, space3) {
    float4 wireColor;
};

float4 main(float4 position : SV_Position) : SV_Target0 {
    return wireColor;
}

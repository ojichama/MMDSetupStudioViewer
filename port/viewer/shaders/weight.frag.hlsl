// ウェイト表示のピクセルシェーダー。頂点の色をそのまま出す。
float4 main(float4 position : SV_Position, float4 color : TEXCOORD0) : SV_Target0 {
    return color;
}

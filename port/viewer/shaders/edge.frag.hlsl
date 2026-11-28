// 輪郭線のピクセルシェーダー。頂点の色をそのまま出す（本家と同じくアルファ 1/255 未満は捨てる）。
float4 main(float4 position : SV_Position, float4 color : TEXCOORD0) : SV_Target0 {
    if (color.a < 1.0 / 255.0)
        discard;
    return color;
}

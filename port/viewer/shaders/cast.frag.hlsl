// セルフシャドウ用の奥行きを描くピクセルシェーダー（.fx の ZplotPS と同じ）。
float main(float4 position : SV_Position, float2 depth : TEXCOORD0) : SV_Target0 {
    return depth.x / depth.y;
}

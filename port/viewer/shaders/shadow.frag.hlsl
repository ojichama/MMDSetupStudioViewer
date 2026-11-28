// 地面の影のピクセルシェーダー。頂点は edge.vert.hlsl を使う。
// 本家は影を「拡散色 0・環境色 1 の材質」で描くので、色は照明の色そのもの（154/255 の灰色）。
// 濃さは頂点のアルファ（材質の輪郭色のアルファ）。
float4 main(float4 position : SV_Position, float4 color : TEXCOORD0) : SV_Target0 {
    if (color.a < 1.0 / 255.0)
        discard;
    float light = 154.0 / 255.0;
    return float4(light, light, light, color.a);
}

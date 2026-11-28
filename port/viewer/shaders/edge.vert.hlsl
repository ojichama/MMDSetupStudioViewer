// 輪郭線の頂点シェーダー。位置は、コアが法線の向きに少し膨らませたもの（頂点ごとの色つき）。
cbuffer Frame : register(b0, space1) {
    float4x4 viewProjection;
};

struct Input {
    float3 position : TEXCOORD0;
    float4 color : TEXCOORD1; // D3DCOLOR の並び（青・緑・赤・アルファ）
};

struct Output {
    float4 position : SV_Position;
    float4 color : TEXCOORD0;
};

Output main(Input input) {
    Output output;
    output.position = mul(viewProjection, float4(input.position, 1.0));
    output.color = input.color.bgra;
    return output;
}

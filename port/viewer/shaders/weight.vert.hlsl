// ウェイト表示の頂点シェーダー。位置と法線はモデルの頂点、色は重みから作った頂点ごとの色（別のバッファ）。
// 形が分かるように、カメラの向きから見た明るさを少し付ける（裏側も同じ明るさ）。
cbuffer Frame : register(b0, space1) {
    float4x4 viewProjection;
    float4 eyePosition; // xyz: カメラの場所
};

struct Input {
    float3 position : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float4 color : TEXCOORD2;
};

struct Output {
    float4 position : SV_Position;
    float4 color : TEXCOORD0;
};

Output main(Input input) {
    Output output;
    output.position = mul(viewProjection, float4(input.position, 1.0));
    const float3 toEye = normalize(eyePosition.xyz - input.position);
    const float facing = abs(dot(normalize(input.normal), toEye));
    output.color = float4(input.color.rgb * (0.55 + 0.45 * facing), 1.0);
    return output;
}

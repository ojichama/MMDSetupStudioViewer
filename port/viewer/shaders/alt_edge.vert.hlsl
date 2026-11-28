// AlternativeFull モードの「エッジを独自描画する」の頂点シェーダー。
// セルフシャドウありでは画面の中で、なしでは空間の中で、法線の向きに膨らませる（AlternativeFull と同じ）。
Texture2D<float4> scaleTexture : register(t0, space0);
SamplerState scaleSampler : register(s0, space0);

cbuffer Frame : register(b0, space1) {
    float4x4 viewProjection;
    float4 cameraRight;
    float4 cameraUp;
    float4 eyePosition;
    float4 toLight;
    float4 toonHorizontal;
    float4 specular;
    float4 ownEdge; // x: 1 画面の中で、2 空間の中で、y: 太さ、z: 太さの画像の効き（0 なら画像なし）、w: 法線を光へ寄せる量
};

struct Input {
    float3 position : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float2 uv : TEXCOORD2;
    float4 uv1 : TEXCOORD3;
};

struct Output {
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
    float2 subUv : TEXCOORD1;
    float2 toonUv : TEXCOORD2;
    float2 sphereUv : TEXCOORD3;
    float3 specular : TEXCOORD4;
    float3 normal : TEXCOORD5;
    float3 toEye : TEXCOORD6;
};

Output main(Input input) {
    Output output;
    float thick = ownEdge.y;
    if (ownEdge.z > 0.0)
        thick *= 1.0 + scaleTexture.SampleLevel(scaleSampler, input.uv, 0.0).r * ownEdge.z;
    float3 n = lerp(normalize(input.normal), toLight.xyz, ownEdge.w);
    output.position = mul(viewProjection, float4(input.position, 1.0));
    if (ownEdge.x > 1.5) {
        output.position = mul(viewProjection, float4(input.position + normalize(input.normal) * (thick * output.position.w), 1.0));
    } else {
        float2 way = mul(viewProjection, float4(n, 0.0)).xy;
        float size = length(way);
        if (size > 1e-6)
            output.position.xy += way / size * (thick * output.position.w);
    }
    output.uv = input.uv;
    output.subUv = input.uv1.xy;
    output.toonUv = float2(0.0, 0.0);
    output.sphereUv = float2(0.0, 0.0);
    output.specular = float3(0.0, 0.0, 0.0);
    output.normal = normalize(input.normal);
    output.toEye = eyePosition.xyz - input.position;
    return output;
}

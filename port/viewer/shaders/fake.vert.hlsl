// 落とす影の形を描く頂点シェーダー（.fx の FakeVS と同じ）。
// 影を落とす物を、画面の中でずらして描く。奥行き（カメラからの距離）は、ずらす前のもの。
// part が負のときは「引き伸ばす」: ずらす向きを向いた頂点だけを動かす。もとの形と、ずらした先の間が埋まるので、
// 生え際のように、もとの形のすぐ隣にも影がつながる。
cbuffer Frame : register(b0, space1) {
    float4x4 toScreen; // 世界から画面へ（z の列は、1 - 0.25 / 距離 が出る形にしてある）
    float4 shiftClip;  // 画面の中でのずれ（xy）
    float4 shiftWorld; // xyz: ずらす向き（世界）、w: 負なら引き伸ばす、0〜1 ならその割合だけ全体をずらす
};

struct Output {
    float4 position : SV_Position;
    float2 depth : TEXCOORD0;
    float2 uv : TEXCOORD1;
    float3 normal : TEXCOORD2; // 照明を受ける影の板だけが使う（世界の向き・位置）
    float3 at : TEXCOORD3;
};

Output main(float3 position : TEXCOORD0, float3 normal : TEXCOORD1, float2 uv : TEXCOORD2, float4 uv1 : TEXCOORD3) {
    Output output;
    output.position = mul(toScreen, float4(position, 1.0));
    output.depth = output.position.zw;
    output.uv = uv;
    output.normal = normal;
    output.at = position;
    float part = shiftWorld.w < 0.0 ? (dot(normal, shiftWorld.xyz) > 0.0 ? 1.0 : 0.0) : shiftWorld.w;
    output.position.xy += shiftClip.xy * part;
    return output;
}

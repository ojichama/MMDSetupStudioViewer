// モデルの頂点シェーダー（SDL_GPU の決まり: 頂点側のユニフォームは space1）。
// 本家（D3D9 の固定機能）と同じく、トゥーンとスフィアの座標、スペキュラを頂点ごとに作る。
// 行列は D3D 式（行ベクトル用）をそのままメモリで渡すので、mul(行列, 列ベクトル) の順で掛ける。
// 「シェーダー」カードの見た目（調整した見た目）用に、法線とカメラへの向きもピクセル側へ渡す。
cbuffer Frame : register(b0, space1) {
    float4x4 viewProjection;
    float4 cameraRight; // カメラの右向き（スフィアの横）
    float4 cameraUp;    // カメラの上向き（スフィアの縦）
    float4 eyePosition;
    float4 toLight;        // 光源へ向かう向き
    float4 toonHorizontal; // トゥーンの横軸（本家の BuildToonTransform と同じ作り）
    float4 specular;       // rgb = 材質のスペキュラ × 照明、a = 鋭さ
    float4 ownEdge;        // x: 自前の輪郭線を描く回なら 1、y: 太さ
};

struct Input {
    float3 position : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float2 uv : TEXCOORD2;
    float4 uv1 : TEXCOORD3; // 追加 UV 1（サブテクスチャ用。無いモデルでは uv の写し）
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
    float3 n = normalize(input.normal);
    float3 position = input.position;
    // 自前の輪郭線: 法線の向きに膨らませる。太さはカメラからの距離に比例（.fx の OwnEdgeVS と同じ）。
    if (ownEdge.x > 0.5)
        position += n * (ownEdge.y * 0.0004 * distance(position, eyePosition.xyz));
    output.position = mul(viewProjection, float4(position, 1.0));
    output.uv = input.uv;
    output.subUv = input.uv1.xy;

    // 光の当たる側ほど v が 0（トゥーン画像の上）、陰ほど 1（下）。
    output.toonUv = float2(dot(n, toonHorizontal.xyz) * 0.5 + 0.5, 0.5 - 0.5 * dot(n, toLight.xyz));
    // カメラから見た法線の向きで球の絵を引く。
    output.sphereUv = float2(dot(n, cameraRight.xyz) * 0.5 + 0.5, 0.5 - 0.5 * dot(n, cameraUp.xyz));

    float3 toEye = normalize(eyePosition.xyz - input.position);
    float3 halfway = normalize(toLight.xyz + toEye);
    float shine = max(dot(n, halfway), 0.0);
    output.specular = shine > 0.0 ? specular.rgb * pow(shine, specular.a) : float3(0.0, 0.0, 0.0);
    output.normal = n;
    output.toEye = eyePosition.xyz - input.position;
    return output;
}

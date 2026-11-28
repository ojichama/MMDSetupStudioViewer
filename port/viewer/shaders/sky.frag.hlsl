// ray モードの空（背景）。ray-mmd の Sky with box と同じ画像を、同じ決まりで読む。
// 式は ray-mmd 1.5.2（MIT License、Copyright (C) 2016-2018 Rui）の shader/skybox.fxsub・math.fxsub・
// ColorGrading.fxsub から移した。ライセンスの全文は licenses/ray-mmd.txt。
Texture2D<float4> skybox : register(t0, space2); // 空の画像（RGBT で入っている）
SamplerState skySampler : register(s0, space2);

cbuffer Sky : register(b0, space3) {
    float4 forward; // カメラの前。w: 露出
    float4 right;   // カメラの右 × tan(横の画角の半分)。w: 画像が RGBT なら 1（skybox.dds）、そのままの色なら 0（skybox.hdr）
    float4 up;      // カメラの上 × tan(縦の画角の半分)
};

static const float InvPIE = 0.31830988618379067153;

float3 DecodeRGBT(float4 rgbt) {
    const float range = 1024.0;
    rgbt.a = rgbt.a / (1.0 + 1.0 / range - rgbt.a);
    return rgbt.rgb * rgbt.a;
}

float2 ComputeSphereCoord(float3 normal) {
    normal = clamp(normal, -1.0, 1.0);
    return float2(1.0 - (atan2(normal.x, normal.z) * InvPIE * 0.5 + 0.5), acos(normal.y) * InvPIE);
}

float3 linear2srgb(float3 srgb) {
    srgb = max(6.10352e-5, srgb);
    return min(srgb * 12.92, pow(max(srgb, 0.00313067), 1.0 / 2.4) * 1.055 - 0.055);
}

float3 TonemapHejl2015(float3 hdr, float whitePt) {
    float4 vh = float4(hdr, whitePt);
    float4 va = 1.425 * vh + 0.05;
    float4 vf = (vh * va + 0.004) / (vh * (va + 0.55) + 0.0491) - 0.0821;
    return vf.rgb / vf.www;
}

float4 main(float4 position : SV_Position, float2 screen : TEXCOORD0) : SV_Target0 {
    float3 N = normalize(forward.xyz + right.xyz * screen.x + up.xyz * screen.y);
    float4 texel = skybox.SampleLevel(skySampler, ComputeSphereCoord(N), 0.0);
    float3 color = right.w > 0.5 ? DecodeRGBT(texel) : texel.rgb;
    // ray-mmd は、空をいったん画面に描いてから、後の処理で露出とトーンを掛ける。結果は同じ。
    color = saturate(TonemapHejl2015(color * forward.w, 4.0));
    return float4(linear2srgb(color), 1.0);
}

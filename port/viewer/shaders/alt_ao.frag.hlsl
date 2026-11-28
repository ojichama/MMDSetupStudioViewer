// AlternativeFull モードの、すき間の影（ExShadowSSAO と同じ考え方: まわりの物が手前にあり、面の向きが違うほど暗い）。
Texture2D<float4> depthMap : register(t0, space2); // 面の向きと、カメラからの奥行き（0 は背景）

cbuffer View : register(b0, space3) {
    float4 aoInfo; // x: 濃さ、y: 判定強度、z: 判定減衰度
    float4 pane;   // このビューの、絵の中の場所（左・上・幅・高さ）
};

float main(float4 position : SV_Position) : SV_Target0 {
    float2 pixel = position.xy;
    float4 here = depthMap.Load(int3(int2(pixel), 0));
    if (here.w <= 0.0)
        return 0.0;
    float w1 = here.w, w2 = pow(max(0.5, w1), 0.4);
    float radius = 0.05 * (5.0 / w2 + 0.3);
    float nearEnd = (w1 * 0.005 + w2 * 0.05) * aoInfo.z, farEnd = (w1 * 0.05 + w2 * 2.0) * aoInfo.y;
    static const float lengths[10] = {0.021, 0.395, 0.842, 0.693, 0.235, 0.703, 0.350, 0.304, 0.920, 0.527};
    float sum = 0.0;
    float spin = frac(52.9829189 * frac(dot(floor(pixel), float2(0.06711056, 0.00583715)))) * 6.2831853; // 点ごとに回して、あとでならす
    for (int i = 0; i < 60; ++i) {
        float up = 1.0 - (i + 0.5) / 30.0, turn = i * 2.39996 + spin;
        float3 way = float3(float2(cos(turn), sin(turn)) * sqrt(saturate(1.0 - up * up)), up);
        float3 ray = way * (lengths[(uint)(i * 7) % 10] * radius);
        float2 spot = pixel + sign(dot(ray, here.xyz)) * ray.xy * float2(1.0, -1.0) * pane.zw;
        spot = clamp(spot, pane.xy, pane.xy + pane.zw - 1.0);
        float4 there = depthMap.Load(int3(int2(spot), 0));
        if (there.w <= 0.0)
            continue;
        float gap = here.w - there.w;
        sum += smoothstep(0.0, nearEnd, gap) * (1.0 - sqrt(smoothstep(nearEnd, farEnd, gap))) * (1.0 - dot(there.xyz, here.xyz));
    }
    float ao = 2.0 * sum / 60.0 * aoInfo.x * (1.0 + min(w1 / 120.0, 2.0));
    return ao > 0.0 ? pow(ao * 1.5, max(0.5, 1.5 - ao)) / 1.5 : 0.0;
}

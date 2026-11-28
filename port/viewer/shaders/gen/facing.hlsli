// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
    if (look_has_sdf_texture > 0.5 && look_sdf_strength > 0.0) { // 顔の SDF 影
    float3 sdfF = look_sdfFront;
    float3 sdfU = look_sdfUp;
    float3 sdfR = look_sdfRight;
    float4 sdfHere = lookImage_sdf_texture.Sample(lookSampler_sdf_texture, uv);
    float4 sdfThere = lookImage_sdf_texture.Sample(lookSampler_sdf_texture, float2(1.0 - uv.x, uv.y));
    float sdfSeen = max(sdfHere.r, sdfHere.g);
    // 画像の値の段（1/255 刻み）が、ぼかした影では縞に見える。まわりの 40 か所の、値の近い所をならす。
    // 影の境目をぼかすほど、広く、値の離れた所までならすので、影の形（鼻・まぶた・顔の中央の線）も一緒にぼける。
    float sdfBlur = look_shade_soft * 0.5;
    float sdfReach = min(0.03 + 0.35 * sdfBlur, 0.1);
    float sdfRange = 1.0 / (0.012 + 0.3 * sdfBlur + 40.0 * sdfBlur * sdfBlur);
    float4 sdfSumH = sdfHere * 0.001, sdfSumT = sdfThere * 0.001;
    float4 sdfAllH = float4(0.001, 0.001, 0.001, 0.001), sdfAllT = sdfAllH;
    for (int sdfI = 0; sdfI < 40; sdfI++) {
        float sdfPart = (float(sdfI) + 0.5) / 40.0;
        float sdfTurn = float(sdfI) * 2.39996;
        float2 sdfOff = float2(cos(sdfTurn), sin(sdfTurn)) * (sqrt(sdfPart) * sdfReach);
        float4 sdfA = lookImage_sdf_texture.SampleGrad(lookSampler_sdf_texture, uv + sdfOff, LOOK_GRAD(sdfReach * 0.095));
        float4 sdfB = lookImage_sdf_texture.SampleGrad(lookSampler_sdf_texture, float2(1.0 - uv.x, uv.y) + sdfOff, LOOK_GRAD(sdfReach * 0.095));
        float4 sdfDa = (sdfA - sdfHere) * sdfRange, sdfDb = (sdfB - sdfThere) * sdfRange;
        float4 sdfWa = saturate(1.0 - sdfDa * sdfDa * 0.25), sdfWb = saturate(1.0 - sdfDb * sdfDb * 0.25);
        // 真っ黒な所（顔の外）は混ぜない。
        float sdfNear = exp(-2.0 * sdfPart);
        float sdfMa = saturate((look_sdf_mode > 3.5 && look_sdf_mode < 4.5 ? sdfA.a : max(max(sdfA.r, sdfA.g), sdfA.b)) * 40.0);
        float sdfMb = saturate((look_sdf_mode > 3.5 && look_sdf_mode < 4.5 ? sdfB.a : max(max(sdfB.r, sdfB.g), sdfB.b)) * 40.0);
        sdfWa *= sdfWa * (sdfNear * sdfMa);
        sdfWb *= sdfWb * (sdfNear * sdfMb);
        sdfSumH += sdfA * sdfWa;
        sdfAllH += sdfWa;
        sdfSumT += sdfB * sdfWb;
        sdfAllT += sdfWb;
    }
    float4 sdfRawH = sdfHere, sdfRawT = sdfThere;
    sdfHere = sdfSumH / sdfAllH;
    sdfThere = sdfSumT / sdfAllT;
    float lightUp = dot(L, sdfU);
    float lightRight = dot(L, sdfR);
    float sdfK = saturate(lightRight / look_sdf_side * 0.5 + 0.5);
    if (look_sdf_flip > 0.5)
        sdfK = 1.0 - sdfK;
    float sdfFromLeft = sdfHere.r;
    float sdfFromRight = sdfHere.g;
    if (look_sdf_mode > 4.5) {
        // 値を 2 つに分けて入れた 1 枚（R が明るい半分、G が暗い半分。細かい段が出にくい）。
        sdfFromLeft = (sdfHere.r + sdfHere.g) * 0.5;
        sdfFromRight = (sdfThere.r + sdfThere.g) * 0.5;
        sdfSeen = max(max(sdfRawH.r, sdfRawH.g), max(sdfRawT.r, sdfRawT.g));
    } else if (look_sdf_mode > 3.5) {
        sdfFromLeft = sdfHere.a;
        sdfFromRight = sdfThere.a;
        sdfSeen = max(sdfRawH.a, sdfRawT.a);
    } else if (look_sdf_mode > 2.5) {
        float sdfHalf = saturate(dot(P - look_sdfCenter, sdfR) * 20.0 + 0.5);
        sdfFromLeft = lerp(sdfHere.r, sdfHere.g, sdfHalf);
        sdfFromRight = lerp(sdfHere.g, sdfHere.r, sdfHalf);
    } else if (look_sdf_mode > 0.5 && look_sdf_mode < 1.5) {
        sdfFromRight = sdfThere.r;
        sdfSeen = max(sdfRawH.r, sdfRawT.r);
    }
    float sdfSide = lerp(lookSdfValue(sdfFromLeft, look_sdf_value), lookSdfValue(sdfFromRight, look_sdf_value), sdfK);
    float sdfSign = sdfSide - lookSdfAngle(sdfF, L - sdfU * lightUp) - look_sdf_offset;
    if (look_sdf_vert > 0.0) {
        float sdfFour = look_sdf_mode > 1.5 && look_sdf_mode < 2.5 ? 1.0 : 0.0;
        float sdfKv = lerp(1.0, saturate(lightUp / look_sdf_side * 0.5 + 0.5), sdfFour);
        float sdfTall = lerp(lookSdfValue(sdfHere.a, look_sdf_value), lookSdfValue(sdfHere.b, look_sdf_value), sdfKv)
            - lookSdfAngle(sdfF, L - sdfR * lightRight) - look_sdf_offset;
        float sdfKeep = lerp(saturate(lightUp), 1.0, sdfFour) * saturate(1.0 - abs(lightRight));
        sdfSign = lerp(sdfSign, min(sdfSign, sdfTall), sdfKeep * look_sdf_vert);
    }
    float sdfUse = look_sdf_strength;
    if (look_sdf_blank > 0.5)
        sdfUse *= saturate(sdfSeen * 40.0);
    facing = lerp(facing, 0.5 + sdfSign, sdfUse);
    }
    if (look_has_mask_texture > 0.5 && look_ao_strength > 0.0) { // 凹みの影
    facing -= (1.0 - maskA.b) * 0.6 * look_ao_strength;
    albedo.rgb *= lerp(1.0, 0.5 + 0.5 * maskA.b, look_ao_strength * look_ao_dark);
    }

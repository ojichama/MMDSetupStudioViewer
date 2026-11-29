// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
    if (look_soft_curve > 0.0) { // 平らな所ほどぼかす
    float bend = length(fwidth(N)) / max(length(fwidth(P)), 0.00001);
    // SDF が明暗を決める所では、法線の曲がり具合を「法線を無視する量」だけ使わない
    //（法線を平らにした顔では、顔じゅうが「平ら」になって、SDF の影がぼけて薄れる）。
    float bendUse = 1.0 - sdfAmount * look_sdf_normal;
    softAt = lerp(softAt, look_soft_max, saturate(1.1 - bend * 0.3) * look_soft_curve * bendUse);
    }
    if (look_sss_break > 0.0) { // 縁の途切れ
    float cut1 = lookNoise2(uv * look_sss_break_scale + float2(3.1, 7.7)) * 0.65 + lookNoise2(uv * look_sss_break_scale * 2.7 + float2(5.3, 2.9)) * 0.35;
    edgeCut = lerp(1.0, smoothstep(0.0, 1.0, saturate((cut1 - look_sss_break * 0.58) * 4.0 + 0.5)), saturate(look_sss_break * 4.0));
    }
    if (look_soft_vary > 0.0) { // ぼかしのむら
    float patch1 = lookNoise2(uv * look_soft_vary_scale) * 0.7 + lookNoise2(uv * look_soft_vary_scale * 2.3 + float2(5.2, 1.3)) * 0.3;
    softAt = lerp(softAt, look_soft_max, saturate((patch1 - 0.36) * 3.6) * look_soft_vary);
    }
    if (look_has_soft_texture > 0.5) { // ぼかしの画像
    softAt = lerp(softAt, look_soft_max, (lookImage_soft_texture.Sample(lookSampler_soft_texture, uv).r));
    }
    if (look_has_sdf_texture > 0.5 && look_sdf_strength > 0.0) { // 顔の SDF 影
    float3 sdfF = look_sdfFront;
    float3 sdfU = look_sdfUp;
    float3 sdfR = look_sdfRight;
    float4 sdfHere = lookImage_sdf_texture.Sample(lookSampler_sdf_texture, uv);
    float4 sdfThere = lookImage_sdf_texture.Sample(lookSampler_sdf_texture, float2(1.0 - uv.x, uv.y));
    float sdfSeen = max(sdfHere.r, sdfHere.g);
    float4 sdfRawH = sdfHere, sdfRawT = sdfThere;
    // 「SDF をならす」（既定は切）。切ると、画像をそのまま読む（境目は、画像の値どおりになめらか）。
    // 入れると、まわりの値の近い所をならす（8 ビットの段が縞に見える画像向け）。ならす量はこの値を掛ける。
    if (look_sdf_smooth > 0.0) {
        // 画像の値の段（1/255 刻み）が、ぼかした影では縞に見える。まわりの 40 か所の、値の近い所をならす。
        // 影の境目をぼかすほど、広く、値の離れた所までならすので、影の形（鼻・まぶた・顔の中央の線）も一緒にぼける。
        // 境目の柔らかさは、ぼかしのむら・ぼかしの画像・平らな所ほどぼかすを入れたあとの、この場所の値（softAt）を使う
        //（グループの値だけを見ると、むらでぼかした所の SDF がならされず、値の細かい凸凹が筋になって見える）。
        float sdfBlur = softAt * 0.5;
        float sdfReach = min(0.03 + 0.35 * sdfBlur, 0.1);
        float sdfRange = 1.0 / (0.012 + 0.3 * sdfBlur + 40.0 * sdfBlur * sdfBlur);
        float4 sdfSumH = sdfHere * 0.001, sdfSumT = sdfThere * 0.001;
        float4 sdfAllH = float4(0.001, 0.001, 0.001, 0.001), sdfAllT = sdfAllH;
        // この場所（H）と、左右を返した場所（T）は、別々の回し方でならす（一緒に回すと、ほかの質感と重ねたときに
        // ps_3_0 の一時レジスタが足りなくなる）。真っ黒な所（顔の外）は混ぜない。
        for (int sdfI = 0; sdfI < 40; sdfI++) {
            float sdfPart = (float(sdfI) + 0.5) / 40.0;
            float sdfTurn = float(sdfI) * 2.39996;
            float4 sdfA = lookImage_sdf_texture.SampleGrad(lookSampler_sdf_texture, uv + float2(cos(sdfTurn), sin(sdfTurn)) * (sqrt(sdfPart) * sdfReach), LOOK_GRAD(sdfReach * 0.095));
            float4 sdfDa = (sdfA - sdfHere) * sdfRange;
            float4 sdfWa = saturate(1.0 - sdfDa * sdfDa * 0.25);
            float sdfMa = saturate((look_sdf_mode > 3.5 && look_sdf_mode < 4.5 ? sdfA.a : max(max(sdfA.r, sdfA.g), sdfA.b)) * 40.0);
            sdfWa *= sdfWa * (exp(-2.0 * sdfPart) * sdfMa);
            sdfSumH += sdfA * sdfWa;
            sdfAllH += sdfWa;
        }
        for (int sdfJ = 0; sdfJ < 40; sdfJ++) {
            float sdfPart = (float(sdfJ) + 0.5) / 40.0;
            float sdfTurn = float(sdfJ) * 2.39996;
            float4 sdfB = lookImage_sdf_texture.SampleGrad(lookSampler_sdf_texture, float2(1.0 - uv.x, uv.y) + float2(cos(sdfTurn), sin(sdfTurn)) * (sqrt(sdfPart) * sdfReach), LOOK_GRAD(sdfReach * 0.095));
            float4 sdfDb = (sdfB - sdfThere) * sdfRange;
            float4 sdfWb = saturate(1.0 - sdfDb * sdfDb * 0.25);
            float sdfMb = saturate((look_sdf_mode > 3.5 && look_sdf_mode < 4.5 ? sdfB.a : max(max(sdfB.r, sdfB.g), sdfB.b)) * 40.0);
            sdfWb *= sdfWb * (exp(-2.0 * sdfPart) * sdfMb);
            sdfSumT += sdfB * sdfWb;
            sdfAllT += sdfWb;
        }
        // ならして動かすのは、くっきりした影では段 1.5 つ分まで。値の急に変わる所（頬の三角・顔の中央の線）では、
        // 混ぜる点の組が画素ごとに入れ替わって値が揺れ、境目がギザギザになる。ぼかすほど、今までどおり大きく動かす。
        float sdfLimit = (0.006 + 400.0 * sdfBlur * sdfBlur * sdfBlur) * look_sdf_smooth;
        float4 sdfLimit4 = float4(sdfLimit, sdfLimit, sdfLimit, sdfLimit);
        sdfHere = sdfRawH + clamp(sdfSumH / sdfAllH - sdfRawH, -sdfLimit4, sdfLimit4);
        sdfThere = sdfRawT + clamp(sdfSumT / sdfAllT - sdfRawT, -sdfLimit4, sdfLimit4);
    }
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
    // 真上・真下に近い光では、左右のどちらの影かが決まらない（横向きの成分が小さく、向きが揺れる）。
    // SDF を薄めて、ふつうの明暗に戻す（真上・真下から約 14 度で SDF が消え始め、約 6 度で無くなる）。
    sdfUse *= saturate((length(L - sdfU * lightUp) - 0.1) * 6.6667);
    facing = lerp(facing, 0.5 + sdfSign, sdfUse);
    }
    if (look_has_mask_texture > 0.5 && look_ao_strength > 0.0) { // 凹みの影
    facing -= (1.0 - maskA.b) * 0.6 * look_ao_strength;
    albedo.rgb *= lerp(1.0, 0.5 + 0.5 * maskA.b, look_ao_strength * look_ao_dark);
    }

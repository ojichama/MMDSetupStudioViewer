// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
    if (look_soft_curve > 0.0) { // 平らな所ほどぼかす
    float bend = length(fwidth(N)) / max(length(fwidth(P)), 0.00001);
    softAt = lerp(softAt, look_soft_max, saturate(1.1 - bend * 0.3) * look_soft_curve);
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

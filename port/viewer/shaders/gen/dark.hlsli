// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
    if (look_shade2_strength > 0.0) { // 2 段目の影
    float lit2 = smoothstep(look_shade2_pos - look_shade2_soft * 0.5 - 0.0005, look_shade2_pos + look_shade2_soft * 0.5 + 0.0005, facing);
    dark *= lerp(float3(1.0, 1.0, 1.0), lerp(look_shade2_color, float3(1.0, 1.0, 1.0), lit2), look_shade2_strength);
    }
    if ((look_shadow_hue != 0.0 || look_shadow_sat != 1.0)) { // 影の色相と彩度
    dark = lookHue(dark, look_shadow_hue, look_shadow_sat);
    }

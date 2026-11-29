// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
    if (look_shade2_strength > 0.0) { // 2 段目の影
    float lit2 = smoothstep(look_shade2_pos - look_shade2_soft * 0.5 - 0.0005, look_shade2_pos + look_shade2_soft * 0.5 + 0.0005, facing);
    dark *= lerp(float3(1.0, 1.0, 1.0), lerp(look_shade2_color, float3(1.0, 1.0, 1.0), lit2), look_shade2_strength);
    }
    if ((look_shadow_hue != 0.0 || look_shadow_sat != 1.0)) { // 影の色相と彩度
    dark = lookHue(dark, look_shadow_hue, look_shadow_sat);
    }
    if (look_border_strength > 0.0) { // 影へ広がる境界の色
    // 境目のぼかしを、影の側へだけ「広がる幅」だけ広げる（光の側の端はそのまま）。
    // 広げた所では、影の色を光の色へ「広がる色」の分だけ寄せる。影の外側ほど遅れて暗くなる。
    // 落ち影の中では広げない（明暗に落ち影を掛けてから測る）。影そのものの境目は変えない。
    float borderMin = look_shade_pos - softAt * 0.5 - look_border_range;
    float borderW = saturate((facing * open - borderMin) / (softAt + look_border_range + 0.001));
    dark = lerp(dark, albedo.rgb, borderW * look_border_color * look_border_strength);
    }

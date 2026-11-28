// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
    if (look_has_ramp_texture > 0.5 && look_ramp_strength > 0.0) { // ランプ画像
    float rampAt = min(saturate(facing), 0.02 + 0.96 * max(open, saturate(facing) * 0.4));
    color = lerp(color, albedo.rgb * (lookImage_ramp_texture.Sample(lookSampler_ramp_texture, float2(rampAt, 0.5)).rgb), look_ramp_strength);
    }
    if (look_bounce_strength > 0.0) { // 影の照り返し
    color += albedo.rgb * look_bounce_color * ((0.35 + 0.65 * saturate(0.5 - 0.5 * N.y)) * (1.0 - lit) * look_bounce_strength * 0.6);
    }
    if (look_thin_strength > 0.0) { // 薄い布の透け
    color = lerp(color, albedo.rgb * look_thin_color, saturate(-dot(N, L)) * look_thin_strength * maskA.a);
    }

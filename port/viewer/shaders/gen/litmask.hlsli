// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
    if (look_fade_strength > 0.0) { // 片ぼかし
    float fadeAt = look_fade_mode > 0.5 ? (facing - look_shade_pos) / look_fade_width : (look_shade_pos - facing) / look_fade_width;
    float fadeT = saturate(fadeAt);
    fadeT = fadeT * fadeT * (3.0 - 2.0 * fadeT);
    lit = look_fade_mode > 0.5 ? lit * lerp(1.0, fadeT, look_fade_strength) : max(lit, fadeT * look_fade_strength);
    }
    if (look_has_paint_texture > 0.5 && look_paint_strength > 0.0) { // 描いた影
    float painted = (lookImage_paint_texture.Sample(lookSampler_paint_texture, uv).r) * look_paint_strength;
    lit = min(lit, 1.0 - painted);
    edgeAt = 1.6 * painted * (1.0 - painted);
    }

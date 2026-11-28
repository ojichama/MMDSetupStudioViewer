// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
    if (look_grad_strength > 0.0) { // 色のグラデーション
    float gradAt = look_grad_mode > 0.5 ? P.y : uv.y;
    float gradT = saturate((gradAt - look_grad_from) / (abs(look_grad_to - look_grad_from) < 0.001 ? 0.001 : look_grad_to - look_grad_from));
    albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), lerp(look_grad_start, look_grad_end, gradT * gradT * (3.0 - 2.0 * gradT)), look_grad_strength);
    }
    if (look_weave_strength > 0.0) { // 織り目
    float2 weave = uv * look_weave_scale;
    float weaveFade = saturate(1.6 - 2.0 * max(fwidth(weave.x), fwidth(weave.y)));
    float2 cross2 = frac(weave) - float2(0.5, 0.5);
    float over = frac((floor(weave.x) + floor(weave.y)) * 0.5) < 0.25 ? 1.0 : 0.0;
    float thread = lerp(cos(cross2.x * 3.14159) * (0.7 + 0.3 * cos(cross2.y * 3.14159)), cos(cross2.y * 3.14159) * (0.7 + 0.3 * cos(cross2.x * 3.14159)), over);
    float grain = lookHash(floor(weave)) * 0.25;
    albedo.rgb *= 1.0 - (0.55 - 0.45 * thread + grain * 0.4) * 0.5 * look_weave_strength * weaveFade;
    }
    if (look_blush_strength > 0.0 && look_has_blush_morph < 0.5) { // 赤み
    albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), look_blush_color, look_blush_strength * maskB.b);
    }
    if (look_blush_strength > 0.0 && look_has_blush_morph > 0.5) { // 赤み（モーフで動かす）
    albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), look_blush_color, look_blush_strength * maskB.b * 1.0);
    }
    if (look_stock_strength > 0.0) { // ストッキング
    float stockSheer = pow(toward + 0.0001, look_stock_power);
    albedo.rgb = lerp(albedo.rgb, lerp(look_stock_color, albedo.rgb * (look_stock_color * 0.45 + float3(0.55, 0.55, 0.55)), stockSheer * 0.8), look_stock_strength);
    }
    if (look_wet_strength > 0.0) { // 濡れ（色）
    albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), float3(0.86, 0.83, 0.82), look_wet_strength * maskA.r);
    }

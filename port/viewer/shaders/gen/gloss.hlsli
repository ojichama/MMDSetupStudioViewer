// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
    if (look_trans_strength > 0.0) { // 厚みの透け
    float through = pow(saturate(dot(V, normalize(N * 0.35 - L))) + 0.0001, look_trans_power);
    color += (albedo.rgb * 0.6 + float3(0.4, 0.4, 0.4)) * look_trans_color * (through * look_trans_strength * maskA.a * (0.12 + 0.88 * (1.0 - toward)));
    }
    if (look_pbr_strength > 0.0 && look_has_metal_texture < 0.5 && look_has_rough_texture < 0.5) { // 金属とつや
    float metal = look_pbr_metal * maskA.g;
    float gloss = lookGgx(N, L, V, look_pbr_rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open);
    gloss = lerp(gloss, smoothstep(0.7, 0.95, gloss) * 1.6, look_pbr_toon);
    color = color * (1.0 - metal * 0.55 * saturate(look_pbr_strength)) + lerp(float3(0.22, 0.22, 0.22), albedo.rgb, metal) * (gloss * look_pbr_strength * maskA.r);
    }
    if (look_pbr_strength > 0.0 && look_has_metal_texture < 0.5 && look_has_rough_texture > 0.5) { // 金属とつや（粗さのマップ）
    float metal = look_pbr_metal * maskA.g;
    float rough = lookRough(lookImage_rough_texture.Sample(lookSampler_rough_texture, uv), look_rough_channel, look_rough_invert, look_pbr_rough);
    float gloss = lookGgx(N, L, V, rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open);
    gloss = lerp(gloss, smoothstep(0.7, 0.95, gloss) * 1.6, look_pbr_toon);
    color = color * (1.0 - metal * 0.55 * saturate(look_pbr_strength)) + lerp(float3(0.22, 0.22, 0.22), albedo.rgb, metal) * (gloss * look_pbr_strength * maskA.r);
    }
    if (look_pbr_strength > 0.0 && look_has_metal_texture > 0.5 && look_has_rough_texture < 0.5) { // 金属とつや（金属度のマップ）
    float metal = look_pbr_metal * maskA.g * lookPick(lookImage_metal_texture.Sample(lookSampler_metal_texture, uv), look_metal_channel);
    float gloss = lookGgx(N, L, V, look_pbr_rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open);
    gloss = lerp(gloss, smoothstep(0.7, 0.95, gloss) * 1.6, look_pbr_toon);
    color = color * (1.0 - metal * 0.55 * saturate(look_pbr_strength)) + lerp(float3(0.22, 0.22, 0.22), albedo.rgb, metal) * (gloss * look_pbr_strength * maskA.r);
    }
    if (look_pbr_strength > 0.0 && look_has_metal_texture > 0.5 && look_has_rough_texture > 0.5) { // 金属とつや（金属度・粗さのマップ）
    float metal = look_pbr_metal * maskA.g * lookPick(lookImage_metal_texture.Sample(lookSampler_metal_texture, uv), look_metal_channel);
    float rough = lookRough(lookImage_rough_texture.Sample(lookSampler_rough_texture, uv), look_rough_channel, look_rough_invert, look_pbr_rough);
    float gloss = lookGgx(N, L, V, rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open);
    gloss = lerp(gloss, smoothstep(0.7, 0.95, gloss) * 1.6, look_pbr_toon);
    color = color * (1.0 - metal * 0.55 * saturate(look_pbr_strength)) + lerp(float3(0.22, 0.22, 0.22), albedo.rgb, metal) * (gloss * look_pbr_strength * maskA.r);
    }
    if (look_env_strength > 0.0 && look_has_metal_texture < 0.5 && look_has_rough_texture < 0.5) { // 映り込み
    float metal = look_pbr_metal * maskA.g;
    float edge = pow(1.0 - toward + 0.0001, 5.0);
    float3 tone = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metal);
    color += lookEnv(reflect(-V, N), look_pbr_rough, look_env_sky, look_env_ground) * (tone + (float3(1.0, 1.0, 1.0) - tone) * (edge * (1.0 - look_pbr_rough))) * (look_env_strength * maskA.r);
    }
    if (look_env_strength > 0.0 && look_has_metal_texture < 0.5 && look_has_rough_texture > 0.5) { // 映り込み（粗さのマップ）
    float metal = look_pbr_metal * maskA.g;
    float rough = lookRough(lookImage_rough_texture.Sample(lookSampler_rough_texture, uv), look_rough_channel, look_rough_invert, look_pbr_rough);
    float edge = pow(1.0 - toward + 0.0001, 5.0);
    float3 tone = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metal);
    color += lookEnv(reflect(-V, N), rough, look_env_sky, look_env_ground) * (tone + (float3(1.0, 1.0, 1.0) - tone) * (edge * (1.0 - rough))) * (look_env_strength * maskA.r);
    }
    if (look_env_strength > 0.0 && look_has_metal_texture > 0.5 && look_has_rough_texture < 0.5) { // 映り込み（金属度のマップ）
    float metal = look_pbr_metal * maskA.g * lookPick(lookImage_metal_texture.Sample(lookSampler_metal_texture, uv), look_metal_channel);
    float edge = pow(1.0 - toward + 0.0001, 5.0);
    float3 tone = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metal);
    color += lookEnv(reflect(-V, N), look_pbr_rough, look_env_sky, look_env_ground) * (tone + (float3(1.0, 1.0, 1.0) - tone) * (edge * (1.0 - look_pbr_rough))) * (look_env_strength * maskA.r);
    }
    if (look_env_strength > 0.0 && look_has_metal_texture > 0.5 && look_has_rough_texture > 0.5) { // 映り込み（金属度・粗さのマップ）
    float metal = look_pbr_metal * maskA.g * lookPick(lookImage_metal_texture.Sample(lookSampler_metal_texture, uv), look_metal_channel);
    float rough = lookRough(lookImage_rough_texture.Sample(lookSampler_rough_texture, uv), look_rough_channel, look_rough_invert, look_pbr_rough);
    float edge = pow(1.0 - toward + 0.0001, 5.0);
    float3 tone = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metal);
    color += lookEnv(reflect(-V, N), rough, look_env_sky, look_env_ground) * (tone + (float3(1.0, 1.0, 1.0) - tone) * (edge * (1.0 - rough))) * (look_env_strength * maskA.r);
    }
    if (look_ring_strength > 0.0) { // 帯のつや（天使の輪）
    float3 flow = float3(0.0, 1.0, 0.0) - N * N.y;
    flow = look_ring_uv > 0.5 ? lookTangent(N, P, uv, 1.0) : flow / sqrt(dot(flow, flow) + 0.0001);
    float jag = (lookNoise(uv.x * look_ring_jag_scale) - 0.5) * look_ring_jag * 0.5;
    float3 from = lerp(L, float3(0.0, 0.35, 0.0), look_ring_follow);
    color += look_ring_color * (lookBand(N, V, flow, from, jag - look_ring_pos, look_ring_width) * look_ring_strength * maskA.r * (0.35 + 0.65 * lit));
    }
    if (look_ring2_strength > 0.0) { // 帯のつや 2 本目
    float3 flow = float3(0.0, 1.0, 0.0) - N * N.y;
    flow = look_ring_uv > 0.5 ? lookTangent(N, P, uv, 1.0) : flow / sqrt(dot(flow, flow) + 0.0001);
    float jag = (lookNoise(uv.x * look_ring_jag_scale + 17.0) - 0.5) * look_ring_jag * 0.5;
    float3 from = lerp(L, float3(0.0, 0.35, 0.0), look_ring_follow);
    color += albedo.rgb * look_ring2_color * (lookBand(N, V, flow, from, jag - look_ring2_pos, saturate(look_ring_width * 1.6)) * look_ring2_strength * maskA.r * (0.35 + 0.65 * lit));
    }
    if (look_sheen_strength > 0.0) { // ベルベットのつや
    color += look_sheen_color * (pow(1.0 - toward + 0.0001, look_sheen_power) * look_sheen_strength * maskA.r * (0.35 + 0.65 * lit));
    }
    if (look_satin_strength > 0.0) { // サテンのつや
    float3 thread = lookTangent(N, P, uv, look_satin_turn > 0.5 ? 0.0 : 1.0);
    color += (albedo.rgb * 0.7 + float3(0.15, 0.15, 0.15)) * (lookBand(N, V, thread, L, 0.0, look_satin_width) * look_satin_strength * maskA.r * (0.25 + 0.75 * lit));
    }
    if (look_matcap1_strength > 0.0 && look_has_matcap1_texture > 0.5) { // MatCap 1（画像）
    float3 cap = (lookImage_matcap1_texture.Sample(lookSampler_matcap1_texture, seenN * float2(0.49, -0.49) + float2(0.5, 0.5)).rgb) * look_matcap1_color;
    color = lookBlend(color, cap, look_matcap1_mode, look_matcap1_strength * maskB.r);
    }
    if (look_matcap1_strength > 0.0 && look_has_matcap1_texture < 0.5) { // MatCap 1（画像なし）
    color = lookBlend(color, lookBall(seenN) * look_matcap1_color, look_matcap1_mode, look_matcap1_strength * maskB.r);
    }
    if (look_matcap2_strength > 0.0 && look_has_matcap2_texture > 0.5) { // MatCap 2（画像）
    float3 cap = (lookImage_matcap2_texture.Sample(lookSampler_matcap2_texture, seenN * float2(0.49, -0.49) + float2(0.5, 0.5)).rgb) * look_matcap2_color;
    color = lookBlend(color, cap, look_matcap2_mode, look_matcap2_strength * maskB.g);
    }
    if (look_matcap2_strength > 0.0 && look_has_matcap2_texture < 0.5) { // MatCap 2（画像なし）
    color = lookBlend(color, lookBall(seenN) * look_matcap2_color, look_matcap2_mode, look_matcap2_strength * maskB.g);
    }
    if (look_film_strength > 0.0) { // 薄膜の虹色
    float filmAt = look_film_scale * (1.0 - toward) * 6.2831853;
    float3 film = float3(0.5, 0.5, 0.5) + 0.5 * cos(float3(filmAt, filmAt + 2.0944, filmAt + 4.18879));
    color += film * (look_film_strength * maskB.a * (0.15 + 0.85 * (1.0 - toward)) * (0.4 + 0.6 * lit));
    }
    if (look_coat_strength > 0.0) { // クリアコート
    float coatEdge = 0.04 + 0.96 * pow(1.0 - toward + 0.0001, 5.0);
    float coatSpot = lookGgx(N, L, V, look_coat_rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open) * 0.3;
    color = color * (1.0 - coatEdge * 0.5 * look_coat_strength) + (float3(coatSpot, coatSpot, coatSpot) + lookEnv(reflect(-V, N), look_coat_rough, look_env_sky, look_env_ground) * coatEdge) * (look_coat_strength * maskA.r);
    }
    if (look_wet_strength > 0.0) { // 濡れ（つや）
    float wetSpot = lookGgx(N, L, V, 0.28) * saturate(dot(N, L) * 2.0) * 0.25 + pow(1.0 - toward + 0.0001, 4.0) * 0.35;
    float2 dropGrid = float2(uv.x * 34.0 + uv.y * 11.0, uv.y * 34.0 - uv.x * 11.0);
    float2 dropCell = floor(dropGrid);
    float dropSize = 0.06 + 0.16 * lookHash(dropCell + float2(8.8, 3.4));
    float2 dropAt = frac(dropGrid) - float2(0.25 + 0.5 * lookHash(dropCell), 0.25 + 0.5 * lookHash(dropCell + float2(5.1, 9.2)));
    float drop = lookHash(dropCell + float2(2.7, 1.3)) < look_wet_drops * 0.45 ? saturate(1.0 - length(dropAt) / dropSize) : 0.0;
    drop = drop * 0.35 + smoothstep(0.35, 0.6, drop) * saturate(1.0 - length(dropAt - float2(-0.03, -0.04)) / (dropSize * 0.5));
    color += float3(1.0, 1.0, 1.0) * ((wetSpot + drop * (0.35 + 0.65 * lit)) * look_wet_strength * maskA.r);
    }
    if (look_glitter_strength > 0.0) { // ラメ
    float2 gridAt = uv * look_glitter_scale;
    float2 grid = floor(gridAt);
    float3 tilt = float3(lookHash(grid), lookHash(grid + float2(3.1, 8.7)), lookHash(grid + float2(7.7, 1.9))) * 2.0 - float3(1.0, 1.0, 1.0);
    float2 spot = frac(gridAt) - float2(0.35 + 0.3 * lookHash(grid + float2(1.7, 6.1)), 0.35 + 0.3 * lookHash(grid + float2(9.2, 2.3)));
    float seed = lookHash(grid + float2(11.3, 4.2)) < look_glitter_amount ? 1.0 : 0.0;
    float flash = pow(saturate(dot(normalize(N + tilt * 0.45), normalize(L + V))) + 0.0001, 60.0) + 0.08 * pow(saturate(dot(normalize(tilt + V * 0.4), V)) + 0.0001, 24.0);
    float fade = saturate(1.5 - max(fwidth(gridAt.x), fwidth(gridAt.y)));
    color += look_glitter_color * (flash * seed * saturate(1.0 - dot(spot, spot) * 9.0) * fade * look_glitter_strength * maskB.a);
    }
    if (look_gem_strength > 0.0) { // 宝石・爪
    float3 ray = reflect(-V, N) * look_gem_facets;
    float3 facet = floor(ray + float3(0.5, 0.5, 0.5));
    float bright = lookHash(facet.xy + float2(facet.z * 3.7, facet.z * 1.9));
    float inner = pow(bright, 5.0) * 1.4 + pow(1.0 - toward + 0.0001, 3.0) * 0.6;
    float gemSpot = lookGgx(N, L, V, 0.12) * saturate(dot(N, L) * 2.0) * 0.12;
    color += (look_gem_color * (albedo.rgb * 0.7 + float3(0.3, 0.3, 0.3)) * inner + float3(gemSpot, gemSpot, gemSpot)) * (look_gem_strength * maskB.a * (0.45 + 0.55 * lit));
    }
    if (look_eye_caustic > 0.0) { // 虹彩の集光
    float2 eyeAt = lookEye(uv, look_eye_u, look_eye_v, look_eye_radius, look_eye_mirror, look_eye2_u, look_eye2_v);
    float2 glance = float2(dot(L, lookTangent(N, P, uv, 0.0)), dot(L, lookTangent(N, P, uv, 1.0)));
    float away = length(eyeAt);
    float against = saturate(-dot(eyeAt, glance) / (away * length(glance) + 0.001));
    color += albedo.rgb * look_eye_caustic_color * (against * against * smoothstep(0.15, 0.6, away) * (1.0 - smoothstep(0.8, 1.05, away)) * look_eye_caustic * 1.5);
    }
    if (look_eye_lid > 0.0) { // まぶたの影
    float2 eyeAt = lookEye(uv, look_eye_u, look_eye_v, look_eye_radius, look_eye_mirror, look_eye2_u, look_eye2_v);
    color *= lerp(float3(1.0, 1.0, 1.0), look_eye_lid_color, smoothstep(0.05, 0.75, -eyeAt.y + 0.1 * eyeAt.x * eyeAt.x) * look_eye_lid);
    }

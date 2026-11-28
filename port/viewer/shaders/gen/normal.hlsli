// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
    if (look_has_normal_texture > 0.5 && look_normal_strength > 0.0) { // ノーマルマップ
    float3 bump = (lookImage_normal_texture.Sample(lookSampler_normal_texture, uv).xyz * 2.0 - 1.0) * float3(look_normal_strength, look_normal_strength, 1.0);
    if (look_normal_flip > 0.5)
        bump.y = -bump.y;
    N = lookBend(N, P, uv, float3(bump.x, bump.y, max(bump.z, 0.05)));
    }
    if (look_has_detail_texture > 0.5 && look_detail_strength > 0.0) { // 細部ノーマル
    float3 fine = (lookImage_detail_texture.Sample(lookSampler_detail_texture, uv * look_detail_tile).xyz * 2.0 - 1.0) * float3(look_detail_strength, look_detail_strength, 1.0);
    if (look_normal_flip > 0.5)
        fine.y = -fine.y;
    N = lookBend(N, P, uv, float3(fine.x, fine.y, max(fine.z, 0.05)));
    }

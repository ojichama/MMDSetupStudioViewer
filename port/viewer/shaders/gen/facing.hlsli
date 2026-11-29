// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
    if (look_has_sdf_texture > 0.5 && look_sdf_strength > 0.0) { // 顔の SDF 影の割合
    // SDF が明暗を決める割合だけを先に出す（平らな所ほどぼかすが使う。SDF の影そのものは、境目の柔らかさが決まったあとで出す）。
    float4 sdfSeenH = lookImage_sdf_texture.Sample(lookSampler_sdf_texture, uv);
    float4 sdfSeenT = lookImage_sdf_texture.Sample(lookSampler_sdf_texture, float2(1.0 - uv.x, uv.y));
    float sdfSeen0 = max(sdfSeenH.r, sdfSeenH.g);
    if (look_sdf_mode > 4.5)
        sdfSeen0 = max(max(sdfSeenH.r, sdfSeenH.g), max(sdfSeenT.r, sdfSeenT.g));
    else if (look_sdf_mode > 3.5)
        sdfSeen0 = max(sdfSeenH.a, sdfSeenT.a);
    else if (look_sdf_mode > 0.5 && look_sdf_mode < 1.5)
        sdfSeen0 = max(sdfSeenH.r, sdfSeenT.r);
    sdfAmount = look_sdf_strength;
    if (look_sdf_blank > 0.5)
        sdfAmount *= saturate(sdfSeen0 * 40.0);
    }

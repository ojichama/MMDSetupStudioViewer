// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。

#define LOOK_DATA_VECTORS 75
#define look_shade_pos lookData[0].x
#define look_shade_soft lookData[0].y
#define look_shadow_strength lookData[0].z
#define look_shadow_color lookData[1].xyz
#define look_shadow_self lookData[2].x
#define look_toon_mix lookData[2].y
#define look_sss_strength lookData[2].z
#define look_sss_color lookData[3].xyz
#define look_sss_width lookData[4].x
#define look_sss_vivid lookData[4].y
#define look_sss_bleed lookData[4].z
#define look_selfshadow lookData[4].w
#define look_spec_scale lookData[5].x
#define look_spec_power lookData[5].y
#define look_spec_toon lookData[5].z
#define look_spec_own lookData[5].w
#define look_spec_color lookData[6].xyz
#define look_sphere_scale lookData[7].x
#define look_rim_color lookData[8].xyz
#define look_rim_strength lookData[9].x
#define look_rim_width lookData[9].y
#define look_fill_strength lookData[9].z
#define look_edge_own lookData[9].w
#define look_edge_width lookData[10].x
#define look_edge_color lookData[11].xyz
#define look_edge_trace lookData[12].x
#define look_normal_follow lookData[12].y
#define look_through_show lookData[12].z
#define look_through_hair lookData[12].w
#define look_fake_cast lookData[13].x
#define look_fake_strength lookData[13].y
#define look_fake_offset lookData[13].z
#define look_fake_x lookData[13].w
#define look_fake_soft lookData[14].x
#define look_fake_gap lookData[14].y
#define look_fake_hide lookData[14].z
#define look_fake_alpha lookData[14].w
#define look_fake_light lookData[15].x
#define look_fake_light_shift lookData[15].y
#define look_fake_light_mode lookData[15].z
#define look_fake_light_angle lookData[15].w
#define look_fake_front lookData[16].x
#define look_plane_shadow lookData[16].y
#define look_shade2_strength lookData[16].z
#define look_shade2_pos lookData[16].w
#define look_shade2_soft lookData[17].x
#define look_shade2_color lookData[18].xyz
#define look_shadow_hue lookData[19].x
#define look_shadow_sat lookData[19].y
#define look_border_strength lookData[19].z
#define look_border_color lookData[20].xyz
#define look_border_range lookData[21].x
#define look_bounce_strength lookData[21].y
#define look_bounce_color lookData[22].xyz
#define look_ramp_strength lookData[23].x
#define look_soft_max lookData[23].y
#define look_soft_vary lookData[23].z
#define look_soft_vary_scale lookData[23].w
#define look_sss_break lookData[24].x
#define look_sss_break_scale lookData[24].y
#define look_soft_curve lookData[24].z
#define look_fade_strength lookData[24].w
#define look_fade_mode lookData[25].x
#define look_fade_width lookData[25].y
#define look_paint_strength lookData[25].z
#define look_cast_soft lookData[25].w
#define look_sss_cast lookData[26].x
#define look_normal_strength lookData[26].y
#define look_normal_flip lookData[26].z
#define look_detail_strength lookData[26].w
#define look_detail_tile lookData[27].x
#define look_weave_strength lookData[27].y
#define look_weave_scale lookData[27].z
#define look_ao_strength lookData[27].w
#define look_ao_dark lookData[28].x
#define look_pbr_strength lookData[28].y
#define look_pbr_metal lookData[28].z
#define look_pbr_rough lookData[28].w
#define look_metal_channel lookData[29].x
#define look_rough_channel lookData[29].y
#define look_rough_invert lookData[29].z
#define look_pbr_toon lookData[29].w
#define look_env_strength lookData[30].x
#define look_env_sky lookData[31].xyz
#define look_env_ground lookData[32].xyz
#define look_coat_strength lookData[33].x
#define look_coat_rough lookData[33].y
#define look_matcap1_strength lookData[33].z
#define look_matcap1_mode lookData[33].w
#define look_matcap1_color lookData[34].xyz
#define look_matcap2_strength lookData[35].x
#define look_matcap2_mode lookData[35].y
#define look_matcap2_color lookData[36].xyz
#define look_ring_strength lookData[37].x
#define look_ring_color lookData[38].xyz
#define look_ring_pos lookData[39].x
#define look_ring_width lookData[39].y
#define look_ring_follow lookData[39].z
#define look_ring_jag lookData[39].w
#define look_ring_jag_scale lookData[40].x
#define look_ring_uv lookData[40].y
#define look_ring2_strength lookData[40].z
#define look_ring2_color lookData[41].xyz
#define look_ring2_pos lookData[42].x
#define look_grad_strength lookData[42].y
#define look_grad_mode lookData[42].z
#define look_grad_from lookData[42].w
#define look_grad_to lookData[43].x
#define look_grad_start lookData[44].xyz
#define look_grad_end lookData[45].xyz
#define look_trans_strength lookData[46].x
#define look_trans_color lookData[47].xyz
#define look_trans_power lookData[48].x
#define look_thin_strength lookData[48].y
#define look_thin_color lookData[49].xyz
#define look_wet_strength lookData[50].x
#define look_wet_drops lookData[50].y
#define look_blush_strength lookData[50].z
#define look_blush_color lookData[51].xyz
#define look_sheen_strength lookData[52].x
#define look_sheen_color lookData[53].xyz
#define look_sheen_power lookData[54].x
#define look_satin_strength lookData[54].y
#define look_satin_width lookData[54].z
#define look_satin_turn lookData[54].w
#define look_stock_strength lookData[55].x
#define look_stock_color lookData[56].xyz
#define look_stock_power lookData[57].x
#define look_glitter_strength lookData[57].y
#define look_glitter_color lookData[58].xyz
#define look_glitter_scale lookData[59].x
#define look_glitter_amount lookData[59].y
#define look_film_strength lookData[59].z
#define look_film_scale lookData[59].w
#define look_gem_strength lookData[60].x
#define look_gem_color lookData[61].xyz
#define look_gem_facets lookData[62].x
#define look_eye_parallax lookData[62].y
#define look_eye_wobble lookData[62].z
#define look_eye_wobble_speed lookData[62].w
#define look_eye_caustic lookData[63].x
#define look_eye_caustic_color lookData[64].xyz
#define look_eye_lid lookData[65].x
#define look_eye_lid_color lookData[66].xyz
#define look_eye_u lookData[67].x
#define look_eye_v lookData[67].y
#define look_eye_radius lookData[67].z
#define look_eye_mirror lookData[67].w
#define look_eye2_u lookData[68].x
#define look_eye2_v lookData[68].y
#define look_sdf_strength lookData[68].z
#define look_sdf_mode lookData[68].w
#define look_sdf_value lookData[69].x
#define look_sdf_flip lookData[69].y
#define look_sdf_offset lookData[69].z
#define look_sdf_side lookData[69].w
#define look_sdf_vert lookData[70].x
#define look_sdf_blank lookData[70].y
#define look_sdf_normal lookData[70].z
#define look_sdf_smooth lookData[70].w
#define look_has_hint_texture lookData[71].x
#define look_has_shadow_texture lookData[71].y
#define look_has_paint_texture lookData[71].z
#define look_has_soft_texture lookData[71].w
#define look_has_ramp_texture lookData[72].x
#define look_has_normal_texture lookData[72].y
#define look_has_detail_texture lookData[72].z
#define look_has_matcap1_texture lookData[72].w
#define look_has_matcap2_texture lookData[73].x
#define look_has_mask_texture lookData[73].y
#define look_has_mask2_texture lookData[73].z
#define look_has_rough_texture lookData[73].w
#define look_has_metal_texture lookData[74].x
#define look_has_blush_morph lookData[74].y
#define look_has_sdf_texture lookData[74].z
#define look_has_sdf_bone lookData[74].w
#define look_sdfFront headFront.xyz
#define look_sdfUp headUp.xyz
#define look_sdfRight headRight.xyz
#define look_sdfCenter headCenter.xyz
#define look_eyeFront headFront.xyz

Texture2D<float4> lookImage_shadow_texture : register(t3, space2);
SamplerState lookSampler_shadow_texture : register(s3, space2);
Texture2D<float4> lookImage_paint_texture : register(t4, space2);
SamplerState lookSampler_paint_texture : register(s4, space2);
Texture2D<float4> lookImage_soft_texture : register(t5, space2);
SamplerState lookSampler_soft_texture : register(s5, space2);
Texture2D<float4> lookImage_ramp_texture : register(t6, space2);
SamplerState lookSampler_ramp_texture : register(s6, space2);
Texture2D<float4> lookImage_normal_texture : register(t7, space2);
SamplerState lookSampler_normal_texture : register(s7, space2);
Texture2D<float4> lookImage_detail_texture : register(t8, space2);
SamplerState lookSampler_detail_texture : register(s8, space2);
Texture2D<float4> lookImage_matcap1_texture : register(t9, space2);
SamplerState lookSampler_matcap1_texture : register(s9, space2);
Texture2D<float4> lookImage_matcap2_texture : register(t10, space2);
SamplerState lookSampler_matcap2_texture : register(s10, space2);
Texture2D<float4> lookImage_mask_texture : register(t11, space2);
SamplerState lookSampler_mask_texture : register(s11, space2);
Texture2D<float4> lookImage_mask2_texture : register(t12, space2);
SamplerState lookSampler_mask2_texture : register(s12, space2);
Texture2D<float4> lookImage_rough_texture : register(t13, space2);
SamplerState lookSampler_rough_texture : register(s13, space2);
Texture2D<float4> lookImage_metal_texture : register(t14, space2);
SamplerState lookSampler_metal_texture : register(s14, space2);
Texture2D<float4> lookImage_sdf_texture : register(t15, space2);
SamplerState lookSampler_sdf_texture : register(s15, space2);

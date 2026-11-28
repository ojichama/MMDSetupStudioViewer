#define VIEWER_SM 3
// MikuDanceViewer skin effect (self-written; no original MikuMikuDance code).
//
// The host (src/render/model_renderers.cpp, accessory.cpp) drives this effect
// through the parameter and technique names below, so those names are fixed.
// gen_viewer_assets.py prepends "#define VIEWER_SM 2|3" and writes
// skin_sm2.fx / skin_sm3.fx, which the viewer embeds as RCDATA 117 / 118.
//
// Shading model:
//   * stage 0 holds the shadow map (R32F depth written by ZValuePlotTec),
//     stage 1 the material texture, stage 2 the sphere map.
//   * "comp" is how much light reaches the pixel: 1 lit, 0 shadowed.
//     Model techniques (BufferShadow*/BShadow*) also clamp it with N.L*3 so
//     back-facing areas take the toon colour; accessory techniques
//     (Diffuse*) light per vertex and only use the shadow map.
//   * Outside the shadow map the pixel is lit and "transp" is ignored.

#if VIEWER_SM >= 3
#define VS_PROFILE vs_3_0
#define PS_PROFILE ps_3_0
#define SKII1 1500
#define SKII2 8000
#else
#define VS_PROFILE vs_2_0
#define PS_PROFILE ps_2_0
int SKII1;            // host SetInt: 600 for an R32F target, else 500
#define SKII2 2000
#endif

float4x4 matLightViewProj;
float4x4 matWorldViewProj;
float4x4 matWorld;
float4x4 matRotate;
float4x4 matWRotate;
float4 EgColor;       // material base colour (edge colour in ColorRenderTec)
float4 ToonColor;
float4 LightDir;
float4 SpcColor;      // rgb specular colour, w shininess
float4 Place;         // camera position
float4 DifColor;
float4 TexCAdd;
float4 TexCMul;
float4 SphCAdd;
float4 SphCMul;
float4 MatDifColor;
float4 MatAmbColor;
float4 MatEmsColor;
float4 MatSpcColor;
bool parthf;          // perspective shadow map
bool spadd;           // sphere map is additive
bool transp;          // half-transparent inside the shadow map

sampler ShadowSmp : register(s0) = sampler_state
{
    AddressU = Clamp;
    AddressV = Clamp;
    AddressW = Clamp;
    MinFilter = Linear;
    MagFilter = Linear;
    MipFilter = None;
};
sampler s1 : register(s1);
sampler s2 : register(s2);

// ---------------------------------------------------------------------------
// shared pieces
// ---------------------------------------------------------------------------
float4 Specular(float3 n, float3 eye)
{
    float3 h = normalize(-LightDir.xyz + normalize(eye));
    float s = pow(max(0.0, dot(normalize(n), h)), SpcColor.w);
    float4 c = saturate(s * SpcColor);
    c.w = 0.0;
    return c;
}

// Light reaching the pixel.  inside = 1 when the pixel maps into the shadow
// map, 0 otherwise (then the pixel is simply lit).
float Lit(float4 zc, float3 n, float toonClamp, out float inside)
{
    float3 p = zc.xyz / zc.w;
    float2 uv = float2(0.5 + 0.5 * p.x, 0.5 - 0.5 * p.y);
    inside = (uv.x >= 0.0 && uv.x <= 1.0 && uv.y >= 0.0 && uv.y <= 1.0) ? 1.0 : 0.0;
    float depth = tex2D(ShadowSmp, uv).r;
    float k = parthf ? SKII2 * uv.y : SKII1;
    float c = 1.0 - saturate(max(p.z - depth, 0.0) * k - 0.3);
    float nl = saturate(dot(normalize(n), -LightDir.xyz) * 3.0);
    c = lerp(c, min(nl, c), toonClamp);
    return lerp(1.0, c, inside);
}

// Model finish: toon colour fills the unlit part, half alpha when "transp".
float4 ToonFinish(float4 base, float baseAlpha, float4 spec, float4 zc, float3 n)
{
    float inside;
    float c = Lit(zc, n, 1.0, inside);
    float4 o = base * (c + ToonColor * (1.0 - c)) + spec * c;
    o.w = (transp && inside > 0.5) ? 0.5 : baseAlpha;
    return o;
}

// Accessory finish: blend the per-vertex lit colour with the unlit one.
float4 DiffuseFinish(float4 lit, float4 unlit, float alpha, float4 spec, float4 zc, float3 n)
{
    float inside;
    float c = Lit(zc, n, 0.0, inside);
    float4 o = (lit + spec) * c + unlit * (1.0 - c);
    o.w = alpha;
    return o;
}

float4 TexTerm(float4 t, float4 mulv, float4 addv)
{
    // palette: lerp between 1 and (t*mul+add) by the palette's own alpha
    float a = mulv.w + addv.w;
    return (t * mulv + addv) * a + (1.0 - a);
}

float2 SphereUv(float2 v)
{
    return float2(v.x * 0.5 + 0.5, v.y * -0.5 + 0.5);
}

// ---------------------------------------------------------------------------
// flat colour (edges) and shadow-map depth
// ---------------------------------------------------------------------------
float4 ColorRender_VS(float4 Pos : POSITION) : POSITION
{
    return mul(Pos, matWorldViewProj);
}

float4 ColorRender_PS() : COLOR
{
    return EgColor;
}

technique ColorRenderTec
{
    pass P0
    {
        ColorOp[0] = Disable;
        AlphaOp[0] = Disable;
        VertexShader = compile VS_PROFILE ColorRender_VS();
        PixelShader = compile PS_PROFILE ColorRender_PS();
    }
}

struct ZV_OUT
{
    float4 Pos : POSITION;
    float4 Z : TEXCOORD0;
};

ZV_OUT ZValuePlot_VS(float4 Pos : POSITION)
{
    ZV_OUT o;
    o.Pos = mul(Pos, matLightViewProj);
    o.Z = o.Pos;
    return o;
}

float4 ZValuePlot_PS(float4 Z : TEXCOORD0) : COLOR
{
    return float4(Z.z / Z.w, 0.0, 0.0, 1.0);
}

technique ZValuePlotTec
{
    pass P0
    {
        ColorOp[0] = Disable;
        AlphaOp[0] = Disable;
        AlphaBlendEnable = FALSE;
        VertexShader = compile VS_PROFILE ZValuePlot_VS();
        PixelShader = compile PS_PROFILE ZValuePlot_PS();
    }
}

// ---------------------------------------------------------------------------
// model techniques
// ---------------------------------------------------------------------------
struct M_OUT
{
    float4 Pos : POSITION;
    float4 ZC : TEXCOORD0;
    float2 Tex : TEXCOORD1;
    float2 Sp : TEXCOORD2;
    float3 N : TEXCOORD3;
    float3 Eye : TEXCOORD4;
};

M_OUT ModelVS(float4 Pos, float3 Normal, float2 Tex, float2 Sp)
{
    M_OUT o;
    o.Pos = mul(Pos, matWorldViewProj);
    o.ZC = mul(Pos, matLightViewProj);
    o.Tex = Tex;
    o.Sp = Sp;
    o.N = Normal;
    o.Eye = Place.xyz - Pos.xyz;
    return o;
}

float2 RotatedNormal(float3 Normal)
{
    return mul(float4(Normal, 0.0), matRotate).xy;
}

// no texture
M_OUT BufferShadow_VS(float4 Pos : POSITION, float3 Normal : NORMAL)
{
    return ModelVS(Pos, Normal, 0.0, 0.0);
}

float4 BufferShadow_PS(M_OUT i) : COLOR
{
    return ToonFinish(EgColor, EgColor.w, Specular(i.N, i.Eye), i.ZC, i.N);
}

technique BufferShadowTec
{
    pass P0
    {
        ColorOp[0] = Disable;
        AlphaOp[0] = Disable;
        VertexShader = compile VS_PROFILE BufferShadow_VS();
        PixelShader = compile PS_PROFILE BufferShadow_PS();
    }
}

// texture
M_OUT BShadowTexture_VS(float4 Pos : POSITION, float3 Normal : NORMAL, float2 Tex : TEXCOORD0)
{
    return ModelVS(Pos, Normal, Tex, 0.0);
}

float4 BShadowTexture_PS(M_OUT i) : COLOR
{
    float4 t = tex2D(s1, i.Tex);
    float4 base = EgColor * TexTerm(t, TexCMul, TexCAdd);
    return ToonFinish(base, EgColor.w * t.w, Specular(i.N, i.Eye), i.ZC, i.N);
}

technique BShadowTextureTec
{
    pass P0
    {
        ColorOp[0] = Disable;
        AlphaOp[0] = Disable;
        VertexShader = compile VS_PROFILE BShadowTexture_VS();
        PixelShader = compile PS_PROFILE BShadowTexture_PS();
    }
}

// sphere map only (stage 1)
M_OUT BShadowSphia_VS(float4 Pos : POSITION, float3 Normal : NORMAL)
{
    return ModelVS(Pos, Normal, 0.0, RotatedNormal(Normal));
}

float4 BShadowSphia_PS(M_OUT i) : COLOR
{
    float4 s = tex2D(s1, SphereUv(i.Sp));
    float a = SphCMul.w + SphCAdd.w;
    float4 term = s * SphCMul + SphCAdd;
    float4 base = spadd ? EgColor + term * a : EgColor * (term * a + (1.0 - a));
    return ToonFinish(base, EgColor.w * s.w, Specular(i.N, i.Eye), i.ZC, i.N);
}

technique BShadowSphiaTec
{
    pass P0
    {
        ColorOp[0] = Disable;
        AlphaOp[0] = Disable;
        VertexShader = compile VS_PROFILE BShadowSphia_VS();
        PixelShader = compile PS_PROFILE BShadowSphia_PS();
    }
}

// texture (stage 1) + sphere map (stage 2)
M_OUT BShadowSphiaTexture_VS(float4 Pos : POSITION, float3 Normal : NORMAL,
                             float2 Tex : TEXCOORD0)
{
    return ModelVS(Pos, Normal, Tex, RotatedNormal(Normal));
}

float4 TexSphere(float2 tex, float2 sp, out float alpha)
{
    float4 t = tex2D(s1, tex);
    float4 s = tex2D(s2, sp);
    float4 texColor = TexTerm(t, TexCMul, TexCAdd);
    float a = SphCMul.w + SphCAdd.w;
    float4 term = s * SphCMul + SphCAdd;
    alpha = EgColor.w * t.w * s.w;
    return spadd ? EgColor * texColor + term * a
                 : EgColor * texColor * (term * a + (1.0 - a));
}

float4 BShadowSphiaTexture_PS(M_OUT i) : COLOR
{
    float alpha;
    float4 base = TexSphere(i.Tex, SphereUv(i.Sp), alpha);
    return ToonFinish(base, alpha, Specular(i.N, i.Eye), i.ZC, i.N);
}

technique BShadowSphiaTextureTec
{
    pass P0
    {
        ColorOp[0] = Disable;
        AlphaOp[0] = Disable;
        VertexShader = compile VS_PROFILE BShadowSphiaTexture_VS();
        PixelShader = compile PS_PROFILE BShadowSphiaTexture_PS();
    }
}

// second UV set as the (sphere-palette) texture on stage 1
M_OUT BShadowTexCd2_VS(float4 Pos : POSITION, float3 Normal : NORMAL, float2 Tex : TEXCOORD1)
{
    return ModelVS(Pos, Normal, Tex, 0.0);
}

float4 BShadowTexCd2_PS(M_OUT i) : COLOR
{
    float4 t = tex2D(s1, i.Tex);
    float4 base = EgColor * TexTerm(t, SphCMul, SphCAdd);
    return ToonFinish(base, EgColor.w * t.w, Specular(i.N, i.Eye), i.ZC, i.N);
}

technique BShadowTexCd2Tec
{
    pass P0
    {
        ColorOp[0] = Disable;
        AlphaOp[0] = Disable;
        VertexShader = compile VS_PROFILE BShadowTexCd2_VS();
        PixelShader = compile PS_PROFILE BShadowTexCd2_PS();
    }
}

// texture (stage 1, UV0) + second texture (stage 2, UV1)
M_OUT BShadowTextureTexCd2Tec_VS(float4 Pos : POSITION, float3 Normal : NORMAL,
                                 float2 Tex : TEXCOORD0, float2 Tex2 : TEXCOORD1)
{
    return ModelVS(Pos, Normal, Tex, Tex2);
}

float4 BShadowTextureTexCd2Tec_PS(M_OUT i) : COLOR
{
    float alpha;
    float4 base = TexSphere(i.Tex, i.Sp, alpha);
    return ToonFinish(base, alpha, Specular(i.N, i.Eye), i.ZC, i.N);
}

technique BShadowTextureTexCd2Tec
{
    pass P0
    {
        ColorOp[0] = Disable;
        AlphaOp[0] = Disable;
        VertexShader = compile VS_PROFILE BShadowTextureTexCd2Tec_VS();
        PixelShader = compile PS_PROFILE BShadowTextureTexCd2Tec_PS();
    }
}

// ---------------------------------------------------------------------------
// accessory techniques (per-vertex diffuse, world-space normals)
// ---------------------------------------------------------------------------
struct A_OUT
{
    float4 Pos : POSITION;
    float4 ZC : TEXCOORD0;
    float2 Tex : TEXCOORD1;
    float2 Sp : TEXCOORD2;
    float3 N : TEXCOORD3;
    float3 Eye : TEXCOORD4;
    float4 Color : COLOR0;
};

A_OUT AccessoryVS(float4 Pos, float3 Normal, float2 Tex, float2 Sp)
{
    A_OUT o;
    o.Pos = mul(Pos, matWorldViewProj);
    o.ZC = mul(Pos, matLightViewProj);
    o.Tex = Tex;
    o.Sp = Sp;
    o.N = mul(float4(Normal, 0.0), matWorld).xyz;
    o.Eye = Place.xyz - mul(Pos, matWorld).xyz;
    float nl = dot(normalize(o.N), -LightDir.xyz);
    o.Color = saturate(EgColor + max(0.0, DifColor * nl));
    o.Color.w = EgColor.w;
    return o;
}

float2 WorldRotatedNormal(float3 Normal)
{
    return mul(float4(Normal, 0.0), matWRotate).xy;
}

A_OUT DiffuseBufferShadow_VS(float4 Pos : POSITION, float3 Normal : NORMAL)
{
    return AccessoryVS(Pos, Normal, 0.0, 0.0);
}

float4 DiffuseBufferShadow_PS(A_OUT i) : COLOR
{
    return DiffuseFinish(i.Color, EgColor, i.Color.w, Specular(i.N, i.Eye), i.ZC, i.N);
}

technique DiffuseBufferShadowTec
{
    pass P0
    {
        ColorOp[0] = Disable;
        AlphaOp[0] = Disable;
        VertexShader = compile VS_PROFILE DiffuseBufferShadow_VS();
        PixelShader = compile PS_PROFILE DiffuseBufferShadow_PS();
    }
}

A_OUT DiffuseBSTexture_VS(float4 Pos : POSITION, float3 Normal : NORMAL, float2 Tex : TEXCOORD0)
{
    return AccessoryVS(Pos, Normal, Tex, 0.0);
}

float4 DiffuseBSTexture_PS(A_OUT i) : COLOR
{
    float4 t = tex2D(s1, i.Tex);
    return DiffuseFinish(i.Color * t, EgColor * t, EgColor.w * t.w, Specular(i.N, i.Eye), i.ZC,
                         i.N);
}

technique DiffuseBSTextureTec
{
    pass P0
    {
        ColorOp[0] = Disable;
        AlphaOp[0] = Disable;
        VertexShader = compile VS_PROFILE DiffuseBSTexture_VS();
        PixelShader = compile PS_PROFILE DiffuseBSTexture_PS();
    }
}

A_OUT DiffuseBSSphia_VS(float4 Pos : POSITION, float3 Normal : NORMAL)
{
    return AccessoryVS(Pos, Normal, 0.0, WorldRotatedNormal(Normal));
}

float4 DiffuseBSSphia_PS(A_OUT i) : COLOR
{
    float4 s = tex2D(s1, SphereUv(i.Sp));
    float4 lit = spadd ? i.Color + s : i.Color * s;
    float4 unlit = spadd ? EgColor + s : EgColor * s;
    return DiffuseFinish(lit, unlit, EgColor.w, Specular(i.N, i.Eye), i.ZC, i.N);
}

technique DiffuseBSSphiaTec
{
    pass P0
    {
        ColorOp[0] = Disable;
        AlphaOp[0] = Disable;
        VertexShader = compile VS_PROFILE DiffuseBSSphia_VS();
        PixelShader = compile PS_PROFILE DiffuseBSSphia_PS();
    }
}

A_OUT DiffuseBSSphiaTex_VS(float4 Pos : POSITION, float3 Normal : NORMAL, float2 Tex : TEXCOORD0)
{
    return AccessoryVS(Pos, Normal, Tex, WorldRotatedNormal(Normal));
}

float4 DiffuseBSSphiaTex_PS(A_OUT i) : COLOR
{
    float4 t = tex2D(s1, i.Tex);
    float4 s = tex2D(s2, SphereUv(i.Sp));
    float4 lit = spadd ? i.Color * t + s : i.Color * t * s;
    float4 unlit = spadd ? EgColor * t + s : EgColor * t * s;
    return DiffuseFinish(lit, unlit, EgColor.w * t.w, Specular(i.N, i.Eye), i.ZC, i.N);
}

technique DiffuseBSSphiaTexTec
{
    pass P0
    {
        ColorOp[0] = Disable;
        AlphaOp[0] = Disable;
        VertexShader = compile VS_PROFILE DiffuseBSSphiaTex_VS();
        PixelShader = compile PS_PROFILE DiffuseBSSphiaTex_PS();
    }
}

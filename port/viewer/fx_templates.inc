// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。

const char kHeader[] =
    R"FX(// ------------------------------------------------------------
//  MMD Setup Studio が書き出したエフェクト（MME 用）
//  ビューア（MMD Setup Studio Viewer）の「シェーダー」カードで調整した値から作っている。
//  値を変えるときは、ビューアで調整して書き出し直すか、下の G0_〜 の数値を直す。
// ------------------------------------------------------------
float4x4 WorldViewProjMatrix : WORLDVIEWPROJECTION;
float4x4 WorldMatrix : WORLD;
float4x4 ViewMatrix : VIEW;
float4x4 ViewProjMatrix : VIEWPROJECTION;
float4x4 LightWorldViewProjMatrix : WORLDVIEWPROJECTION < string Object = "Light"; >;

float3 LightDirection : DIRECTION < string Object = "Light"; >;
float3 CameraPosition : POSITION < string Object = "Camera"; >;

float4 MaterialDiffuse : DIFFUSE < string Object = "Geometry"; >;
float3 MaterialAmbient : AMBIENT < string Object = "Geometry"; >;
float3 MaterialEmmisive : EMISSIVE < string Object = "Geometry"; >;
float3 MaterialSpecular : SPECULAR < string Object = "Geometry"; >;
float SpecularPower : SPECULARPOWER < string Object = "Geometry"; >;
float3 MaterialToon : TOONCOLOR;
float4 EdgeColor : EDGECOLOR;
float4 GroundShadowColor : GROUNDSHADOWCOLOR;
float3 LightAmbient : AMBIENT < string Object = "Light"; >;
float3 LightSpecular : SPECULAR < string Object = "Light"; >;

// 影の無いところの色（材質の色 × 照明）。MMD の標準の描き方と同じ。
static float3 BaseColor = saturate(MaterialAmbient * LightAmbient + MaterialEmmisive);
static float3 SpecularColor = MaterialSpecular * LightSpecular;

// MME が材質ごとに入れる旗（名前が決まっている）。
bool use_texture;
bool use_subtexture;
bool use_spheremap;
bool use_toon;
bool parthf;
bool transp;
bool spadd;

texture ObjectTexture : MATERIALTEXTURE;
sampler ObjTexSampler = sampler_state {
    texture = <ObjectTexture>;
    MINFILTER = ANISOTROPIC; MAGFILTER = LINEAR; MIPFILTER = LINEAR; MAXANISOTROPY = 8;
    ADDRESSU = WRAP; ADDRESSV = WRAP;
};
texture ObjectSphereMap : MATERIALSPHEREMAP;
sampler ObjSphereSampler = sampler_state {
    texture = <ObjectSphereMap>;
    MINFILTER = LINEAR; MAGFILTER = LINEAR; MIPFILTER = LINEAR;
    ADDRESSU = WRAP; ADDRESSV = WRAP;
};
// セルフシャドウ用の奥行き（MMD が 0 番に入れる）。
sampler ShadowBufSampler : register(s0);

// MMD のセルフシャドウと同じ濃さの決め方（mode1 は一定、mode2 は遠いほど強く）。
#define SHADOW_GAIN_MODE1 1500
#define SHADOW_GAIN_MODE2 8000

struct VS_OUTPUT {
    float4 Pos : POSITION;
    float4 ZCalcTex : TEXCOORD0; // 光から見た位置
    float2 Tex : TEXCOORD1;
    float2 SubTex : TEXCOORD2;   // 追加 UV 1（サブテクスチャ用）
    float3 Normal : TEXCOORD3;
    float3 Eye : TEXCOORD4;      // 頂点からカメラへ
    float2 SpTex : TEXCOORD5;    // スフィア用（カメラから見た法線）
    float4 ScreenPos : TEXCOORD6; // 画面の位置（髪ごしのマスクを引く）
};

VS_OUTPUT MainVS(float4 Pos : POSITION, float3 Normal : NORMAL, float2 Tex : TEXCOORD0,
                 float2 Tex1 : TEXCOORD1) {
    VS_OUTPUT Out = (VS_OUTPUT)0;
    Out.Pos = mul(Pos, WorldViewProjMatrix);
    Out.ScreenPos = Out.Pos;
    Out.ZCalcTex = mul(Pos, LightWorldViewProjMatrix);
    Out.Tex = Tex;
    Out.SubTex = Tex1;
    Out.Normal = normalize(mul(Normal, (float3x3)WorldMatrix));
    Out.Eye = CameraPosition - mul(Pos, WorldMatrix).xyz;
    float2 seen = mul(Out.Normal, (float3x3)ViewMatrix).xy;
    Out.SpTex = seen * float2(0.5, -0.5) + 0.5;
    return Out;
}

// 光から見て、手前に物があるほど 0（影）、無ければ 1。
float ShadowTerm(float4 z) {
    z /= z.w;
    float2 at = float2(1.0 + z.x, 1.0 - z.y) * 0.5;
    float behind = max(z.z - tex2D(ShadowBufSampler, at).r, 0.0);
    float gain = parthf ? SHADOW_GAIN_MODE2 * at.y : SHADOW_GAIN_MODE1;
)FX"
    R"FX(    float open = 1.0 - saturate(behind * gain - 0.3);
    return any(saturate(at) != at) ? 1.0 : open;
}

// 影のふちの帯: x（0 影〜1 光）が peak の所でいちばん強く、0 と 1 で消える。
float LookEdgeBand(float x, float peak) {
    float t = x < peak ? x / peak : (1.0 - x) / (1.0 - peak);
    return smoothstep(0.0, 1.0, saturate(t));
}

// 面の傾き: 画像の中の場所（at）が 1 動くと、奥行き（z）がどれだけ変わるか。画面の隣の画素との差から出す。
// まわりの点を読むとき、この分だけ比べる奥行きを直す（直さないと、傾いた面・へこんだ所で、まだらになる）。
float2 LookSlope(float2 at, float z) {
    float2 ax = ddx(at), ay = ddy(at);
    float zx = ddx(z), zy = ddy(z);
    float det = ax.x * ay.y - ax.y * ay.x;
    float2 slope = float2(zx * ay.y - ax.y * zy, ax.x * zy - ay.x * zx);
    return abs(det) > 1e-14 ? slope / det : float2(0.0, 0.0);
}

// 落ち影を、決まった広さ（reach）でぼかして読む。影のふちに色を付けるときの、ふちの場所に使う。
static const float2 LookWideSpots[24] = {
    float2(0.144, 0.000), float2(-0.184, 0.169), float2(0.028, -0.322), float2(0.232, 0.303),
    float2(-0.426, -0.075), float2(0.404, -0.257), float2(-0.135, 0.503), float2(-0.258, -0.496),
    float2(0.559, 0.204), float2(-0.582, 0.240), float2(0.280, -0.599), float2(0.207, 0.660),
    float2(-0.624, -0.362), float2(0.733, -0.161), float2(-0.447, 0.636), float2(-0.103, -0.797),
    float2(0.634, 0.534), float2(-0.853, 0.035), float2(0.622, -0.619), float2(-0.042, 0.900),
    float2(-0.592, -0.710), float2(0.938, 0.126), float2(-0.795, 0.553), float2(0.217, -0.965) };

float ShadowWide(float4 z, float reach, float2 slope) {
    z /= z.w;
    float2 at = float2(1.0 + z.x, 1.0 - z.y) * 0.5;
    float gain = parthf ? SHADOW_GAIN_MODE2 * at.y : SHADOW_GAIN_MODE1;
    float open = 0.0;
    for (int i = 0; i < 24; i++) {
        float2 off = LookWideSpots[i] * reach;
        float mine = z.z + clamp(dot(off, slope), -0.004, 0.004); // その場所での、自分の奥行き
        open += 1.0 - saturate(max(mine - tex2D(ShadowBufSampler, at + off).r, 0.0) * gain - 0.3);
    }
    return any(saturate(at) != at) ? 1.0 : open / 24.0;
}

// 自前の輪郭線: 法線の向きに膨らませて、裏側の面だけを描く。太さはカメラからの距離に比例。
struct EDGE_OUTPUT {
    float4 Pos : POSITION;
    float2 Tex : TEXCOORD0;
};

EDGE_OUTPUT OwnEdgeVS(float4 Pos : POSITION, float3 Normal : NORMAL, float2 Tex : TEXCOORD0,
                      uniform float width) {
    EDGE_OUTPUT Out = (EDGE_OUTPUT)0;
    float3 at = mul(Pos, WorldMatrix).xyz;
    float3 out_dir = normalize(mul(Normal, (float3x3)WorldMatrix));
    at += out_dir * (width * 0.0004 * distance(at, CameraPosition));
    Out.Pos = mul(float4(at, 1.0), ViewProjMatrix);
    Out.Tex = Tex;
    return Out;
}
)FX";

const char kGroupValues[] =
    R"FX(// ---- @TITLE@ ----
static const float @G@_ShadePos = @shade_pos@;        // 明暗の境目の位置（0〜1）
static const float @G@_ShadeSoft = @shade_soft@;       // 境目のやわらかさ
static const float @G@_ShadowStrength = @shadow_strength@;  // 影の濃さ
static const float3 @G@_ShadowColor = @shadow_color@;  // 影に掛ける色
static const float @G@_ShadowSelf = @shadow_self@;      // 影に元の色をもう一度掛ける強さ
static const float @G@_ToonMix = @toon_mix@;         // 材質のトゥーンの色を影に掛ける強さ
static const float @G@_SssStrength = @sss_strength@;     // 影の縁の色の強さ
static const float3 @G@_SssColor = @sss_color@;  // 影の縁に掛ける色
static const float @G@_SssWidth = @sss_width@;        // 影の縁の幅
static const float @G@_SssVivid = @sss_vivid@;        // 元の色の彩度を上げる割合
static const float @G@_SssBleed = @sss_bleed@;        // 影の中へにじむ割合
static const float @G@_SelfShadow = @selfshadow@;      // セルフシャドウの濃さ
static const float @G@_SpecScale = @spec_scale@;       // スペキュラの倍率
static const float @G@_SpecPower = @spec_power@;       // スペキュラの鋭さの倍率
static const float3 @G@_SpecOwn = @spec_color@;      // 自分で決めたスペキュラの色（使うときだけ）
static const float @G@_SpecToon = @spec_toon@;        // スペキュラをくっきりさせる
static const float @G@_SphereScale = @sphere_scale@;     // スフィアの倍率
static const float3 @G@_RimColor = @rim_color@;
static const float @G@_RimStrength = @rim_strength@;
static const float @G@_RimWidth = @rim_width@;
static const float @G@_Fill = @fill_strength@;            // 視線の向きのフィルライト
static const float @G@_EdgeWidth = @edge_width@;
static const float3 @G@_EdgeColor = @edge_color@;
static const float @G@_EdgeTrace = @edge_trace@;       // 輪郭線に材質の色を混ぜる
static const float @G@_NormalFollow = @normal_follow@;    // 法線を光の向きへ寄せる
)FX";

const char kTexture[] =
    R"FX(texture @G@_@KIND@Texture < string ResourceName = "@FILE@";@MIPS@ >;
sampler @G@_@KIND@Sampler = sampler_state {
    texture = <@G@_@KIND@Texture>;
    MINFILTER = LINEAR; MAGFILTER = LINEAR; MIPFILTER = @MIP@;
    ADDRESSU = @ADDRESS@; ADDRESSV = @ADDRESS@;
};
)FX";

const char kGroupPs[] =
    R"FX(float4 @G@_PS(VS_OUTPUT IN, uniform bool selfShadow) : COLOR0 {
@HIDE@    float3 L = normalize(-LightDirection);
    float3 N = normalize(IN.Normal);
    float3 V = normalize(IN.Eye);
    float3 P = CameraPosition - IN.Eye;
    float2 uv = IN.Tex;
@M_UV@@MASKS@@M_NORMAL@    N = normalize(lerp(N, L, @G@_NormalFollow));
    float toward = saturate(dot(N, V));
    float2 seenN = mul(N, (float3x3)ViewMatrix).xy;

    // 影の無いところの色: 材質の色 × テクスチャ × スフィア。
    float4 albedo = float4(BaseColor, MaterialDiffuse.a);
    float4 texColor = tex2D(ObjTexSampler, uv);
    if (use_texture)
        albedo *= texColor;
    float4 sphere = tex2D(ObjSphereSampler, use_subtexture ? IN.SubTex : IN.SpTex);
    if (use_subtexture) {
        albedo *= sphere;
    } else if (use_spheremap) {
        if (spadd)
            albedo.rgb += sphere.rgb * @G@_SphereScale;
        else
            albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), sphere.rgb, saturate(@G@_SphereScale));
    }

@M_ALBEDO@    // 明暗: 光の向きと法線から 0（影）〜1（光）。
    float facing = dot(N, L) * 0.5 + 0.5;
    float sdfAmount = 0.0; // SDF が明暗を決めている割合（顔の SDF 影が書く）
@M_FACING@    float softAt = @G@_ShadeSoft; // 境目のやわらかさ
    float edgeAt = 0.0;
    float edgeCut = 1.0; // 影の縁の色を残す割合（「縁の途切れ」が書き換える）
@M_SOFT@@LIT@
    float litRaw = lit; // 描いた影などを重ねる前の明暗
@M_LITMASK@    float open = 1.0; // 落ち影の外なら 1
    float openWide = 1.0; // 落ち影を、影の縁の幅でぼかして読んだもの
    if (selfShadow)
@OPEN@@M_CAST@@OPEN_WIDE@    float litOwn = lit; // 面の向きで決まる明暗（落ち影を重ねる前）
    float fakeLit = 1.0, fakeWide = 1.0, fakeAmount = 0.0; // 落とす影: 光の当たる割合、縁の幅でぼかしたもの、濃さ
    lit = min(lit, open);
@FAKE@
    // 影の色。
    float3 tint = lerp(@G@_ShadowColor, @G@_ShadowColor * albedo.rgb, @G@_ShadowSelf);
    if (use_toon)
        tint *= lerp(float3(1.0, 1.0, 1.0), MaterialToon, @G@_ToonMix);
@DARK@
@M_DARK@@EXCELLENT@    float3 color = lerp(dark, albedo.rgb, lit);
@M_LIT@@SSS@
    // フィルライト: カメラを向いた影の面を少し持ち上げる。
    color += albedo.rgb * (@G@_Fill * toward * toward * (1.0 - lit));

    // スペキュラ。
    float3 specColor = @SPEC_COLOR@;
    float specPower = @SPEC_POWER@;
    float shine = pow(max(dot(N, normalize(L + V)), 0.0), max(specPower * @G@_SpecPower, 0.01));
    shine = lerp(shine, smoothstep(0.45, 0.55, shine), @G@_SpecToon);
    // 顔の SDF 影が明暗を決める所では、影の側のハイライトを消す（SDF の割合の分だけ。SDF の無いグループは今までどおり）。
    color += specColor * (shine * @G@_SpecScale * lerp(1.0, lit, sdfAmount));
@M_GLOSS@
    // リムライト: 輪郭に近いところを光らせる（影の側は半分）。
    float rim = smoothstep(1.0 - @G@_RimWidth, 1.0, 1.0 - toward);
    color += @G@_RimColor * (rim * @G@_RimStrength * (0.5 + 0.5 * lit));

@THROUGH@    return float4(color, albedo.a);
}
)FX";

const char kLitNumber[] =
    R"FX(    float lit = saturate((facing - @G@_ShadePos) / (softAt + 0.001) + 0.5);
    lit = lit * lit * (3.0 - 2.0 * lit);)FX";

const char kLitHint[] =
    R"FX(    float lit = tex2D(@G@_HintSampler, float2(saturate(facing), 0.5)).r;)FX";

const char kEdgeNumber[] =
    R"FX(    float sssEdge = @G@_ShadePos, sssSoft = softAt, sssFloor = 0.0, sssTop = 1.0;
)FX";

const char kEdgeHint[] =
    R"FX(    // ヒント画像の、明るさが変わる所を探す（暗い端と明るい端の中ほど）。
    float sssLow = tex2Dlod(@G@_HintSampler, float4(0.0, 0.5, 0.0, 0.0)).r;
    float sssRise = tex2Dlod(@G@_HintSampler, float4(1.0, 0.5, 0.0, 0.0)).r - sssLow;
    float sssEdge = 0.0;
    float sssStep = 0.5;
    for (int sssI = 0; sssI < 9; sssI++) {
        sssEdge += tex2Dlod(@G@_HintSampler, float4(sssEdge + sssStep, 0.5, 0.0, 0.0)).r < sssLow + sssRise * 0.55 ? sssStep : 0.0;
        sssStep *= 0.5;
    }
    float sssSlope = tex2Dlod(@G@_HintSampler, float4(sssEdge + 0.03, 0.5, 0.0, 0.0)).r - tex2Dlod(@G@_HintSampler, float4(sssEdge - 0.03, 0.5, 0.0, 0.0)).r;
    float sssSoft = clamp(0.09 * sssRise / max(sssSlope, 0.001) - 0.07, 0.02, 1.0);
    // 境目のすぐ下の段の明るさ（段のあるヒント画像では、影の色はここまで）。
    float sssFloor = tex2Dlod(@G@_HintSampler, float4(max(sssEdge - sssSoft * 0.5, 0.0), 0.5, 0.0, 0.0)).r;
    float sssTop = sssLow + sssRise;
)FX";

const char kDarkNumber[] =
    R"FX(    float3 dark = albedo.rgb * lerp(float3(1.0, 1.0, 1.0), tint, @G@_ShadowStrength);)FX";

const char kDarkTexture[] =
    R"FX(    float3 drawn = tex2D(@G@_ShadowSampler, uv).rgb * BaseColor;
    float3 dark = lerp(albedo.rgb, drawn * tint, @G@_ShadowStrength);)FX";

const char kSssMix[] =
    R"FX(    // 影の縁の色: 影の縁（影の側）に、彩度の高い色の線を置く（表面下散乱・白飛び）。光の側には出さない。
    // 「影の中へにじむ」を上げると、線が影の内側へ向かって、なだらかに広がる。
    // 面の向きの影・落ち影・落とす影を合わせた影の、縁からの深さ（0 縁〜1 届く端）で決める。
    // ほかの影の中に隠れた縁には出さない（いちばん深いものを取る）。
    // sssEdge は明暗の境目の場所、sssSoft は境目のやわらかさ。
@EDGE@    float sssReach = @G@_SssWidth * (1.0 + 14.0 * @G@_SssBleed);
    // ぼかした境目では、境目のまん中をいちばん濃くして、両側へなだらかに消す（sssBlur はくっきりした影では 0）。
    float sssBlur = max(sssSoft - 0.03, 0.0);
    // 途切れは細い線だけに効かせる（広くにじむ縁を途切れさせると、まだら模様になる）。
    float sssThin = saturate(0.08 / (sssReach + sssBlur));
    edgeCut = lerp(1.0, edgeCut, sssThin * sssThin);
    // にじみが影の奥より先まで届くと、影の全体が同じ色になるので、影の深さまでにする。
    float sssOwnReach = min(sssReach, max(sssEdge, 0.05));
    float sssSpan = sssOwnReach * lerp(0.35, 1.0, edgeCut) + sssBlur * 0.5;
    float sssOwn = saturate((sssEdge - facing + (sssSoft - sssBlur) * 0.5) / sssSpan);
    float sssCast = saturate(1.0 - 2.0 * openWide) * step(0.001, @G@_SelfShadow);
    float sssFake = saturate(1.0 - 2.0 * fakeWide) * step(0.001, fakeAmount);
    // にじみ 0 なら、幅いっぱいまで同じ濃さの線。上げると、縁がいちばん濃く、そこからすぐ薄れていく
    //（同じ濃さの所を残すと、内側に帯の端が見える）。
    float sssSolid = 0.9 * pow(1.0 - @G@_SssBleed, 4.0) / (1.0 + 14.0 * @G@_SssBleed) * (sssReach / (sssReach + sssBlur));
    // 影のまん中より暗い所では、色をそのまま出す（影の濃さを下げた落ち影では、その分だけ薄くする）。
    // ぼかした境目は、明るい色、縁の色、影の色の順に、なめらかにつながるように混ぜる。
    float sssLitOwn = saturate((max(litRaw, litOwn) - sssFloor) / max(sssTop - sssFloor, 0.05));
    float sssDarkOwn = saturate(1.5 - 1.5 * sssLitOwn);
    sssDarkOwn *= sssDarkOwn * (3.0 - 2.0 * sssDarkOwn);
    // 落ち影・落とす影の縁にも付けるか（「落ち影・落とす影にも付ける」。細い前髪の影では、両側の縁の線で影が 2 重に見えるので、下げられる）。
    float sssDark = max(sssDarkOwn, min(@G@_SelfShadow, (1.0 + @cast_soft@) * (1.0 - open)) * @sss_cast@);
    sssDark = max(sssDark, fakeAmount * saturate(2.0 - 2.0 * fakeLit) * @sss_cast@);
    float3 sssFade = 1.0 - saturate((float3(sssOwn, sssCast, sssFake) - sssSolid) / (1.0 - sssSolid));
    sssFade = lerp(sssFade * sqrt(sssFade), sssFade * sssFade * (3.0 - 2.0 * sssFade), sssBlur / (sssReach + sssBlur));
    float sssGlow = min(max(sssFade.x, smoothstep(0.0, 1.0, saturate(3.0 * sssLitOwn))), min(sssFade.y, sssFade.z));
    float sssPaint = edgeAt * (1.0 - lit);
    float sssBand = max(sssGlow * sssDark, sssPaint);
    float3 sssUnder = max(color - (albedo.rgb - dark) * (max(min(lit, max(litRaw, litOwn)) - sssFloor, 0.0) * sssDarkOwn), min(color, dark));
    float sssGray = dot(albedo.rgb, float3(0.299, 0.587, 0.114));
    float3 sssVivid = saturate(sssGray + (albedo.rgb - sssGray) * 2.2);
    color = lerp(color, lerp(sssUnder, lerp(albedo.rgb * @G@_SssColor, sssVivid, @G@_SssVivid), sssBand), @G@_SssStrength * edgeCut);
)FX";

const char kGroupEdgePs[] =
    R"FX(float4 @G@_EdgePS(EDGE_OUTPUT IN) : COLOR0 {
    float4 texColor = tex2D(ObjTexSampler, IN.Tex);
    float3 traced = BaseColor * 0.5;
    float alpha = MaterialDiffuse.a;
    if (use_texture) {
        traced *= texColor.rgb;
        alpha *= texColor.a; // 抜きのある材質では、抜いた所に線を出さない
    }
    return float4(lerp(@G@_EdgeColor, traced, @G@_EdgeTrace), alpha);
}
)FX";

const char kTechnique[] =
    R"FX(technique @G@_Main@SS@ < string MMDPass = "@PASS@";@SUBSET@ > {
@PASSES@}
)FX";

const char kMainPass[] =
    R"FX(    pass DrawObject {
@STATE@        VertexShader = compile vs_3_0 MainVS();
        PixelShader = compile ps_3_0 @G@_PS(@SSFLAG@);
    }
)FX";

const char kEdgePass[] =
    R"FX(    pass DrawOwnEdge {
        CullMode = CW;
        VertexShader = compile vs_3_0 OwnEdgeVS(@G@_EdgeWidth);
        PixelShader = compile ps_3_0 @G@_EdgePS();
    }
)FX";

const char kEdgeOff[] =
    R"FX(technique @G@_NoEdge < string MMDPass = "edge";@SUBSET@ > { }
)FX";

const char kHideOff[] =
    R"FX(technique @G@_NoEdge < string MMDPass = "edge";@SUBSET@ > { }
technique @G@_NoShadow < string MMDPass = "shadow";@SUBSET@ > { }
technique @G@_NoZplot < string MMDPass = "zplot";@SUBSET@ > { }
)FX";

const char kFooter[] =
    R"FX(// ---- 残りの描き方は MMD の標準と同じ ----
float4 PlainVS(float4 Pos : POSITION) : POSITION {
    return mul(Pos, WorldViewProjMatrix);
}
float4 EdgePS() : COLOR0 {
    return EdgeColor;
}
float4 GroundShadowPS() : COLOR0 {
    return GroundShadowColor;
}
technique EdgeTec < string MMDPass = "edge"; > {
    pass DrawEdge {
        VertexShader = compile vs_3_0 PlainVS();
        PixelShader = compile ps_3_0 EdgePS();
    }
}
technique ShadowTec < string MMDPass = "shadow"; > {
    pass DrawShadow {
        VertexShader = compile vs_3_0 PlainVS();
        PixelShader = compile ps_3_0 GroundShadowPS();
    }
}

struct Z_OUTPUT {
    float4 Pos : POSITION;
    float4 Depth : TEXCOORD0;
};
Z_OUTPUT ZplotVS(float4 Pos : POSITION) {
    Z_OUTPUT Out = (Z_OUTPUT)0;
    Out.Pos = mul(Pos, LightWorldViewProjMatrix);
    Out.Depth = Out.Pos;
    return Out;
}
float4 ZplotPS(float4 Depth : TEXCOORD0) : COLOR0 {
    return float4(Depth.z / Depth.w, 0.0, 0.0, 1.0);
}
technique ZplotTec < string MMDPass = "zplot"; > {
    pass ZValuePlot {
        AlphaBlendEnable = FALSE;
        VertexShader = compile vs_3_0 ZplotVS();
        PixelShader = compile ps_3_0 ZplotPS();
    }
}
)FX";

const char kExcellent[] =
    R"FX(// ---- ExcellentShadow を読み込んでいるときは、その影を使う（無ければ MMD のセルフシャドウ）----
shared texture2D ScreenShadowMapProcessed : RENDERCOLORTARGET <
    float2 ViewPortRatio = { 1.0, 1.0 };
    int MipLevels = 1;
    string Format = "D3DFMT_R16F";
>;
sampler ExShadowSampler = sampler_state {
    texture = <ScreenShadowMapProcessed>;
    MINFILTER = LINEAR; MAGFILTER = LINEAR; MIPFILTER = NONE;
    ADDRESSU = CLAMP; ADDRESSV = CLAMP;
};
shared texture2D ExShadowSSAOMapOut : RENDERCOLORTARGET <
    float2 ViewPortRatio = { 1.0, 1.0 };
    int MipLevels = 1;
    string Format = "R16F";
>;
sampler ExShadowAoSampler = sampler_state {
    texture = <ExShadowSSAOMapOut>;
    MINFILTER = LINEAR; MAGFILTER = LINEAR; MIPFILTER = NONE;
    ADDRESSU = CLAMP; ADDRESSV = CLAMP;
};
bool Exist_ExcellentShadow : CONTROLOBJECT < string name = "ExcellentShadow.x"; >;
bool Exist_ExShadowSSAO : CONTROLOBJECT < string name = "ExShadowSSAO.x"; >;
float ExShadowTr : CONTROLOBJECT < string name = "ExcellentShadow.x"; string item = "Tr"; >;
float2 ExShadowViewport : VIEWPORTPIXELSIZE;

// 画面の中の、自分の場所。
float2 ExShadowAt(float4 screen) {
    return screen.xy / screen.w * float2(0.5, -0.5) + 0.5 + 0.5 / ExShadowViewport;
}
// 影の外なら 1。画像には、落ち影と一緒に「面の向きの影」（N・L × 3）も入っている。
// ownSide が 1（SDF で面の影を自分で決める顔）なら、その分を引いて落ち影だけにする。
float ExShadowTerm(VS_OUTPUT IN, float3 L, float ownSide) {
    float seen = tex2Dlod(ExShadowSampler, float4(ExShadowAt(IN.ScreenPos), 0.0, 0.0)).r;
    float side = use_toon ? saturate(dot(IN.Normal, L) * 3.0) : 1.0;
    return saturate(seen + (1.0 - side) * ownSide);
}
// ExShadowSSAO の陰（0 なし）。
float ExShadowAo(float4 screen) {
    return Exist_ExShadowSSAO ? tex2Dlod(ExShadowAoSampler, float4(ExShadowAt(screen), 0.0, 0.0)).r : 0.0;
}
)FX";

const char kOpenMmd[] =
    R"FX(        open = lerp(1.0, ShadowTerm(IN.ZCalcTex), @G@_SelfShadow);
)FX";

const char kOpenExcellent[] =
    R"FX(        open = lerp(1.0, Exist_ExcellentShadow ? ExShadowTerm(IN, L, @OWN@) : ShadowTerm(IN.ZCalcTex), @G@_SelfShadow);
)FX";

const char kShadeExcellent[] =
    R"FX(    if (selfShadow && Exist_ExcellentShadow) {
        dark *= 1.0 - (1.0 - ExShadowTr) * (use_toon ? 0.2 : 1.0);
@AO@    }
)FX";

const char kAoExcellent[] =
    R"FX(        float exAo = ExShadowAo(IN.ScreenPos);
        float3 exDeep = max(dark - (albedo.rgb - dark + 0.3) * (exAo * 0.2), 0.0);
        albedo.rgb = lerp(albedo.rgb, dark, saturate(exAo * 0.4));
        dark = exDeep;
)FX";

const char kThroughTarget[] =
    R"FX(// ---- 髪ごしに眉・目を見せる（マスクは @MASK@ が描く）----
texture ThroughRT : OFFSCREENRENDERTARGET <
    string Description = "Eyes and brows seen through hair";
    float2 ViewPortRatio = { 1.0, 1.0 };
    float4 ClearColor = { 0.0, 0.0, 0.0, 0.0 };
    float ClearDepth = 1.0;
    bool AntiAlias = true;
    string Format = "D3DFMT_A8R8G8B8";
    string DefaultEffect =
        "self = @MASK@;"
        "* = hide;";
>;
sampler ThroughSampler = sampler_state {
    texture = <ThroughRT>;
    MINFILTER = LINEAR; MAGFILTER = LINEAR; MIPFILTER = NONE;
    ADDRESSU = CLAMP; ADDRESSV = CLAMP;
};
float2 ViewportSize : VIEWPORTPIXELSIZE;
static const float @G@_Through = @through_hair@;      // 眉・目を透かす強さ
)FX";

const char kThroughMix[] =
    R"FX(    // 眉・目のマスクを混ぜる（マスクの色はアルファを掛けてある）。
    float2 seenAt = IN.ScreenPos.xy / IN.ScreenPos.w * float2(0.5, -0.5) + 0.5 + 0.5 / ViewportSize;
    float4 seen = tex2D(ThroughSampler, seenAt);
    color = saturate(color) * (1.0 - seen.a * @G@_Through) + seen.rgb * @G@_Through;
)FX";

const char kMaskShownPs[] =
    R"FX(float4 @G@_ShownPS(VS_OUTPUT IN, uniform bool selfShadow) : COLOR0 {
    float4 color = saturate(@G@_PS(IN, selfShadow));
    clip(color.a - 0.02);
    return float4(color.rgb * color.a, color.a); // アルファを掛けて重ねる
}
)FX";

const char kMaskShownPass[] =
    R"FX(    pass DrawShown {
        // 表の面だけ（後ろから見たときに、頭の向こうの目を描かないように）。
        CullMode = CCW;
        AlphaBlendEnable = TRUE; SrcBlend = ONE; DestBlend = INVSRCALPHA;
        VertexShader = compile vs_3_0 MainVS();
        PixelShader = compile ps_3_0 @G@_ShownPS(@SSFLAG@);
    }
)FX";

const char kMaskOccluder[] =
    R"FX(// 隠すだけの材質: 手前に来た所のマスクを消す。抜きのある所は隠さない。
float4 OccluderPS(VS_OUTPUT IN) : COLOR0 {
    float alpha = MaterialDiffuse.a;
    float4 texColor = tex2D(ObjTexSampler, IN.Tex);
    if (use_texture)
        alpha *= texColor.a;
    clip(alpha - 0.3);
    return float4(0.0, 0.0, 0.0, 0.0);
}
)FX";

const char kMaskOccluderPass[] =
    R"FX(    pass DrawOccluder {
        AlphaBlendEnable = FALSE; AlphaTestEnable = FALSE; // アルファテストが入ったままだと、0 を書けない
        VertexShader = compile vs_3_0 MainVS();
        PixelShader = compile ps_3_0 OccluderPS();
    }
)FX";

const char kMaskFooter[] =
    R"FX(// 輪郭線・地面の影・セルフシャドウ用の奥行きは、マスクには描かない。
technique EdgeTec < string MMDPass = "edge"; > { }
technique ShadowTec < string MMDPass = "shadow"; > { }
technique ZplotTec < string MMDPass = "zplot"; > { }
)FX";

const char kFakeTarget[] =
    R"FX(// ---- 落とす影（影を落とす側の形は @MASK@ が描く）----
// 影の画像は、顔の正面から見た絵（頭のボーンのまわり ±FAKE_RANGE。カメラには関係しない）。
#define FAKE_RANGE @FAKE_RANGE@
#define FAKE_SIZE @FAKE_SIZE@
texture FakeRT : OFFSCREENRENDERTARGET <
    string Description = "Dropped shadow seen from the front of the face";
    int Width = FAKE_SIZE;
    int Height = FAKE_SIZE;
    float4 ClearColor = { 1.0, 1.0, 1.0, 1.0 };
    float ClearDepth = 1.0;
    bool AntiAlias = false;
    string Format = "D3DFMT_R32F";
    string DefaultEffect =
        "self = @MASK@;"
        "* = hide;";
>;
sampler FakeSampler = sampler_state {
    texture = <FakeRT>;
    MINFILTER = POINT; MAGFILTER = POINT; MIPFILTER = NONE;
    ADDRESSU = CLAMP; ADDRESSV = CLAMP;
};
// 頭のボーンから、顔の前・上・キャラの右（MMD のモデルは -Z を向いている）。
float4x4 FakeHead : CONTROLOBJECT < string name = "(self)"; string item = "@fake_bone@"; >;
static bool FakeFound = dot(FakeHead[2].xyz, FakeHead[2].xyz) > 0.1;
static float3 FakeFront = FakeFound ? -normalize(FakeHead[2].xyz) : float3(0.0, 0.0, -1.0);
static float3 FakeUp = FakeFound ? normalize(FakeHead[1].xyz) : float3(0.0, 1.0, 0.0);
static float3 FakeRight = FakeFound ? -normalize(FakeHead[0].xyz) : float3(-1.0, 0.0, 0.0);
static float3 FakeCenter = FakeFound ? FakeHead[3].xyz : float3(0.0, 0.0, 0.0);
// ずらした物が、自分（奥行き mine）より手前にあるか。隣の 4 画素をならして読む（縁のぎざぎざを減らす）。
float FakeHit(float2 at, float mine) {
    float2 spot = at * FAKE_SIZE - 0.5;
    float2 cell = floor(spot);
    float2 f = spot - cell;
    float2 low = (cell + 0.5) / FAKE_SIZE;
    float one = 1.0 / FAKE_SIZE;
    float a = tex2Dlod(FakeSampler, float4(low, 0.0, 0.0)).r < mine ? 1.0 : 0.0;
    float b = tex2Dlod(FakeSampler, float4(low + float2(one, 0.0), 0.0, 0.0)).r < mine ? 1.0 : 0.0;
    float c = tex2Dlod(FakeSampler, float4(low + float2(0.0, one), 0.0, 0.0)).r < mine ? 1.0 : 0.0;
    float d = tex2Dlod(FakeSampler, float4(low + float2(one, one), 0.0, 0.0)).r < mine ? 1.0 : 0.0;
    return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
}

// ずらした物が、自分より手前にある割合（0〜1）。まん中と、まわりの 12 点を見る（reach が 0 ならくっきり）。
// slope は面の傾き。まわりの点では、その場所での自分の奥行きと比べる。
float FakeCover(float2 at, float mine, float2 reach, float2 slope) {
    static const float2 spots[12] = {
        float2(0.0, 0.35), float2(0.303, -0.175), float2(-0.303, -0.175), float2(0.6, 0.0), float2(0.185, 0.571),
        float2(-0.485, 0.353), float2(-0.485, -0.353), float2(0.185, -0.571), float2(0.707, 0.707),
        float2(-0.966, 0.259), float2(-0.259, -0.966), float2(0.966, -0.259) };
    float hit = FakeHit(at, mine);
    for (int i = 0; i < 12; i++) {
        float2 off = spots[i] * reach;
        hit += FakeHit(at + off, mine + dot(off, slope));
    }
    return hit / 13.0;
}

// 同じものを、広い幅で読む（影の縁の色の、ふちの場所に使う）。段が見えにくいよう、24 点を見る。
float FakeCoverWide(float2 at, float mine, float2 reach, float2 slope) {
    float hit = 0.0;
    for (int i = 0; i < 24; i++) {
        float2 off = LookWideSpots[i] * reach;
        hit += FakeHit(at + off, mine + dot(off, slope));
    }
    return hit / 24.0;
}
)FX";

const char kFakeValues[] =
    R"FX(static const float @G@_FakeStrength = @fake_strength@;  // 髪の落とす影の濃さ
static const float @G@_FakeSoft = @fake_soft@;      // ふちのぼかし
static const float @G@_FakeGap = @fake_gap@;       // これより手前にある物だけを影にする
static const float @G@_FakeFrontOnly = @fake_front@; // 顔の横を向いた面で影を消す量
)FX";

const char kFakeMix[] =
    R"FX(    {   // 落とす影: 顔の正面から見て、ずらした物が自分より決めた距離以上手前にあれば影。13 点を見て、ふちをなじませる。
        float3 fakeP = CameraPosition - IN.Eye - FakeCenter; // 頭のボーンから見た場所
        float2 fakeAt = float2(dot(fakeP, FakeRight), -dot(fakeP, FakeUp)) / (2.0 * FAKE_RANGE) + 0.5;
        float fakeMine = 0.5 - (dot(fakeP, FakeFront) + @G@_FakeGap) / (2.0 * FAKE_RANGE);
        // 顔の正面を向いていない面（後ろ頭など）には落とさない。画像の外にも落とさない。
        // 影は顔の正面から写すので、正面に対して寝た面では、形が奥行きの向きに引き伸ばされる。そこでは影を消す。
        float fakeFacing = smoothstep(lerp(-0.1, 0.45, @G@_FakeFrontOnly), lerp(0.2, 0.8, @G@_FakeFrontOnly), dot(normalize(IN.Normal), FakeFront));
        float2 fakeSlope = clamp(LookSlope(fakeAt, fakeMine), -4.0, 4.0); // 面の傾き（まわりの点を読むときに使う）
        if (any(saturate(fakeAt) != fakeAt))
            fakeFacing = 0.0;
        fakeAt += 0.5 / FAKE_SIZE;
        fakeLit = 1.0 - FakeCover(fakeAt, fakeMine, (@G@_FakeSoft * 24.0) / 2048.0, fakeSlope);
        fakeAmount = @G@_FakeStrength * fakeFacing;
@FAKE_WIDE@        lit = min(lit, 1.0 - (1.0 - fakeLit) * fakeAmount);
    }
)FX";

const char kFakeMask[] =
    R"FX(// ---- 落とす影: 影を落とす材質を、顔の正面から見た絵に、下・横へずらして描く ----
// カメラと照明は使わない。頭のボーンのまわり ±FAKE_RANGE を、顔の正面から平行に見る。値は、顔の前後の位置
//（0 がいちばん手前、1 がいちばん奥。何も無い所は 1）。ずらす前のものを書く。
#define FAKE_RANGE @FAKE_RANGE@
float4x4 FakeHead : CONTROLOBJECT < string name = "(self)"; string item = "@fake_bone@"; >;
static bool FakeFound = dot(FakeHead[2].xyz, FakeHead[2].xyz) > 0.1;
static float3 FakeFront = FakeFound ? -normalize(FakeHead[2].xyz) : float3(0.0, 0.0, -1.0);
static float3 FakeUp = FakeFound ? normalize(FakeHead[1].xyz) : float3(0.0, 1.0, 0.0);
static float3 FakeRight = FakeFound ? -normalize(FakeHead[0].xyz) : float3(-1.0, 0.0, 0.0);
static float3 FakeCenter = FakeFound ? FakeHead[3].xyz : float3(0.0, 0.0, 0.0);

struct FAKE_OUTPUT {
    float4 Pos : POSITION;
    float2 Tex : TEXCOORD0;
    float Depth : TEXCOORD1;
    float3 Normal : TEXCOORD2; // 照明を受ける影の板だけが使う（世界の向き・位置）
    float3 At : TEXCOORD3;
};

// shift は、ずらす量（x: 顔の横。正面から見て右が正、y: 顔の下）。
// part が負なら「引き伸ばす」: ずらす向きを向いた頂点だけを動かす。もとの形と、ずらした先の間が埋まるので、
// 生え際のように、もとの形のすぐ隣にも影がつながる。0〜1 なら、その割合だけ全体をずらす。
// near は、手前に置く長さ（見せない材質だけ。顔のすぐ前にある影の板が、受ける側の「手前とみなす距離」で消えないように）。
FAKE_OUTPUT FakeVS(float4 Pos : POSITION, float3 Normal : NORMAL, float2 Tex : TEXCOORD0, uniform float part,
                   uniform float2 shift, uniform float near) {
    FAKE_OUTPUT Out = (FAKE_OUTPUT)0;
    float3 at = mul(Pos, WorldMatrix).xyz - FakeCenter;
    float3 way = -FakeRight * shift.x - FakeUp * shift.y;
    float amount = part < 0.0 ? (dot(mul(Normal, (float3x3)WorldMatrix), way) > 0.0 ? 1.0 : 0.0) : part;
    Out.Depth = 0.5 - (dot(at, FakeFront) + near) / (2.0 * FAKE_RANGE);
    Out.Pos = float4((float2(dot(at, FakeRight), dot(at, FakeUp)) - shift * amount) / FAKE_RANGE, Out.Depth, 1.0);
    Out.Tex = Tex;
    Out.Normal = mul(Normal, (float3x3)WorldMatrix);
    Out.At = mul(Pos, WorldMatrix).xyz;
    return Out;
}

// 抜きのある所（アルファが limit より小さい所）は、影を落とさない。見せない材質（影の板）は薄いので、limit を小さくする。
// 見せない材質は、画像のアルファが shape より薄い所も落とさない（アルファで形を描いた板の、ぼけたふちを切る）。
float4 FakePS(FAKE_OUTPUT IN, uniform float limit, uniform float shape) : COLOR0 {
    float alpha = MaterialDiffuse.a;
    float4 texColor = tex2D(ObjTexSampler, IN.Tex);
    if (use_texture) {
        alpha *= texColor.a;
        clip(texColor.a - shape);
    }
    clip(alpha - limit);
    return float4(IN.Depth, 0.0, 0.0, 1.0);
}
)FX";

const char kFakePass[] =
    R"FX(    pass DrawFakeStretch {
        AlphaBlendEnable = FALSE; AlphaTestEnable = FALSE; CullMode = NONE;
        VertexShader = compile vs_3_0 FakeVS(-1.0, float2(@fake_x@, @fake_offset@), @fake_near@);
        PixelShader = compile ps_3_0 @fake_ps@(@fake_limit@, @fake_shape@);
    }
    pass DrawFakeFull {
        AlphaBlendEnable = FALSE; AlphaTestEnable = FALSE; CullMode = NONE;
        VertexShader = compile vs_3_0 FakeVS(1.0, float2(@fake_x@, @fake_offset@), @fake_near@);
        PixelShader = compile ps_3_0 @fake_ps@(@fake_limit@, @fake_shape@);
    }
    pass DrawFakeHalf {
        AlphaBlendEnable = FALSE; AlphaTestEnable = FALSE; CullMode = NONE;
        VertexShader = compile vs_3_0 FakeVS(0.5, float2(@fake_x@, @fake_offset@), @fake_near@);
        PixelShader = compile ps_3_0 @fake_ps@(@fake_limit@, @fake_shape@);
    }
)FX";

const char kFakeLight[] =
    R"FX(@SDF_TEXTURE@float4x4 @G@_PlateHead : CONTROLOBJECT < string name = "(self)"; string item = "@sdf_bone@"; >;
// 照明を受ける影の板: 板が、自分のグループの明暗（影の範囲と SDF）で光の当たる所は、影の形に入れない。
float4 @G@_FakeLightPS(FAKE_OUTPUT IN, uniform float limit, uniform float shape) : COLOR0 {
    bool found = dot(@G@_PlateHead[2].xyz, @G@_PlateHead[2].xyz) > 0.1;
    float3 front = found ? -normalize(@G@_PlateHead[2].xyz) : float3(0.0, 0.0, -1.0);
    float3 up = found ? normalize(@G@_PlateHead[1].xyz) : float3(0.0, 1.0, 0.0);
    float3 right = found ? -normalize(@G@_PlateHead[0].xyz) : float3(-1.0, 0.0, 0.0);
    float4 sdfH = @SDF_HERE@;
    float4 sdfT = @SDF_THERE@;
    clip(0.5 - lookPlateDark(normalize(IN.Normal), normalize(-LightDirection), IN.At, @HAS_SDF@, sdfH, sdfT, front, up, right,
                             @G@_PlateHead[3].xyz, float4(@sdf_mode@, @sdf_value@, @sdf_flip@, @sdf_side@),
                             float4(@sdf_offset@, @sdf_strength@, @sdf_blank@, @shade_pos@), float2(@fake_light_mode@, @fake_light_angle@)));
    return FakePS(IN, limit, shape);
}
)FX";

const char kOpenWide[] =
    R"FX(    float2 openAt = float2(1.0 + IN.ZCalcTex.x / IN.ZCalcTex.w, 1.0 - IN.ZCalcTex.y / IN.ZCalcTex.w) * 0.5;
    float2 openSlope = LookSlope(openAt, IN.ZCalcTex.z / IN.ZCalcTex.w);
    if (selfShadow@NOT_EXCELLENT@)
        openWide = ShadowWide(IN.ZCalcTex, 0.02 * @G@_SssWidth * (1.0 + 14.0 * @G@_SssBleed) + 0.003 * @cast_soft@, openSlope);
)FX";

const char kFakeWide[] =
    R"FX(        fakeWide = 1.0 - FakeCoverWide(fakeAt, fakeMine, (@G@_FakeSoft * 24.0 + @G@_SssWidth * 120.0 * (1.0 + 14.0 * @G@_SssBleed)) / 2048.0, fakeSlope);
)FX";

const char kFxLibrary[] =
    R"FX(float LookTime : TIME < bool SyncInEditMode = true; >;
// ---- 質感の部品（Blender アドオンの fx_surface.py と同じ式）----
// 整数の計算だけで作る（sin を使うと、D3D9 と D3D12 で精度が違って別の模様になる）。p は 0.1 きざみ。
float lookMod289(float x) {
    return x - floor((x + 0.5) / 289.0) * 289.0;
}
float lookMix289(float x) {
    return lookMod289((34.0 * x + 1.0) * x);
}
float lookHash(float2 p) {
    float x = lookMod289(floor(p.x * 10.0 + 0.5));
    float y = lookMod289(floor(p.y * 10.0 + 0.5));
    return lookMix289(lookMod289(lookMix289(lookMod289(lookMix289(x) + y)) + x)) / 289.0;
}
// 0〜1 のなめらかな雑音（1 方向）。
float lookNoise(float x) {
    float cell = floor(x);
    float f = x - cell;
    return lerp(lookHash(float2(cell, 7.3)), lookHash(float2(cell + 1.0, 7.3)), f * f * (3.0 - 2.0 * f));
}
// 0〜1 のなめらかな雑音（2 方向）。
float lookNoise2(float2 p) {
    float2 cell = floor(p);
    float2 f = p - cell;
    f = f * f * (float2(3.0, 3.0) - 2.0 * f);
    float low = lerp(lookHash(cell), lookHash(cell + float2(1.0, 0.0)), f.x);
    float high = lerp(lookHash(cell + float2(0.0, 1.0)), lookHash(cell + float2(1.0, 1.0)), f.x);
    return lerp(low, high, f.y);
}
// 色相（1 で 1 周）と彩度を変える。
float3 lookHue(float3 c, float hue, float sat) {
    float angle = hue * 6.2831853;
    float3 k = float3(0.57735, 0.57735, 0.57735);
    float3 turned = c * cos(angle) + cross(k, c) * sin(angle) + k * (dot(k, c) * (1.0 - cos(angle)));
    float gray = dot(turned, float3(0.299, 0.587, 0.114));
    return saturate(lerp(float3(gray, gray, gray), turned, sat));
}
// 画像の横（u の増える向き）と縦（v の増える向き）が、表面のどちらを向くか。
float3 lookTangent(float3 N, float3 P, float2 uv, float alongV) {
    float3 dp1 = ddx(P);
    float3 dp2 = ddy(P);
    float2 d1 = ddx(uv);
    float2 d2 = ddy(uv);
    float side = dot(N, cross(dp1, dp2)) < 0.0 ? -1.0 : 1.0;
    float3 a = cross(dp2, N);
    float3 b = cross(N, dp1);
    float3 t = alongV > 0.5 ? a * d1.y + b * d2.y : a * d1.x + b * d2.x;
    return t * (side / sqrt(dot(t, t) + 0.000000000001));
}
// 接線の向きの凹凸 m（x 右、y 上、z 手前）で、法線を曲げる。
float3 lookBend(float3 N, float3 P, float2 uv, float3 m) {
    float3 t = lookTangent(N, P, uv, 0.0);
    float3 b = lookTangent(N, P, uv, 1.0);
    return normalize(t * m.x - b * m.y + N * m.z);
}
// 丸いハイライト（GGX）。rough が小さいほど鋭い。
// 画像の、決めた色を読む（0 R、1 G、2 B、3 A）。
float lookPick(float4 image, float channel) {
    return channel > 2.5 ? image.a : (channel > 1.5 ? image.b : (channel > 0.5 ? image.g : image.r));
}
// 粗さのマップから、粗さを出す。invert: 滑らかさの画像なら 1。scale: 「粗さ」のつまみ（倍率）。
float lookRough(float4 image, float channel, float invert, float scale) {
    float v = lookPick(image, channel);
    if (invert > 0.5)
        v = 1.0 - v;
    return clamp(v * scale, 0.05, 1.0);
}
float lookGgx(float3 N, float3 L, float3 V, float rough) {
    float3 H = normalize(L + V);
    float nh = saturate(dot(N, H));
    float lh = saturate(dot(L, H));
    float a = rough * rough;
    float d = nh * nh * (a * a - 1.0) + 1.0001;
    return min(a * a / (d * d * max(0.1, lh * lh) * (a * 4.0 + 2.0)), 24.0);
}
// 帯のつや（異方性）。T は毛や糸の流れ。shift で帯の位置をずらす。
float lookBand(float3 N, float3 V, float3 T, float3 from, float shift, float width) {
    float3 t = normalize(T + N * shift);
    float d = dot(t, normalize(V + from));
    float s = sqrt(saturate(1.0 - d * d));
    return pow(s, 6.0 / (width * width * 0.9 + 0.004)) * smoothstep(-1.0, 0.0, d);
}
// まわりの映り込み（空と地面の 2 色と、地平の明るい帯）。
)FX"
    R"FX(float3 lookEnv(float3 R, float rough, float3 sky, float3 ground) {
    float soft = 0.06 + rough * 0.6;
    float3 c = lerp(ground, sky, saturate(R.y / (soft * 2.0) + 0.5)); // smoothstep だと、クリアコートと一緒のとき MME のコンパイラが落ちる
    float band = (R.y - 0.12) / (0.1 + rough * 0.5);
    return c + sky * (exp(-band * band) * 0.6 * (1.0 - rough * 0.7));
}
// 重ね方: 0 加算、1 乗算、2 スクリーン、3 置き換え。
float3 lookBlend(float3 base, float3 top, float mode, float amount) {
    float3 result = base + top;
    if (mode > 2.5)
        result = top;
    else if (mode > 1.5)
        result = base + top - base * top;
    else if (mode > 0.5)
        result = base * top;
    return lerp(base, result, amount);
}
// 画像が無いときの MatCap（左上からの柔らかい照り）。
float3 lookBall(float2 n) {
    float2 d = n - float2(-0.35, 0.45);
    float core = saturate(1.0 - dot(d, d) * 2.6);
    float glow = core * core * 0.9 + saturate(n.y * 0.5 + 0.2) * 0.15;
    return float3(glow, glow, glow);
}
// 顔の SDF の値を「影に入る角度（0 正面の光でも影、1 真後ろの光でも影にならない）」に直す。
// kind: 0 角度に比例（黒がいつも影）、1 余弦（黒がいつも影）、2 余弦（白がいつも影）。
// 両端は、境目のぼかしの中に残らないように少し外へ出す。
float lookSdfValue(float v, float kind) {
    float s = v;
    if (kind > 1.5)
        s = acos(clamp(2.0 * v - 1.0, -1.0, 1.0)) / 3.14159265;
    else if (kind > 0.5)
        s = acos(clamp(1.0 - 2.0 * v, -1.0, 1.0)) / 3.14159265;
    return s + 0.5 * saturate(s * 40.0 - 39.0) - 0.5 * saturate(1.0 - s * 40.0);
}
// 画像のぼかしに使う、読む細かさ（1 辺 g の升目）。
#ifndef LOOK_GRAD
#define LOOK_GRAD(g) float2(g, 0.0), float2(0.0, g)
#endif
// 光の向き H が、正面 F から何度ずれているか（0 正面、1 真後ろ）。向きが決まらないほど 0 に寄せる。
float lookSdfAngle(float3 F, float3 H) {
    float size = length(H);
    return acos(clamp(dot(H, F) / max(size, 0.0001), -1.0, 1.0)) / 3.14159265 * saturate(size * 20.0);
}
// 影の板の「照明を受ける」: 板が、自分のグループの明暗で影になる所なら 1、光の当たる所なら 0。
// 明暗は法線と光の向き、SDF の画像があれば顔の SDF 影と同じ式（ならし・上下の光・平らな所のぼかしは使わない）。
// sdfH・sdfT は、その場所と左右を返した場所の SDF の画像の値。F・U・R・C は顔の前・上・キャラの右・頭の位置。
// a は (入れ方, 値の種類, 左右を入れ替える, 正面のなじませ)、b は (影の来る早さ, 強度, 真っ黒な所は普通の影, 影の範囲)。
// c は (決め方, 出し始める角度)。決め方 1 は「光の角度（左右）」: 顔の中心から見てキャラの右にある所は、光が左から
// 角度より大きく回り込んだときだけ影（左にある所は、その逆）。SDF の画像も法線も使わない。
float lookPlateDark(float3 N, float3 L, float3 P, float hasSdf, float4 sdfH, float4 sdfT, float3 F, float3 U, float3 R, float3 C,
                    float4 a, float4 b, float2 c) {
    // 横から回り込んだ量は、光の向きそのままで測る（真上・真下の光は横へ回っていないので、左右とも影にしない）。
    float3 flatLight = L - U * dot(L, U);
    if (c.x > 0.5) {
        float plateSide = dot(P - C, R) >= 0.0 ? 1.0 : -1.0;
        return plateSide * dot(flatLight, R) < -sin(radians(c.y)) ? 1.0 : 0.0;
    }
    // グループの明暗で決めるときも、真上・真下から 10 度までの光では影にしない（左右の判定が決まらず、両側に出る）。
    if (length(flatLight) < 0.17)
        return 0.0;
    float facing = dot(N, L) * 0.5 + 0.5;
    if (hasSdf > 0.5) {
)FX"
    R"FX(        float k = saturate(dot(L, R) / a.w * 0.5 + 0.5);
        if (a.z > 0.5)
            k = 1.0 - k;
        float fromLeft = sdfH.r;
        float fromRight = sdfH.g;
        float seen = max(sdfH.r, sdfH.g);
        if (a.x > 4.5) {
            fromLeft = (sdfH.r + sdfH.g) * 0.5;
            fromRight = (sdfT.r + sdfT.g) * 0.5;
            seen = max(max(sdfH.r, sdfH.g), max(sdfT.r, sdfT.g));
        } else if (a.x > 3.5) {
            fromLeft = sdfH.a;
            fromRight = sdfT.a;
            seen = max(sdfH.a, sdfT.a);
        } else if (a.x > 2.5) {
            float across = saturate(dot(P - C, R) * 20.0 + 0.5);
            fromLeft = lerp(sdfH.r, sdfH.g, across);
            fromRight = lerp(sdfH.g, sdfH.r, across);
        } else if (a.x > 0.5 && a.x < 1.5) {
            fromRight = sdfT.r;
            seen = max(sdfH.r, sdfT.r);
        }
        float side = lerp(lookSdfValue(fromLeft, a.y), lookSdfValue(fromRight, a.y), k);
        float plateSign = side - lookSdfAngle(F, L - U * dot(L, U)) - b.x;
        float use = b.y;
        if (b.z > 0.5)
            use *= saturate(seen * 40.0);
        facing = lerp(facing, 0.5 + plateSign, use);
    }
    return facing < b.w ? 1.0 : 0.0;
}
// 瞳の中心から見た位置（半径 1）。瞳が 2 つあるときは、近いほうの中心を使う。
// mode: 0 1 つ、1 2 つ（u = 0.5 で左右対称）、2 2 つ（2 つ目の中心は u2, v2）。
float2 lookEye(float2 uv, float u, float v, float radius, float mode, float u2, float v2) {
    float2 a = uv - float2(u, v);
    float2 b = uv - (mode > 1.5 ? float2(u2, v2) : float2(1.0 - u, v));
    return (mode > 0.5 && dot(b, b) < dot(a, a) ? b : a) / radius;
}
)FX";

// 質感の計算式。conditions は「項目:判定」を空白で並べたもの。
struct FxBlock {
    const char *name, *marker, *conditions, *text, *declare;
};
const FxBlock kFxBlocks[] = {
    {"瞳の視差", "UV", "eye_parallax:>0",
    R"FX(    float2 eyeAt = lookEye(uv, @G@_eye_u, @G@_eye_v, @G@_eye_radius, @G@_eye_mirror, @G@_eye2_u, @G@_eye2_v);
    float eyeIn = saturate(1.0 - dot(eyeAt, eyeAt)); // 縁では動かさない
    // 顔の正面から見たときは絵を動かさない（瞳の面は外を向いているので、V をそのまま使うと寄り目になる）。
    float3 eyeGaze = V - @G@_eyeFront;
    float2 eyeSee = float2(dot(eyeGaze, lookTangent(N, P, uv, 0.0)), dot(eyeGaze, lookTangent(N, P, uv, 1.0)));
    // 動く量は半径の半分まで。縁で 0 になるので、瞳の絵の外は拾わない。
    float2 eyeMove = eyeSee * (@G@_eye_parallax * 4.0 / max(dot(N, V), 0.35));
    eyeMove *= min(1.0, 0.5 / max(length(eyeMove), 0.0001));
    uv -= eyeMove * (@G@_eye_radius * eyeIn);
)FX",
    R"FX(// 頭のボーンから、顔の前。
float4x4 @G@_eyeHead : CONTROLOBJECT < string name = "(self)"; string item = "@sdf_bone@"; >;
static float3 @G@_eyeFront = dot(@G@_eyeHead[2].xyz, @G@_eyeHead[2].xyz) > 0.1 ? -normalize(@G@_eyeHead[2].xyz) : float3(0.0, 0.0, -1.0);
)FX"},
    {"ハイライトのゆれ", "UV", "eye_wobble:>0",
    R"FX(    float wobbleAt = lookTime * 6.2831853 * @G@_eye_wobble_speed;
    uv += float2(sin(wobbleAt + uv.y * 9.0), cos(wobbleAt * 1.37 + uv.x * 7.0)) * (0.02 * @G@_eye_wobble * @G@_eye_radius);
)FX",
    R"FX()FX"},
    {"ノーマルマップ", "NORMAL", "normal_texture:set normal_strength:>0",
    R"FX(    float3 bump = (@T_normal_texture@ uv).xyz * 2.0 - 1.0) * float3(@G@_normal_strength, @G@_normal_strength, 1.0);
    if (@G@_normal_flip > 0.5)
        bump.y = -bump.y;
    N = lookBend(N, P, uv, float3(bump.x, bump.y, max(bump.z, 0.05)));
)FX",
    R"FX()FX"},
    {"細部ノーマル", "NORMAL", "detail_texture:set detail_strength:>0",
    R"FX(    float3 fine = (@T_detail_texture@ uv * @G@_detail_tile).xyz * 2.0 - 1.0) * float3(@G@_detail_strength, @G@_detail_strength, 1.0);
    if (@G@_normal_flip > 0.5)
        fine.y = -fine.y;
    N = lookBend(N, P, uv, float3(fine.x, fine.y, max(fine.z, 0.05)));
)FX",
    R"FX()FX"},
    {"色のグラデーション", "ALBEDO", "grad_strength:>0",
    R"FX(    float gradAt = @G@_grad_mode > 0.5 ? P.y : uv.y;
    float gradT = saturate((gradAt - @G@_grad_from) / (abs(@G@_grad_to - @G@_grad_from) < 0.001 ? 0.001 : @G@_grad_to - @G@_grad_from));
    albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), lerp(@G@_grad_start, @G@_grad_end, gradT * gradT * (3.0 - 2.0 * gradT)), @G@_grad_strength);
)FX",
    R"FX()FX"},
    {"織り目", "ALBEDO", "weave_strength:>0",
    R"FX(    float2 weave = uv * @G@_weave_scale;
    float weaveFade = saturate(1.6 - 2.0 * max(fwidth(weave.x), fwidth(weave.y)));
    float2 cross2 = frac(weave) - float2(0.5, 0.5);
    float over = frac((floor(weave.x) + floor(weave.y)) * 0.5) < 0.25 ? 1.0 : 0.0;
    float thread = lerp(cos(cross2.x * 3.14159) * (0.7 + 0.3 * cos(cross2.y * 3.14159)), cos(cross2.y * 3.14159) * (0.7 + 0.3 * cos(cross2.x * 3.14159)), over);
    float grain = lookHash(floor(weave)) * 0.25;
    albedo.rgb *= 1.0 - (0.55 - 0.45 * thread + grain * 0.4) * 0.5 * @G@_weave_strength * weaveFade;
)FX",
    R"FX()FX"},
    {"赤み", "ALBEDO", "blush_strength:>0 blush_morph:unset",
    R"FX(    albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), @G@_blush_color, @G@_blush_strength * maskB.b);
)FX",
    R"FX()FX"},
    {"赤み（モーフで動かす）", "ALBEDO", "blush_strength:>0 blush_morph:set",
    R"FX(    albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), @G@_blush_color, @G@_blush_strength * maskB.b * @G@_blushAmount);
)FX",
    R"FX(float @G@_blushAmount : CONTROLOBJECT < string name = "(self)"; string item = "@blush_morph@"; >;
)FX"},
    {"ストッキング", "ALBEDO", "stock_strength:>0",
    R"FX(    float stockSheer = pow(toward + 0.0001, @G@_stock_power);
    albedo.rgb = lerp(albedo.rgb, lerp(@G@_stock_color, albedo.rgb * (@G@_stock_color * 0.45 + float3(0.55, 0.55, 0.55)), stockSheer * 0.8), @G@_stock_strength);
)FX",
    R"FX()FX"},
    {"濡れ（色）", "ALBEDO", "wet_strength:>0",
    R"FX(    albedo.rgb *= lerp(float3(1.0, 1.0, 1.0), float3(0.86, 0.83, 0.82), @G@_wet_strength * maskA.r);
)FX",
    R"FX()FX"},
    {"顔の SDF 影の割合", "FACING", "sdf_texture:set sdf_strength:>0",
    R"FX(    // SDF が明暗を決める割合だけを先に出す（平らな所ほどぼかすが使う。SDF の影そのものは、境目の柔らかさが決まったあとで出す）。
    float4 sdfSeenH = @T_sdf_texture@ uv);
    float4 sdfSeenT = @T_sdf_texture@ float2(1.0 - uv.x, uv.y));
    float sdfSeen0 = max(sdfSeenH.r, sdfSeenH.g);
    if (@G@_sdf_mode > 4.5)
        sdfSeen0 = max(max(sdfSeenH.r, sdfSeenH.g), max(sdfSeenT.r, sdfSeenT.g));
    else if (@G@_sdf_mode > 3.5)
        sdfSeen0 = max(sdfSeenH.a, sdfSeenT.a);
    else if (@G@_sdf_mode > 0.5 && @G@_sdf_mode < 1.5)
        sdfSeen0 = max(sdfSeenH.r, sdfSeenT.r);
    sdfAmount = @G@_sdf_strength;
    if (@G@_sdf_blank > 0.5)
        sdfAmount *= saturate(sdfSeen0 * 40.0);
)FX",
    R"FX()FX"},
    {"平らな所ほどぼかす", "SOFT", "soft_curve:>0",
    R"FX(    float bend = length(fwidth(N)) / max(length(fwidth(P)), 0.00001);
    // SDF が明暗を決める所では、法線の曲がり具合を「法線を無視する量」だけ使わない
    //（法線を平らにした顔では、顔じゅうが「平ら」になって、SDF の影がぼけて薄れる）。
    float bendUse = 1.0 - sdfAmount * @G@_sdf_normal;
    softAt = lerp(softAt, @G@_soft_max, saturate(1.1 - bend * 0.3) * @G@_soft_curve * bendUse);
)FX",
    R"FX()FX"},
    {"縁の途切れ", "SOFT", "sss_break:>0",
    R"FX(    float cut1 = lookNoise2(uv * @G@_sss_break_scale + float2(3.1, 7.7)) * 0.65 + lookNoise2(uv * @G@_sss_break_scale * 2.7 + float2(5.3, 2.9)) * 0.35;
    edgeCut = lerp(1.0, smoothstep(0.0, 1.0, saturate((cut1 - @G@_sss_break * 0.58) * 4.0 + 0.5)), saturate(@G@_sss_break * 4.0));
)FX",
    R"FX()FX"},
    {"ぼかしのむら", "SOFT", "soft_vary:>0",
    R"FX(    float patch1 = lookNoise2(uv * @G@_soft_vary_scale) * 0.7 + lookNoise2(uv * @G@_soft_vary_scale * 2.3 + float2(5.2, 1.3)) * 0.3;
    softAt = lerp(softAt, @G@_soft_max, saturate((patch1 - 0.36) * 3.6) * @G@_soft_vary);
)FX",
    R"FX()FX"},
    {"ぼかしの画像", "SOFT", "soft_texture:set",
    R"FX(    softAt = lerp(softAt, @G@_soft_max, (@T_soft_texture@ uv).r));
)FX",
    R"FX()FX"},
    {"顔の SDF 影", "SOFT", "sdf_texture:set sdf_strength:>0",
    R"FX(    float3 sdfF = @G@_sdfFront;
    float3 sdfU = @G@_sdfUp;
    float3 sdfR = @G@_sdfRight;
    float4 sdfHere = @T_sdf_texture@ uv);
    float4 sdfThere = @T_sdf_texture@ float2(1.0 - uv.x, uv.y));
    float sdfSeen = max(sdfHere.r, sdfHere.g);
    float4 sdfRawH = sdfHere, sdfRawT = sdfThere;
    // 「SDF をならす」（既定は切）。切ると、画像をそのまま読む（境目は、画像の値どおりになめらか）。
    // 入れると、まわりの値の近い所をならす（8 ビットの段が縞に見える画像向け）。ならす量はこの値を掛ける。
    if (@G@_sdf_smooth > 0.0) {
        // 画像の値の段（1/255 刻み）が、ぼかした影では縞に見える。まわりの 40 か所の、値の近い所をならす。
        // 影の境目をぼかすほど、広く、値の離れた所までならすので、影の形（鼻・まぶた・顔の中央の線）も一緒にぼける。
        // 境目の柔らかさは、ぼかしのむら・ぼかしの画像・平らな所ほどぼかすを入れたあとの、この場所の値（softAt）を使う
        //（グループの値だけを見ると、むらでぼかした所の SDF がならされず、値の細かい凸凹が筋になって見える）。
        float sdfBlur = softAt * 0.5;
        float sdfReach = min(0.03 + 0.35 * sdfBlur, 0.1);
        float sdfRange = 1.0 / (0.012 + 0.3 * sdfBlur + 40.0 * sdfBlur * sdfBlur);
        float4 sdfSumH = sdfHere * 0.001, sdfSumT = sdfThere * 0.001;
        float4 sdfAllH = float4(0.001, 0.001, 0.001, 0.001), sdfAllT = sdfAllH;
        // この場所（H）と、左右を返した場所（T）は、別々の回し方でならす（一緒に回すと、ほかの質感と重ねたときに
        // ps_3_0 の一時レジスタが足りなくなる）。真っ黒な所（顔の外）は混ぜない。
        for (int sdfI = 0; sdfI < 40; sdfI++) {
            float sdfPart = (float(sdfI) + 0.5) / 40.0;
            float sdfTurn = float(sdfI) * 2.39996;
            float4 sdfA = @TG_sdf_texture@ uv + float2(cos(sdfTurn), sin(sdfTurn)) * (sqrt(sdfPart) * sdfReach), LOOK_GRAD(sdfReach * 0.095));
            float4 sdfDa = (sdfA - sdfHere) * sdfRange;
            float4 sdfWa = saturate(1.0 - sdfDa * sdfDa * 0.25);
            float sdfMa = saturate((@G@_sdf_mode > 3.5 && @G@_sdf_mode < 4.5 ? sdfA.a : max(max(sdfA.r, sdfA.g), sdfA.b)) * 40.0);
            sdfWa *= sdfWa * (exp(-2.0 * sdfPart) * sdfMa);
            sdfSumH += sdfA * sdfWa;
            sdfAllH += sdfWa;
        }
        for (int sdfJ = 0; sdfJ < 40; sdfJ++) {
            float sdfPart = (float(sdfJ) + 0.5) / 40.0;
            float sdfTurn = float(sdfJ) * 2.39996;
            float4 sdfB = @TG_sdf_texture@ float2(1.0 - uv.x, uv.y) + float2(cos(sdfTurn), sin(sdfTurn)) * (sqrt(sdfPart) * sdfReach), LOOK_GRAD(sdfReach * 0.095));
            float4 sdfDb = (sdfB - sdfThere) * sdfRange;
            float4 sdfWb = saturate(1.0 - sdfDb * sdfDb * 0.25);
            float sdfMb = saturate((@G@_sdf_mode > 3.5 && @G@_sdf_mode < 4.5 ? sdfB.a : max(max(sdfB.r, sdfB.g), sdfB.b)) * 40.0);
            sdfWb *= sdfWb * (exp(-2.0 * sdfPart) * sdfMb);
            sdfSumT += sdfB * sdfWb;
            sdfAllT += sdfWb;
        }
        // ならして動かすのは、くっきりした影では段 1.5 つ分まで。値の急に変わる所（頬の三角・顔の中央の線）では、
        // 混ぜる点の組が画素ごとに入れ替わって値が揺れ、境目がギザギザになる。ぼかすほど、今までどおり大きく動かす。
        float sdfLimit = (0.006 + 400.0 * sdfBlur * sdfBlur * sdfBlur) * @G@_sdf_smooth;
        float4 sdfLimit4 = float4(sdfLimit, sdfLimit, sdfLimit, sdfLimit);
        sdfHere = sdfRawH + clamp(sdfSumH / sdfAllH - sdfRawH, -sdfLimit4, sdfLimit4);
        sdfThere = sdfRawT + clamp(sdfSumT / sdfAllT - sdfRawT, -sdfLimit4, sdfLimit4);
    }
)FX"
    R"FX(    float lightUp = dot(L, sdfU);
    float lightRight = dot(L, sdfR);
    float sdfK = saturate(lightRight / @G@_sdf_side * 0.5 + 0.5);
    if (@G@_sdf_flip > 0.5)
        sdfK = 1.0 - sdfK;
    float sdfFromLeft = sdfHere.r;
    float sdfFromRight = sdfHere.g;
    if (@G@_sdf_mode > 4.5) {
        // 値を 2 つに分けて入れた 1 枚（R が明るい半分、G が暗い半分。細かい段が出にくい）。
        sdfFromLeft = (sdfHere.r + sdfHere.g) * 0.5;
        sdfFromRight = (sdfThere.r + sdfThere.g) * 0.5;
        sdfSeen = max(max(sdfRawH.r, sdfRawH.g), max(sdfRawT.r, sdfRawT.g));
    } else if (@G@_sdf_mode > 3.5) {
        sdfFromLeft = sdfHere.a;
        sdfFromRight = sdfThere.a;
        sdfSeen = max(sdfRawH.a, sdfRawT.a);
    } else if (@G@_sdf_mode > 2.5) {
        float sdfHalf = saturate(dot(P - @G@_sdfCenter, sdfR) * 20.0 + 0.5);
        sdfFromLeft = lerp(sdfHere.r, sdfHere.g, sdfHalf);
        sdfFromRight = lerp(sdfHere.g, sdfHere.r, sdfHalf);
    } else if (@G@_sdf_mode > 0.5 && @G@_sdf_mode < 1.5) {
        sdfFromRight = sdfThere.r;
        sdfSeen = max(sdfRawH.r, sdfRawT.r);
    }
    float sdfSide = lerp(lookSdfValue(sdfFromLeft, @G@_sdf_value), lookSdfValue(sdfFromRight, @G@_sdf_value), sdfK);
    float sdfSign = sdfSide - lookSdfAngle(sdfF, L - sdfU * lightUp) - @G@_sdf_offset;
    if (@G@_sdf_vert > 0.0) {
        float sdfFour = @G@_sdf_mode > 1.5 && @G@_sdf_mode < 2.5 ? 1.0 : 0.0;
        float sdfKv = lerp(1.0, saturate(lightUp / @G@_sdf_side * 0.5 + 0.5), sdfFour);
        float sdfTall = lerp(lookSdfValue(sdfHere.a, @G@_sdf_value), lookSdfValue(sdfHere.b, @G@_sdf_value), sdfKv)
            - lookSdfAngle(sdfF, L - sdfR * lightRight) - @G@_sdf_offset;
        float sdfKeep = lerp(saturate(lightUp), 1.0, sdfFour) * saturate(1.0 - abs(lightRight));
        sdfSign = lerp(sdfSign, min(sdfSign, sdfTall), sdfKeep * @G@_sdf_vert);
    }
    float sdfUse = @G@_sdf_strength;
    if (@G@_sdf_blank > 0.5)
        sdfUse *= saturate(sdfSeen * 40.0);
    // 真上・真下に近い光では、左右のどちらの影かが決まらない（横向きの成分が小さく、向きが揺れる）。
    // SDF を薄めて、ふつうの明暗に戻す（真上・真下から約 14 度で SDF が消え始め、約 6 度で無くなる）。
    sdfUse *= saturate((length(L - sdfU * lightUp) - 0.1) * 6.6667);
    facing = lerp(facing, 0.5 + sdfSign, sdfUse);
)FX",
    R"FX(// 頭のボーンから、顔の前・上・キャラの右（MMD のモデルは -Z を向いている）。
float4x4 @G@_sdfHead : CONTROLOBJECT < string name = "(self)"; string item = "@sdf_bone@"; >;
static bool @G@_sdfFound = dot(@G@_sdfHead[2].xyz, @G@_sdfHead[2].xyz) > 0.1;
static float3 @G@_sdfFront = @G@_sdfFound ? -normalize(@G@_sdfHead[2].xyz) : float3(0.0, 0.0, -1.0);
static float3 @G@_sdfUp = @G@_sdfFound ? normalize(@G@_sdfHead[1].xyz) : float3(0.0, 1.0, 0.0);
static float3 @G@_sdfRight = @G@_sdfFound ? -normalize(@G@_sdfHead[0].xyz) : float3(-1.0, 0.0, 0.0);
static float3 @G@_sdfCenter = @G@_sdfHead[3].xyz;
)FX"},
    {"凹みの影", "SOFT", "mask_texture:set ao_strength:>0",
    R"FX(    facing -= (1.0 - maskA.b) * 0.6 * @G@_ao_strength;
    albedo.rgb *= lerp(1.0, 0.5 + 0.5 * maskA.b, @G@_ao_strength * @G@_ao_dark);
)FX",
    R"FX()FX"},
    {"片ぼかし", "LITMASK", "fade_strength:>0",
    R"FX(    float fadeAt = @G@_fade_mode > 0.5 ? (facing - @G@_ShadePos) / @G@_fade_width : (@G@_ShadePos - facing) / @G@_fade_width;
    float fadeT = saturate(fadeAt);
    fadeT = fadeT * fadeT * (3.0 - 2.0 * fadeT);
    lit = @G@_fade_mode > 0.5 ? lit * lerp(1.0, fadeT, @G@_fade_strength) : max(lit, fadeT * @G@_fade_strength);
)FX",
    R"FX()FX"},
    {"描いた影", "LITMASK", "paint_texture:set paint_strength:>0",
    R"FX(    float painted = (@T_paint_texture@ uv).r) * @G@_paint_strength;
    lit = min(lit, 1.0 - painted);
    edgeAt = 1.6 * painted * (1.0 - painted);
)FX",
    R"FX()FX"},
    {"落ち影のぼかし", "CAST", "cast_soft:>0",
    R"FX(    if (selfShadow@NOT_EXCELLENT@)
        open = lerp(1.0, @G@_ShadowSoft(IN.ZCalcTex), @G@_SelfShadow);
)FX",
    R"FX(// 落ち影を、影を落とす物から遠いほどぼかす（近くはくっきり）。
float @G@_ShadowSoft(float4 z) {
    z /= z.w;
    float2 at = float2(1.0 + z.x, 1.0 - z.y) * 0.5;
    float gain = parthf ? SHADOW_GAIN_MODE2 * at.y : SHADOW_GAIN_MODE1;
    static const float2 spots[12] = {
        float2(0.0, 0.35), float2(0.303, -0.175), float2(-0.303, -0.175), float2(0.6, 0.0), float2(0.185, 0.571),
        float2(-0.485, 0.353), float2(-0.485, -0.353), float2(0.185, -0.571), float2(0.707, 0.707),
        float2(-0.966, 0.259), float2(-0.259, -0.966), float2(0.966, -0.259) };
    float gap = 0.0;
    float hits = 0.0;
    for (int i = 0; i < 12; i++) {
        float behind = z.z - tex2D(ShadowBufSampler, at + spots[i] * (0.006 * @G@_cast_soft)).r;
        float hit = behind * gain > 0.3 ? 1.0 : 0.0;
        gap += behind * hit;
        hits += hit;
    }
    float reach = saturate(gap / max(hits, 1.0) * 120.0) * 0.006 * @G@_cast_soft + 0.00025;
    float open = 0.0;
    for (int j = 0; j < 12; j++) {
        float behind = max(z.z - tex2D(ShadowBufSampler, at + spots[j] * reach).r, 0.0);
        open += 1.0 - saturate(behind * gain - 0.3);
    }
    return any(saturate(at) != at) ? 1.0 : open / 12.0;
}
)FX"},
    {"2 段目の影", "DARK", "shade2_strength:>0",
    R"FX(    float lit2 = smoothstep(@G@_shade2_pos - @G@_shade2_soft * 0.5 - 0.0005, @G@_shade2_pos + @G@_shade2_soft * 0.5 + 0.0005, facing);
    dark *= lerp(float3(1.0, 1.0, 1.0), lerp(@G@_shade2_color, float3(1.0, 1.0, 1.0), lit2), @G@_shade2_strength);
)FX",
    R"FX()FX"},
    {"影の色相と彩度", "DARK", "shadow_hue:hue",
    R"FX(    dark = lookHue(dark, @G@_shadow_hue, @G@_shadow_sat);
)FX",
    R"FX()FX"},
    {"影へ広がる境界の色", "DARK", "border_strength:>0",
    R"FX(    // 境目のぼかしを、影の側へだけ「広がる幅」だけ広げる（光の側の端はそのまま）。
    // 広げた所では、影の色を光の色へ「広がる色」の分だけ寄せる。影の外側ほど遅れて暗くなる。
    // 落ち影の中では広げない（明暗に落ち影を掛けてから測る）。影そのものの境目は変えない。
    float borderMin = @G@_ShadePos - softAt * 0.5 - @G@_border_range;
    float borderW = saturate((facing * open - borderMin) / (softAt + @G@_border_range + 0.001));
    dark = lerp(dark, albedo.rgb, borderW * @G@_border_color * @G@_border_strength);
)FX",
    R"FX()FX"},
    {"ランプ画像", "LIT", "ramp_texture:set ramp_strength:>0",
    R"FX(    float rampAt = min(saturate(facing), 0.02 + 0.96 * max(open, saturate(facing) * 0.4));
    color = lerp(color, albedo.rgb * (@T_ramp_texture@ float2(rampAt, 0.5)).rgb), @G@_ramp_strength);
)FX",
    R"FX()FX"},
    {"影の照り返し", "LIT", "bounce_strength:>0",
    R"FX(    color += albedo.rgb * @G@_bounce_color * ((0.35 + 0.65 * saturate(0.5 - 0.5 * N.y)) * (1.0 - lit) * @G@_bounce_strength * 0.6);
)FX",
    R"FX()FX"},
    {"薄い布の透け", "LIT", "thin_strength:>0",
    R"FX(    color = lerp(color, albedo.rgb * @G@_thin_color, saturate(-dot(N, L)) * @G@_thin_strength * maskA.a);
)FX",
    R"FX()FX"},
    {"厚みの透け", "GLOSS", "trans_strength:>0",
    R"FX(    float through = pow(saturate(dot(V, normalize(N * 0.35 - L))) + 0.0001, @G@_trans_power);
    color += (albedo.rgb * 0.6 + float3(0.4, 0.4, 0.4)) * @G@_trans_color * (through * @G@_trans_strength * maskA.a * (0.12 + 0.88 * (1.0 - toward)));
)FX",
    R"FX()FX"},
    {"金属とつや", "GLOSS", "pbr_strength:>0 metal_texture:unset rough_texture:unset",
    R"FX(    float metal = @G@_pbr_metal * maskA.g;
    float gloss = lookGgx(N, L, V, @G@_pbr_rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open);
    gloss = lerp(gloss, smoothstep(0.7, 0.95, gloss) * 1.6, @G@_pbr_toon);
    color = color * (1.0 - metal * 0.55 * saturate(@G@_pbr_strength)) + lerp(float3(0.22, 0.22, 0.22), albedo.rgb, metal) * (gloss * @G@_pbr_strength * maskA.r);
)FX",
    R"FX()FX"},
    {"金属とつや（粗さのマップ）", "GLOSS", "pbr_strength:>0 metal_texture:unset rough_texture:set",
    R"FX(    float metal = @G@_pbr_metal * maskA.g;
    float rough = lookRough(@T_rough_texture@ uv), @G@_rough_channel, @G@_rough_invert, @G@_pbr_rough);
    float gloss = lookGgx(N, L, V, rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open);
    gloss = lerp(gloss, smoothstep(0.7, 0.95, gloss) * 1.6, @G@_pbr_toon);
    color = color * (1.0 - metal * 0.55 * saturate(@G@_pbr_strength)) + lerp(float3(0.22, 0.22, 0.22), albedo.rgb, metal) * (gloss * @G@_pbr_strength * maskA.r);
)FX",
    R"FX()FX"},
    {"金属とつや（金属度のマップ）", "GLOSS", "pbr_strength:>0 metal_texture:set rough_texture:unset",
    R"FX(    float metal = @G@_pbr_metal * maskA.g * lookPick(@T_metal_texture@ uv), @G@_metal_channel);
    float gloss = lookGgx(N, L, V, @G@_pbr_rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open);
    gloss = lerp(gloss, smoothstep(0.7, 0.95, gloss) * 1.6, @G@_pbr_toon);
    color = color * (1.0 - metal * 0.55 * saturate(@G@_pbr_strength)) + lerp(float3(0.22, 0.22, 0.22), albedo.rgb, metal) * (gloss * @G@_pbr_strength * maskA.r);
)FX",
    R"FX()FX"},
    {"金属とつや（金属度・粗さのマップ）", "GLOSS", "pbr_strength:>0 metal_texture:set rough_texture:set",
    R"FX(    float metal = @G@_pbr_metal * maskA.g * lookPick(@T_metal_texture@ uv), @G@_metal_channel);
    float rough = lookRough(@T_rough_texture@ uv), @G@_rough_channel, @G@_rough_invert, @G@_pbr_rough);
    float gloss = lookGgx(N, L, V, rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open);
    gloss = lerp(gloss, smoothstep(0.7, 0.95, gloss) * 1.6, @G@_pbr_toon);
    color = color * (1.0 - metal * 0.55 * saturate(@G@_pbr_strength)) + lerp(float3(0.22, 0.22, 0.22), albedo.rgb, metal) * (gloss * @G@_pbr_strength * maskA.r);
)FX",
    R"FX()FX"},
    {"映り込み", "GLOSS", "env_strength:>0 metal_texture:unset rough_texture:unset",
    R"FX(    float metal = @G@_pbr_metal * maskA.g;
    float edge = pow(1.0 - toward + 0.0001, 5.0);
    float3 tone = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metal);
    color += lookEnv(reflect(-V, N), @G@_pbr_rough, @G@_env_sky, @G@_env_ground) * (tone + (float3(1.0, 1.0, 1.0) - tone) * (edge * (1.0 - @G@_pbr_rough))) * (@G@_env_strength * maskA.r);
)FX",
    R"FX()FX"},
    {"映り込み（粗さのマップ）", "GLOSS", "env_strength:>0 metal_texture:unset rough_texture:set",
    R"FX(    float metal = @G@_pbr_metal * maskA.g;
    float rough = lookRough(@T_rough_texture@ uv), @G@_rough_channel, @G@_rough_invert, @G@_pbr_rough);
    float edge = pow(1.0 - toward + 0.0001, 5.0);
    float3 tone = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metal);
    color += lookEnv(reflect(-V, N), rough, @G@_env_sky, @G@_env_ground) * (tone + (float3(1.0, 1.0, 1.0) - tone) * (edge * (1.0 - rough))) * (@G@_env_strength * maskA.r);
)FX",
    R"FX()FX"},
    {"映り込み（金属度のマップ）", "GLOSS", "env_strength:>0 metal_texture:set rough_texture:unset",
    R"FX(    float metal = @G@_pbr_metal * maskA.g * lookPick(@T_metal_texture@ uv), @G@_metal_channel);
    float edge = pow(1.0 - toward + 0.0001, 5.0);
    float3 tone = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metal);
    color += lookEnv(reflect(-V, N), @G@_pbr_rough, @G@_env_sky, @G@_env_ground) * (tone + (float3(1.0, 1.0, 1.0) - tone) * (edge * (1.0 - @G@_pbr_rough))) * (@G@_env_strength * maskA.r);
)FX",
    R"FX()FX"},
    {"映り込み（金属度・粗さのマップ）", "GLOSS", "env_strength:>0 metal_texture:set rough_texture:set",
    R"FX(    float metal = @G@_pbr_metal * maskA.g * lookPick(@T_metal_texture@ uv), @G@_metal_channel);
    float rough = lookRough(@T_rough_texture@ uv), @G@_rough_channel, @G@_rough_invert, @G@_pbr_rough);
    float edge = pow(1.0 - toward + 0.0001, 5.0);
    float3 tone = lerp(float3(0.04, 0.04, 0.04), albedo.rgb, metal);
    color += lookEnv(reflect(-V, N), rough, @G@_env_sky, @G@_env_ground) * (tone + (float3(1.0, 1.0, 1.0) - tone) * (edge * (1.0 - rough))) * (@G@_env_strength * maskA.r);
)FX",
    R"FX()FX"},
    {"帯のつや（天使の輪）", "GLOSS", "ring_strength:>0",
    R"FX(    float3 flow = float3(0.0, 1.0, 0.0) - N * N.y;
    flow = @G@_ring_uv > 0.5 ? lookTangent(N, P, uv, 1.0) : flow / sqrt(dot(flow, flow) + 0.0001);
    float jag = (lookNoise(uv.x * @G@_ring_jag_scale) - 0.5) * @G@_ring_jag * 0.5;
    float3 from = lerp(L, float3(0.0, 0.35, 0.0), @G@_ring_follow);
    color += @G@_ring_color * (lookBand(N, V, flow, from, jag - @G@_ring_pos, @G@_ring_width) * @G@_ring_strength * maskA.r * (0.35 + 0.65 * lit));
)FX",
    R"FX()FX"},
    {"帯のつや 2 本目", "GLOSS", "ring2_strength:>0",
    R"FX(    float3 flow = float3(0.0, 1.0, 0.0) - N * N.y;
    flow = @G@_ring_uv > 0.5 ? lookTangent(N, P, uv, 1.0) : flow / sqrt(dot(flow, flow) + 0.0001);
    float jag = (lookNoise(uv.x * @G@_ring_jag_scale + 17.0) - 0.5) * @G@_ring_jag * 0.5;
    float3 from = lerp(L, float3(0.0, 0.35, 0.0), @G@_ring_follow);
    color += albedo.rgb * @G@_ring2_color * (lookBand(N, V, flow, from, jag - @G@_ring2_pos, saturate(@G@_ring_width * 1.6)) * @G@_ring2_strength * maskA.r * (0.35 + 0.65 * lit));
)FX",
    R"FX()FX"},
    {"ベルベットのつや", "GLOSS", "sheen_strength:>0",
    R"FX(    color += @G@_sheen_color * (pow(1.0 - toward + 0.0001, @G@_sheen_power) * @G@_sheen_strength * maskA.r * (0.35 + 0.65 * lit));
)FX",
    R"FX()FX"},
    {"サテンのつや", "GLOSS", "satin_strength:>0",
    R"FX(    float3 thread = lookTangent(N, P, uv, @G@_satin_turn > 0.5 ? 0.0 : 1.0);
    color += (albedo.rgb * 0.7 + float3(0.15, 0.15, 0.15)) * (lookBand(N, V, thread, L, 0.0, @G@_satin_width) * @G@_satin_strength * maskA.r * (0.25 + 0.75 * lit));
)FX",
    R"FX()FX"},
    {"MatCap 1（画像）", "GLOSS", "matcap1_strength:>0 matcap1_texture:set",
    R"FX(    float3 cap = (@T_matcap1_texture@ seenN * float2(0.49, -0.49) + float2(0.5, 0.5)).rgb) * @G@_matcap1_color;
    color = lookBlend(color, cap, @G@_matcap1_mode, @G@_matcap1_strength * maskB.r);
)FX",
    R"FX()FX"},
    {"MatCap 1（画像なし）", "GLOSS", "matcap1_strength:>0 matcap1_texture:unset",
    R"FX(    color = lookBlend(color, lookBall(seenN) * @G@_matcap1_color, @G@_matcap1_mode, @G@_matcap1_strength * maskB.r);
)FX",
    R"FX()FX"},
    {"MatCap 2（画像）", "GLOSS", "matcap2_strength:>0 matcap2_texture:set",
    R"FX(    float3 cap = (@T_matcap2_texture@ seenN * float2(0.49, -0.49) + float2(0.5, 0.5)).rgb) * @G@_matcap2_color;
    color = lookBlend(color, cap, @G@_matcap2_mode, @G@_matcap2_strength * maskB.g);
)FX",
    R"FX()FX"},
    {"MatCap 2（画像なし）", "GLOSS", "matcap2_strength:>0 matcap2_texture:unset",
    R"FX(    color = lookBlend(color, lookBall(seenN) * @G@_matcap2_color, @G@_matcap2_mode, @G@_matcap2_strength * maskB.g);
)FX",
    R"FX()FX"},
    {"薄膜の虹色", "GLOSS", "film_strength:>0",
    R"FX(    float filmAt = @G@_film_scale * (1.0 - toward) * 6.2831853;
    float3 film = float3(0.5, 0.5, 0.5) + 0.5 * cos(float3(filmAt, filmAt + 2.0944, filmAt + 4.18879));
    color += film * (@G@_film_strength * maskB.a * (0.15 + 0.85 * (1.0 - toward)) * (0.4 + 0.6 * lit));
)FX",
    R"FX()FX"},
    {"クリアコート", "GLOSS", "coat_strength:>0",
    R"FX(    float coatEdge = 0.04 + 0.96 * pow(1.0 - toward + 0.0001, 5.0);
    float coatSpot = lookGgx(N, L, V, @G@_coat_rough) * saturate(dot(N, L) * 2.0) * (0.15 + 0.85 * open) * 0.3;
    color = color * (1.0 - coatEdge * 0.5 * @G@_coat_strength) + (float3(coatSpot, coatSpot, coatSpot) + lookEnv(reflect(-V, N), @G@_coat_rough, @G@_env_sky, @G@_env_ground) * coatEdge) * (@G@_coat_strength * maskA.r);
)FX",
    R"FX()FX"},
    {"濡れ（つや）", "GLOSS", "wet_strength:>0",
    R"FX(    float wetSpot = lookGgx(N, L, V, 0.28) * saturate(dot(N, L) * 2.0) * 0.25 + pow(1.0 - toward + 0.0001, 4.0) * 0.35;
    float2 dropGrid = float2(uv.x * 34.0 + uv.y * 11.0, uv.y * 34.0 - uv.x * 11.0);
    float2 dropCell = floor(dropGrid);
    float dropSize = 0.06 + 0.16 * lookHash(dropCell + float2(8.8, 3.4));
    float2 dropAt = frac(dropGrid) - float2(0.25 + 0.5 * lookHash(dropCell), 0.25 + 0.5 * lookHash(dropCell + float2(5.1, 9.2)));
    float drop = lookHash(dropCell + float2(2.7, 1.3)) < @G@_wet_drops * 0.45 ? saturate(1.0 - length(dropAt) / dropSize) : 0.0;
    drop = drop * 0.35 + smoothstep(0.35, 0.6, drop) * saturate(1.0 - length(dropAt - float2(-0.03, -0.04)) / (dropSize * 0.5));
    color += float3(1.0, 1.0, 1.0) * ((wetSpot + drop * (0.35 + 0.65 * lit)) * @G@_wet_strength * maskA.r);
)FX",
    R"FX()FX"},
    {"ラメ", "GLOSS", "glitter_strength:>0",
    R"FX(    float2 gridAt = uv * @G@_glitter_scale;
    float2 grid = floor(gridAt);
    float3 tilt = float3(lookHash(grid), lookHash(grid + float2(3.1, 8.7)), lookHash(grid + float2(7.7, 1.9))) * 2.0 - float3(1.0, 1.0, 1.0);
    float2 spot = frac(gridAt) - float2(0.35 + 0.3 * lookHash(grid + float2(1.7, 6.1)), 0.35 + 0.3 * lookHash(grid + float2(9.2, 2.3)));
    float seed = lookHash(grid + float2(11.3, 4.2)) < @G@_glitter_amount ? 1.0 : 0.0;
    float flash = pow(saturate(dot(normalize(N + tilt * 0.45), normalize(L + V))) + 0.0001, 60.0) + 0.08 * pow(saturate(dot(normalize(tilt + V * 0.4), V)) + 0.0001, 24.0);
    float fade = saturate(1.5 - max(fwidth(gridAt.x), fwidth(gridAt.y)));
    color += @G@_glitter_color * (flash * seed * saturate(1.0 - dot(spot, spot) * 9.0) * fade * @G@_glitter_strength * maskB.a);
)FX",
    R"FX()FX"},
    {"宝石・爪", "GLOSS", "gem_strength:>0",
    R"FX(    float3 ray = reflect(-V, N) * @G@_gem_facets;
    float3 facet = floor(ray + float3(0.5, 0.5, 0.5));
    float bright = lookHash(facet.xy + float2(facet.z * 3.7, facet.z * 1.9));
    float inner = pow(bright, 5.0) * 1.4 + pow(1.0 - toward + 0.0001, 3.0) * 0.6;
    float gemSpot = lookGgx(N, L, V, 0.12) * saturate(dot(N, L) * 2.0) * 0.12;
    color += (@G@_gem_color * (albedo.rgb * 0.7 + float3(0.3, 0.3, 0.3)) * inner + float3(gemSpot, gemSpot, gemSpot)) * (@G@_gem_strength * maskB.a * (0.45 + 0.55 * lit));
)FX",
    R"FX()FX"},
    {"虹彩の集光", "GLOSS", "eye_caustic:>0",
    R"FX(    float2 eyeAt = lookEye(uv, @G@_eye_u, @G@_eye_v, @G@_eye_radius, @G@_eye_mirror, @G@_eye2_u, @G@_eye2_v);
    float2 glance = float2(dot(L, lookTangent(N, P, uv, 0.0)), dot(L, lookTangent(N, P, uv, 1.0)));
    float away = length(eyeAt);
    float against = saturate(-dot(eyeAt, glance) / (away * length(glance) + 0.001));
    color += albedo.rgb * @G@_eye_caustic_color * (against * against * smoothstep(0.15, 0.6, away) * (1.0 - smoothstep(0.8, 1.05, away)) * @G@_eye_caustic * 1.5);
)FX",
    R"FX()FX"},
    {"まぶたの影", "GLOSS", "eye_lid:>0",
    R"FX(    float2 eyeAt = lookEye(uv, @G@_eye_u, @G@_eye_v, @G@_eye_radius, @G@_eye_mirror, @G@_eye2_u, @G@_eye2_v);
    color *= lerp(float3(1.0, 1.0, 1.0), @G@_eye_lid_color, smoothstep(0.05, 0.75, -eyeAt.y + 0.1 * eyeAt.x * eyeAt.x) * @G@_eye_lid);
)FX",
    R"FX()FX"},
};
const char* const kFxMarkers[] = {"UV", "NORMAL", "ALBEDO", "FACING", "SOFT", "LITMASK", "CAST", "DARK", "LIT", "GLOSS"};

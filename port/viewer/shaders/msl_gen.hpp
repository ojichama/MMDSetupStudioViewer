// 自動で作ったファイル。手で直さない（port/tools/gen_msl.py が、viewer/shaders の HLSL から作る）。
// Mac（Metal）用のシェーダー。Mac ではまだ一度も動かしていない。
// source 21fdb7647bebdfdc
#pragma once
#include <string>

namespace mdsviewer {

// model.vert.hlsl
inline const char* ModelVertexMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Frame
{
    float4x4 viewProjection;
    float4 cameraRight;
    float4 cameraUp;
    float4 eyePosition;
    float4 toLight;
    float4 toonHorizontal;
    float4 specular;
    float4 ownEdge;
};

struct main0_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float2 out_var_TEXCOORD1 [[user(locn1)]];
    float2 out_var_TEXCOORD2 [[user(locn2)]];
    float2 out_var_TEXCOORD3 [[user(locn3)]];
    float3 out_var_TEXCOORD4 [[user(locn4)]];
    float3 out_var_TEXCOORD5 [[user(locn5)]];
    float3 out_var_TEXCOORD6 [[user(locn6)]];
    float4 gl_Position [[position]];
};

struct main0_in
{
    float3 in_var_TEXCOORD0 [[attribute(0)]];
    float3 in_var_TEXCOORD1 [[attribute(1)]];
    float2 in_var_TEXCOORD2 [[attribute(2)]];
    float4 in_var_TEXCOORD3 [[attribute(3)]];
};

vertex main0_out main0(main0_in in [[stage_in]], constant type_Frame& Frame [[buffer(0)]])
{
    main0_out out = {};
    float3 _54 = fast::normalize(in.in_var_TEXCOORD1);
    float3 _70;
    if (Frame.ownEdge.x > 0.5)
    {
        _70 = in.in_var_TEXCOORD0 + (_54 * ((Frame.ownEdge.y * 0.00039999998989515006542205810546875) * distance(in.in_var_TEXCOORD0, Frame.eyePosition.xyz)));
    }
    else
    {
        _70 = in.in_var_TEXCOORD0;
    }
    float3 _108 = Frame.eyePosition.xyz - in.in_var_TEXCOORD0;
    float _113 = precise::max(dot(_54, fast::normalize(Frame.toLight.xyz + fast::normalize(_108))), 0.0);
    float3 _125;
    if (_113 > 0.0)
    {
        _125 = Frame.specular.xyz * powr(_113, Frame.specular.w);
    }
    else
    {
        _125 = float3(0.0);
    }
    out.gl_Position = Frame.viewProjection * float4(_70, 1.0);
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD2;
    out.out_var_TEXCOORD1 = in.in_var_TEXCOORD3.xy;
    out.out_var_TEXCOORD2 = float2((dot(_54, Frame.toonHorizontal.xyz) * 0.5) + 0.5, 0.5 - (0.5 * dot(_54, Frame.toLight.xyz)));
    out.out_var_TEXCOORD3 = float2((dot(_54, Frame.cameraRight.xyz) * 0.5) + 0.5, 0.5 - (0.5 * dot(_54, Frame.cameraUp.xyz)));
    out.out_var_TEXCOORD4 = _125;
    out.out_var_TEXCOORD5 = _54;
    out.out_var_TEXCOORD6 = _108;
    return out;
}

)msl");
    return text.c_str();
}

// model.frag.hlsl
inline const char* ModelFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
};

struct type_Material
{
    float4 color;
    float4 switches;
    float4 toLight;
    float4 specular;
    float4 shade;
    float4 shadowColor;
    float4 shine;
    float4 rim;
    float4 extra;
    float4 edgeColor;
    float4 sss;
    float4 sssColor;
    float4 eyeTime;
    float4 cameraRight;
    float4 cameraUp;
    float4 through;
    float4 headFront;
    float4 headUp;
    float4 headRight;
    float4 headCenter;
    float4x4 lightMatrix;
    float4 shadowInfo;
    float4 lookData[70];
    float4 fakeU;
    float4 fakeV;
    float4 fakeD;
    float4 fakeFront;
};

constant spvUnsafeArray<float2, 12> _425 = spvUnsafeArray<float2, 12>({ float2(0.0, 0.3499999940395355224609375), float2(0.3030000030994415283203125, -0.17499999701976776123046875), float2(-0.3030000030994415283203125, -0.17499999701976776123046875), float2(0.60000002384185791015625, 0.0), float2(0.185000002384185791015625, 0.57099997997283935546875), float2(-0.48500001430511474609375, 0.352999985218048095703125), float2(-0.48500001430511474609375, -0.352999985218048095703125), float2(0.185000002384185791015625, -0.57099997997283935546875), float2(0.7070000171661376953125), float2(-0.966000020503997802734375, 0.259000003337860107421875), float2(-0.259000003337860107421875, -0.966000020503997802734375), float2(0.966000020503997802734375, -0.259000003337860107421875) });
constant spvUnsafeArray<float2, 24> _426 = spvUnsafeArray<float2, 24>({ float2(0.143999993801116943359375, 0.0), float2(-0.18400000035762786865234375, 0.1689999997615814208984375), float2(0.0280000008642673492431640625, -0.3219999969005584716796875), float2(0.23199999332427978515625, 0.3030000030994415283203125), float2(-0.42599999904632568359375, -0.07500000298023223876953125), float2(0.4040000140666961669921875, -0.2569999992847442626953125), float2(-0.13500000536441802978515625, 0.5030000209808349609375), float2(-0.2579999864101409912109375, -0.495999991893768310546875), float2(0.5590000152587890625, 0.203999996185302734375), float2(-0.5820000171661376953125, 0.23999999463558197021484375), float2(0.2800000011920928955078125, -0.59899997711181640625), float2(0.20700000226497650146484375, 0.660000026226043701171875), float2(-0.624000012874603271484375, -0.361999988555908203125), float2(0.732999980449676513671875, -0.16099999845027923583984375), float2(-0.4469999969005584716796875, 0.635999977588653564453125), float2(-0.10300000011920928955078125, -0.796999990940093994140625), float2(0.634000003337860107421875, 0.533999979496002197265625), float2(-0.852999985218048095703125, 0.0350000001490116119384765625), float2(0.6219999790191650390625, -0.619000017642974853515625), float2(-0.0419999994337558746337890625, 0.89999997615814208984375), float2(-0.59200000762939453125, -0.709999978542327880859375), float2(0.938000023365020751953125, 0.12600000202655792236328125), float2(-0.795000016689300537109375, 0.552999973297119140625), float2(0.21699999272823333740234375, -0.964999973773956298828125) });

struct main0_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float2 in_var_TEXCOORD1 [[user(locn1)]];
    float2 in_var_TEXCOORD2 [[user(locn2)]];
    float2 in_var_TEXCOORD3 [[user(locn3)]];
    float3 in_var_TEXCOORD4 [[user(locn4)]];
    float3 in_var_TEXCOORD5 [[user(locn5)]];
    float3 in_var_TEXCOORD6 [[user(locn6)]];
};

fragment main0_out main0(main0_in in [[stage_in]], constant type_Material& Material [[buffer(0)]], texture2d<float> toonTexture [[texture(0)]], texture2d<float> baseTexture [[texture(1)]], texture2d<float> sphereTexture [[texture(2)]], texture2d<float> lookImage_shadow_texture [[texture(3)]], texture2d<float> lookImage_paint_texture [[texture(4)]], texture2d<float> lookImage_soft_texture [[texture(5)]], texture2d<float> lookImage_ramp_texture [[texture(6)]], texture2d<float> lookImage_normal_texture [[texture(7)]], texture2d<float> lookImage_detail_texture [[texture(8)]], texture2d<float> lookImage_matcap1_texture [[texture(9)]], texture2d<float> lookImage_matcap2_texture [[texture(10)]], texture2d<float> lookImage_mask_texture [[texture(11)]], texture2d<float> lookImage_mask2_texture [[texture(12)]], texture2d<float> lookImage_rough_texture [[texture(13)]], texture2d<float> lookImage_metal_texture [[texture(14)]], texture2d<float> lookImage_sdf_texture [[texture(15)]], texture2d<float> throughTexture [[texture(16)]], texture2d<float> shadowMap [[texture(17)]], texture2d<float> fakeMap [[texture(18)]], texture2d<float> lookImage_hint_texture [[texture(19)]], sampler toonSampler [[sampler(0)]], sampler baseSampler [[sampler(1)]], sampler sphereSampler [[sampler(2)]], sampler lookSampler_shadow_texture [[sampler(3)]], sampler lookSampler_paint_texture [[sampler(4)]], sampler lookSampler_soft_texture [[sampler(5)]], sampler lookSampler_ramp_texture [[sampler(6)]], sampler lookSampler_normal_texture [[sampler(7)]], sampler lookSampler_detail_texture [[sampler(8)]], sampler lookSampler_matcap1_texture [[sampler(9)]], sampler lookSampler_matcap2_texture [[sampler(10)]], sampler lookSampler_mask_texture [[sampler(11)]], sampler lookSampler_mask2_texture [[sampler(12)]], sampler lookSampler_rough_texture [[sampler(13)]], sampler lookSampler_metal_texture [[sampler(14)]], sampler lookSampler_sdf_texture [[sampler(15)]], float4 gl_FragCoord [[position]])
{
    main0_out out = {};
    float4 _6853;
    do
    {
        float4 _461 = baseTexture.sample(baseSampler, in.in_var_TEXCOORD0);
        float4 _465 = toonTexture.sample(toonSampler, in.in_var_TEXCOORD2);
        bool _470 = Material.switches.y > 2.5;
        float4 _474 = sphereTexture.sample(sphereSampler, select(in.in_var_TEXCOORD3, in.in_var_TEXCOORD1, bool2(_470)));
        float4 _478 = toonTexture.sample(toonSampler, float2(0.5, 0.980000019073486328125));
        float3 _479 = _478.xyz;
        bool _486;
        if (Material.switches.w > 1.5)
        {
            _486 = Material.switches.w < 2.5;
        }
        else
        {
            _486 = false;
        }
        if (_486)
        {
            float _498;
            if (Material.switches.x > 0.5)
            {
                _498 = Material.color.w * _461.w;
            }
            else
            {
                _498 = Material.color.w;
            }
            if (_498 < 0.300000011920928955078125)
            {
                discard_fragment();
            }
            _6853 = float4(0.0);
            break;
        }
        bool _506;
        if (Material.switches.w > 0.5)
        {
            _506 = Material.switches.w < 1.5;
        }
        else
        {
            _506 = false;
        }
        if (_506)
        {
            float3 _512 = Material.color.xyz * 0.5;
            float3 _524;
            float _525;
            if (Material.switches.x > 0.5)
            {
                _524 = _512 * _461.xyz;
                _525 = Material.color.w * _461.w;
            }
            else
            {
                _524 = _512;
                _525 = Material.color.w;
            }
            if (_525 < 0.0039215688593685626983642578125)
            {
                discard_fragment();
            }
            _6853 = float4(mix(Material.edgeColor.xyz, _524, float3(Material.extra.w)), _525);
            break;
        }
        if (Material.switches.z > 0.5)
        {
            if (Material.lookData[14].z > 0.5)
            {
                discard_fragment();
            }
            if (Material.lookData[15].x > 0.5)
            {
                float _564;
                if (Material.switches.x > 0.5)
                {
                    _564 = _461.w;
                }
                else
                {
                    _564 = 1.0;
                }
                _6853 = float4(mix(float3(1.0), Material.shadowColor.xyz, float3(Material.shade.z * _564)), 1.0);
                break;
            }
            float3 _578 = fast::normalize(Material.toLight.xyz);
            float3 _579 = fast::normalize(in.in_var_TEXCOORD5);
            float3 _580 = fast::normalize(in.in_var_TEXCOORD6);
            float3 _584 = Material.eyeTime.xyz - in.in_var_TEXCOORD6;
            float2 _689;
            if (Material.lookData[57].y > 0.0)
            {
                float2 _605 = in.in_var_TEXCOORD0 - float2(Material.lookData[62].x, Material.lookData[62].y);
                float2 _613;
                if (Material.lookData[62].w > 1.5)
                {
                    _613 = float2(Material.lookData[63].x, Material.lookData[63].y);
                }
                else
                {
                    _613 = float2(1.0 - Material.lookData[62].x, Material.lookData[62].y);
                }
                float2 _614 = in.in_var_TEXCOORD0 - _613;
                bool _621;
                if (Material.lookData[62].w > 0.5)
                {
                    _621 = dot(_614, _614) < dot(_605, _605);
                }
                else
                {
                    _621 = false;
                }
                float2 _625 = select(_605, _614, bool2(_621)) / float2(Material.lookData[62].z);
                float3 _632 = _580 - Material.headFront.xyz;
                float3 _633 = dfdx(_584);
                float3 _634 = dfdy(_584);
                float3 _647 = (cross(_634, _579) * dfdx(in.in_var_TEXCOORD0).x) + (cross(_579, _633) * dfdy(in.in_var_TEXCOORD0).x);
                float3 _654 = dfdx(_584);
                float3 _655 = dfdy(_584);
                float3 _668 = (cross(_655, _579) * dfdx(in.in_var_TEXCOORD0).y) + (cross(_579, _654) * dfdy(in.in_var_TEXCOORD0).y);
                float2 _680 = float2(dot(_632, _647 * (((dot(_579, cross(_633, _634)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_647, _647) + 9.9999999600419720025001879548654e-13))), dot(_632, _668 * (((dot(_579, cross(_654, _655)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_668, _668) + 9.9999999600419720025001879548654e-13)))) * ((Material.lookData[57].y * 4.0) / precise::max(dot(_579, _580), 0.3499999940395355224609375));
                _689 = in.in_var_TEXCOORD0 - ((_680 * precise::min(1.0, 0.5 / precise::max(length(_680), 9.9999997473787516355514526367188e-05))) * (Material.lookData[62].z * fast::clamp(1.0 - dot(_625, _625), 0.0, 1.0)));
            }
            else
            {
                _689 = in.in_var_TEXCOORD0;
            }
            float2 _715;
            if (Material.lookData[57].z > 0.0)
            {
                float _698 = (Material.eyeTime.w * 6.283185482025146484375) * Material.lookData[57].w;
                _715 = _689 + (float2(sin(_698 + (_689.y * 9.0)), cos((_698 * 1.37000000476837158203125) + (_689.x * 7.0))) * ((0.0199999995529651641845703125 * Material.lookData[57].z) * Material.lookData[62].z));
            }
            else
            {
                _715 = _689;
            }
            bool _718 = Material.lookData[67].w > 0.5;
            float4 _726;
)msl")
        + std::string(R"msl(            if (_718)
            {
                _726 = lookImage_mask_texture.sample(lookSampler_mask_texture, _715);
            }
            else
            {
                _726 = float4(1.0);
            }
            float4 _737;
            if (Material.lookData[68].x > 0.5)
            {
                _737 = lookImage_mask2_texture.sample(lookSampler_mask2_texture, _715);
            }
            else
            {
                _737 = float4(1.0);
            }
            bool _746;
            if (Material.lookData[66].w > 0.5)
            {
                _746 = Material.lookData[22].x > 0.0;
            }
            else
            {
                _746 = false;
            }
            float3 _819;
            if (_746)
            {
                float4 _752 = lookImage_normal_texture.sample(lookSampler_normal_texture, _715);
                float3 _759 = ((_752.xyz * 2.0) - float3(1.0)) * float3(Material.lookData[22].x, Material.lookData[22].x, 1.0);
                float3 _768;
                if (Material.lookData[22].y > 0.5)
                {
                    float3 _767 = _759;
                    _767.y = -_759.y;
                    _768 = _767;
                }
                else
                {
                    _768 = _759;
                }
                float3 _773 = dfdx(_584);
                float3 _774 = dfdy(_584);
                float3 _787 = (cross(_774, _579) * dfdx(_715).x) + (cross(_579, _773) * dfdy(_715).x);
                float3 _793 = dfdx(_584);
                float3 _794 = dfdy(_584);
                float3 _807 = (cross(_794, _579) * dfdx(_715).y) + (cross(_579, _793) * dfdy(_715).y);
                _819 = fast::normalize((((_787 * (((dot(_579, cross(_773, _774)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_787, _787) + 9.9999999600419720025001879548654e-13))) * _768.x) - ((_807 * (((dot(_579, cross(_793, _794)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_807, _807) + 9.9999999600419720025001879548654e-13))) * _768.y)) + (_579 * precise::max(_768.z, 0.0500000007450580596923828125)));
            }
            else
            {
                _819 = _579;
            }
            bool _828;
            if (Material.lookData[67].x > 0.5)
            {
                _828 = Material.lookData[22].z > 0.0;
            }
            else
            {
                _828 = false;
            }
            float3 _904;
            if (_828)
            {
                float4 _837 = lookImage_detail_texture.sample(lookSampler_detail_texture, (_715 * Material.lookData[22].w));
                float3 _844 = ((_837.xyz * 2.0) - float3(1.0)) * float3(Material.lookData[22].z, Material.lookData[22].z, 1.0);
                float3 _853;
                if (Material.lookData[22].y > 0.5)
                {
                    float3 _852 = _844;
                    _852.y = -_844.y;
                    _853 = _852;
                }
                else
                {
                    _853 = _844;
                }
                float3 _858 = dfdx(_584);
                float3 _859 = dfdy(_584);
                float3 _872 = (cross(_859, _819) * dfdx(_715).x) + (cross(_819, _858) * dfdy(_715).x);
                float3 _878 = dfdx(_584);
                float3 _879 = dfdy(_584);
                float3 _892 = (cross(_879, _819) * dfdx(_715).y) + (cross(_819, _878) * dfdy(_715).y);
                _904 = fast::normalize((((_872 * (((dot(_819, cross(_858, _859)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_872, _872) + 9.9999999600419720025001879548654e-13))) * _853.x) - ((_892 * (((dot(_819, cross(_878, _879)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_892, _892) + 9.9999999600419720025001879548654e-13))) * _853.y)) + (_819 * precise::max(_853.z, 0.0500000007450580596923828125)));
            }
            else
            {
                _904 = _819;
            }
            float3 _909 = fast::normalize(mix(_904, _578, float3(Material.extra.z)));
            float _911 = fast::clamp(dot(_909, _580), 0.0, 1.0);
            float _919 = dot(_909, Material.cameraUp.xyz);
            float2 _920 = float2(dot(_909, Material.cameraRight.xyz), _919);
            float4 _924 = baseTexture.sample(baseSampler, _715);
            float4 _933;
            if (Material.switches.x > 0.5)
            {
                _933 = Material.color * _924;
            }
            else
            {
                _933 = Material.color;
            }
            float4 _963;
            if (_470)
            {
                _963 = _933 * _474;
            }
            else
            {
                float4 _961;
                if (Material.switches.y > 1.5)
                {
                    float3 _959 = _933.xyz + (_474.xyz * Material.shine.w);
                    _961 = float4(_959.x, _959.y, _959.z, _933.w);
                }
                else
                {
                    float4 _953;
                    if (Material.switches.y > 0.5)
                    {
                        float3 _951 = _933.xyz * mix(float3(1.0), _474.xyz, float3(fast::clamp(Material.shine.w, 0.0, 1.0)));
                        _953 = float4(_951.x, _951.y, _951.z, _933.w);
                    }
                    else
                    {
                        _953 = _933;
                    }
                    _961 = _953;
                }
                _963 = _961;
            }
            float4 _1006;
            if (Material.lookData[37].y > 0.0)
            {
                float _977;
                if (Material.lookData[37].z > 0.5)
                {
                    _977 = _584.y;
                }
                else
                {
                    _977 = _715.y;
                }
                float _983 = Material.lookData[38].x - Material.lookData[37].w;
                float _988 = fast::clamp((_977 - Material.lookData[37].w) / ((abs(_983) < 0.001000000047497451305389404296875) ? 0.001000000047497451305389404296875 : _983), 0.0, 1.0);
                float3 _1004 = _963.xyz * mix(float3(1.0), mix(Material.lookData[39].xyz, Material.lookData[40].xyz, float3((_988 * _988) * (3.0 - (2.0 * _988)))), float3(Material.lookData[37].y));
                _1006 = float4(_1004.x, _1004.y, _1004.z, _963.w);
            }
            else
            {
                _1006 = _963;
            }
            float4 _1111;
            if (Material.lookData[23].x > 0.0)
            {
                float2 _1014 = _715 * Material.lookData[23].y;
                float _1015 = _1014.x;
                float _1017 = _1014.y;
                float2 _1024 = fract(_1014) - float2(0.5);
                float _1034 = cos(_1024.x * 3.141590118408203125);
                float _1037 = cos(_1024.y * 3.141590118408203125);
                float2 _1045 = floor(_1014);
                float _1049 = floor((_1045.x * 10.0) + 0.5);
                float _1054 = _1049 - (floor((_1049 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1058 = floor((_1045.y * 10.0) + 0.5);
                float _1066 = ((34.0 * _1054) + 1.0) * _1054;
                float _1072 = (_1066 - (floor((_1066 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1058 - (floor((_1058 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1077 = _1072 - (floor((_1072 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1080 = ((34.0 * _1077) + 1.0) * _1077;
                float _1086 = (_1080 - (floor((_1080 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1054;
                float _1091 = _1086 - (floor((_1086 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1094 = ((34.0 * _1091) + 1.0) * _1091;
                float3 _1109 = _1006.xyz * (1.0 - (((((0.550000011920928955078125 - (0.449999988079071044921875 * mix(_1034 * (0.699999988079071044921875 + (0.300000011920928955078125 * _1037)), _1037 * (0.699999988079071044921875 + (0.300000011920928955078125 * _1034)), float(fract((floor(_1015) + floor(_1017)) * 0.5) < 0.25)))) + ((_1094 - (floor((_1094 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00034602076630108058452606201171875)) * 0.5) * Material.lookData[23].x) * fast::clamp(1.60000002384185791015625 - (2.0 * precise::max(fwidth(_1015), fwidth(_1017))), 0.0, 1.0)));
                _1111 = float4(_1109.x, _1109.y, _1109.z, _1006.w);
            }
            else
            {
                _1111 = _1006;
            }
            bool _1114 = Material.lookData[45].z > 0.0;
            bool _1120;
            if (_1114)
            {
                _1120 = Material.lookData[68].w < 0.5;
            }
            else
            {
                _1120 = false;
            }
            float4 _1133;
            if (_1120)
            {
                float3 _1131 = _1111.xyz * mix(float3(1.0), Material.lookData[46].xyz, float3(Material.lookData[45].z * _737.z));
                _1133 = float4(_1131.x, _1131.y, _1131.z, _1111.w);
            }
            else
            {
                _1133 = _1111;
            }
            bool _1139;
            if (_1114)
            {
                _1139 = Material.lookData[68].w > 0.5;
            }
            else
            {
                _1139 = false;
            }
            float4 _1152;
            if (_1139)
            {
                float3 _1150 = _1133.xyz * mix(float3(1.0), Material.lookData[46].xyz, float3(Material.lookData[45].z * _737.z));
                _1152 = float4(_1150.x, _1150.y, _1150.z, _1133.w);
            }
            else
            {
                _1152 = _1133;
            }
            float4 _1175;
            if (Material.lookData[50].x > 0.0)
            {
                float3 _1173 = mix(_1152.xyz, mix(Material.lookData[51].xyz, _1152.xyz * ((Material.lookData[51].xyz * 0.449999988079071044921875) + float3(0.550000011920928955078125)), float3(powr(_911 + 9.9999997473787516355514526367188e-05, Material.lookData[52].x) * 0.800000011920928955078125)), float3(Material.lookData[50].x));
                _1175 = float4(_1173.x, _1173.y, _1173.z, _1152.w);
            }
            else
            {
                _1175 = _1152;
            }
            bool _1178 = Material.lookData[45].x > 0.0;
            float4 _1188;
            if (_1178)
            {
                float3 _1186 = _1175.xyz * mix(float3(1.0), float3(0.86000001430511474609375, 0.829999983310699462890625, 0.819999992847442626953125), float3(Material.lookData[45].x * _726.x));
                _1188 = float4(_1186.x, _1186.y, _1186.z, _1175.w);
            }
            else
            {
                _1188 = _1175;
            }
            float _1189 = dot(_909, _578);
            float _1191 = (_1189 * 0.5) + 0.5;
            bool _1200;
            if (Material.lookData[69].x > 0.5)
            {
                _1200 = Material.lookData[63].z > 0.0;
            }
            else
            {
                _1200 = false;
            }
            float _1598;
            if (_1200)
            {
                float4 _1215 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, _715);
                float2 _1221 = float2(1.0 - _715.x, _715.y);
                float4 _1223 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, _1221);
                float _1224 = _1215.x;
                float _1226 = precise::max(_1224, _1215.y);
                float _1231 = precise::min(0.02999999932944774627685546875 + (Material.lookData[0].y * 0.17499999701976776123046875), 0.100000001490116119384765625);
                float _1237 = 1.0 / ((0.01200000010430812835693359375 + (Material.lookData[0].y * 0.1500000059604644775390625)) + (10.0 * (Material.lookData[0].y * Material.lookData[0].y)));
                float4 _1241;
                float4 _1244;
                float4 _1246;
                float4 _1248;
)msl")
        + std::string(R"msl(                _1241 = float4(0.001000000047497451305389404296875);
                _1244 = _1223 * 0.001000000047497451305389404296875;
                _1246 = float4(0.001000000047497451305389404296875);
                _1248 = _1215 * 0.001000000047497451305389404296875;
                float4 _1242;
                float4 _1245;
                float4 _1247;
                float4 _1249;
                for (int _1250 = 0; _1250 < 40; _1241 = _1242, _1244 = _1245, _1246 = _1247, _1248 = _1249, _1250++)
                {
                    float _1255 = float(_1250);
                    float _1256 = _1255 + 0.5;
                    float _1258 = _1255 * 2.399960041046142578125;
                    float2 _1264 = float2(cos(_1258), sin(_1258)) * (sqrt(_1256 * 0.02500000037252902984619140625) * _1231);
                    float _1268 = _1231 * 0.0949999988079071044921875;
                    float2 _1269 = float2(_1268, 0.0);
                    float2 _1270 = float2(0.0, _1268);
                    float4 _1272 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, (_715 + _1264), gradient2d(_1269, _1270));
                    float4 _1277 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, (_1221 + _1264), gradient2d(_1269, _1270));
                    float4 _1279 = (_1272 - _1215) * _1237;
                    float4 _1281 = (_1277 - _1223) * _1237;
                    float4 _1285 = fast::clamp(float4(1.0) - ((_1279 * _1279) * 0.25), float4(0.0), float4(1.0));
                    float4 _1289 = fast::clamp(float4(1.0) - ((_1281 * _1281) * 0.25), float4(0.0), float4(1.0));
                    float _1291 = exp(_1256 * (-0.0500000007450580596923828125));
                    bool _1294 = Material.lookData[63].w > 3.5;
                    bool _1298;
                    if (_1294)
                    {
                        _1298 = Material.lookData[63].w < 4.5;
                    }
                    else
                    {
                        _1298 = false;
                    }
                    float _1308;
                    if (_1298)
                    {
                        _1308 = _1272.w;
                    }
                    else
                    {
                        _1308 = precise::max(precise::max(_1272.x, _1272.y), _1272.z);
                    }
                    bool _1314;
                    if (_1294)
                    {
                        _1314 = Material.lookData[63].w < 4.5;
                    }
                    else
                    {
                        _1314 = false;
                    }
                    float _1324;
                    if (_1314)
                    {
                        _1324 = _1277.w;
                    }
                    else
                    {
                        _1324 = precise::max(precise::max(_1277.x, _1277.y), _1277.z);
                    }
                    float4 _1329 = _1285 * (_1285 * (_1291 * fast::clamp(_1308 * 40.0, 0.0, 1.0)));
                    float4 _1332 = _1289 * (_1289 * (_1291 * fast::clamp(_1324 * 40.0, 0.0, 1.0)));
                    _1249 = _1248 + (_1272 * _1329);
                    _1247 = _1246 + _1329;
                    _1245 = _1244 + (_1277 * _1332);
                    _1242 = _1241 + _1332;
                }
                float4 _1335 = _1248 / _1246;
                float4 _1336 = _1244 / _1241;
                float _1337 = dot(_578, Material.headUp.xyz);
                float _1338 = dot(_578, Material.headRight.xyz);
                float _1344 = fast::clamp(((_1338 / Material.lookData[64].w) * 0.5) + 0.5, 0.0, 1.0);
                float _1351;
                if (Material.lookData[64].y > 0.5)
                {
                    _1351 = 1.0 - _1344;
                }
                else
                {
                    _1351 = _1344;
                }
                float _1352 = _1335.x;
                float _1353 = _1335.y;
                float _1411;
                float _1412;
                float _1413;
                if (Material.lookData[63].w > 4.5)
                {
                    _1411 = precise::max(_1226, precise::max(_1223.x, _1223.y));
                    _1412 = (_1336.x + _1336.y) * 0.5;
                    _1413 = (_1352 + _1353) * 0.5;
                }
                else
                {
                    float _1398;
                    float _1399;
                    float _1400;
                    if (Material.lookData[63].w > 3.5)
                    {
                        _1398 = precise::max(_1215.w, _1223.w);
                        _1399 = _1336.w;
                        _1400 = _1335.w;
                    }
                    else
                    {
                        float _1390;
                        float _1391;
                        float _1392;
                        if (Material.lookData[63].w > 2.5)
                        {
                            float _1387 = fast::clamp((dot(_584 - Material.headCenter.xyz, Material.headRight.xyz) * 20.0) + 0.5, 0.0, 1.0);
                            _1390 = _1226;
                            _1391 = mix(_1353, _1352, _1387);
                            _1392 = mix(_1352, _1353, _1387);
                        }
                        else
                        {
                            bool _1372;
                            if (Material.lookData[63].w > 0.5)
                            {
                                _1372 = Material.lookData[63].w < 1.5;
                            }
                            else
                            {
                                _1372 = false;
                            }
                            float _1378;
                            float _1379;
                            if (_1372)
                            {
                                _1378 = precise::max(_1224, _1223.x);
                                _1379 = _1336.x;
                            }
                            else
                            {
                                _1378 = _1226;
                                _1379 = _1353;
                            }
                            _1390 = _1378;
                            _1391 = _1379;
                            _1392 = _1352;
                        }
                        _1398 = _1390;
                        _1399 = _1391;
                        _1400 = _1392;
                    }
                    _1411 = _1398;
                    _1412 = _1399;
                    _1413 = _1400;
                }
                bool _1416 = Material.lookData[64].x > 1.5;
                float _1434;
                if (_1416)
                {
                    _1434 = acos(fast::clamp((2.0 * _1413) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                }
                else
                {
                    float _1428;
                    if (Material.lookData[64].x > 0.5)
                    {
                        _1428 = acos(fast::clamp(1.0 - (2.0 * _1413), -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        _1428 = _1413;
                    }
                    _1434 = _1428;
                }
                float _1435 = _1434 * 40.0;
                float _1461;
                if (_1416)
                {
                    _1461 = acos(fast::clamp((2.0 * _1412) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                }
                else
                {
                    float _1455;
                    if (Material.lookData[64].x > 0.5)
                    {
                        _1455 = acos(fast::clamp(1.0 - (2.0 * _1412), -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        _1455 = _1412;
                    }
                    _1461 = _1455;
                }
                float _1462 = _1461 * 40.0;
                float3 _1473 = _578 - (Material.headUp.xyz * _1337);
                float _1474 = length(_1473);
                float _1487 = (mix((_1434 + (0.5 * fast::clamp(_1435 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _1435, 0.0, 1.0)), (_1461 + (0.5 * fast::clamp(_1462 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _1462, 0.0, 1.0)), _1351) - ((acos(fast::clamp(dot(_1473, Material.headFront.xyz) / precise::max(_1474, 9.9999997473787516355514526367188e-05), -1.0, 1.0)) * 0.3183098733425140380859375) * fast::clamp(_1474 * 20.0, 0.0, 1.0))) - Material.lookData[64].z;
                float _1584;
                if (Material.lookData[65].x > 0.0)
                {
                    bool _1497;
                    if (Material.lookData[63].w > 1.5)
                    {
                        _1497 = Material.lookData[63].w < 2.5;
                    }
                    else
                    {
                        _1497 = false;
                    }
                    float _1498 = float(_1497);
                    float _1504 = _1335.w;
                    float _1522;
                    if (_1416)
                    {
                        _1522 = acos(fast::clamp((2.0 * _1504) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        float _1516;
                        if (Material.lookData[64].x > 0.5)
                        {
                            _1516 = acos(fast::clamp(1.0 - (2.0 * _1504), -1.0, 1.0)) * 0.3183098733425140380859375;
                        }
                        else
                        {
                            _1516 = _1504;
                        }
                        _1522 = _1516;
                    }
                    float _1523 = _1522 * 40.0;
                    float _1532 = _1335.z;
                    float _1550;
                    if (_1416)
                    {
                        _1550 = acos(fast::clamp((2.0 * _1532) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        float _1544;
                        if (Material.lookData[64].x > 0.5)
                        {
                            _1544 = acos(fast::clamp(1.0 - (2.0 * _1532), -1.0, 1.0)) * 0.3183098733425140380859375;
                        }
                        else
                        {
                            _1544 = _1532;
                        }
                        _1550 = _1544;
                    }
                    float _1551 = _1550 * 40.0;
                    float3 _1562 = _578 - (Material.headRight.xyz * _1338);
                    float _1563 = length(_1562);
                    _1584 = mix(_1487, precise::min(_1487, (mix((_1522 + (0.5 * fast::clamp(_1523 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _1523, 0.0, 1.0)), (_1550 + (0.5 * fast::clamp(_1551 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _1551, 0.0, 1.0)), mix(1.0, fast::clamp(((_1337 / Material.lookData[64].w) * 0.5) + 0.5, 0.0, 1.0), _1498)) - ((acos(fast::clamp(dot(_1562, Material.headFront.xyz) / precise::max(_1563, 9.9999997473787516355514526367188e-05), -1.0, 1.0)) * 0.3183098733425140380859375) * fast::clamp(_1563 * 20.0, 0.0, 1.0))) - Material.lookData[64].z), (mix(fast::clamp(_1337, 0.0, 1.0), 1.0, _1498) * fast::clamp(1.0 - abs(_1338), 0.0, 1.0)) * Material.lookData[65].x);
                }
                else
                {
                    _1584 = _1487;
                }
                float _1595;
                if (Material.lookData[65].y > 0.5)
                {
                    _1595 = Material.lookData[63].z * fast::clamp(_1411 * 40.0, 0.0, 1.0);
                }
                else
                {
                    _1595 = Material.lookData[63].z;
                }
)msl")
        + std::string(R"msl(                _1598 = mix(_1191, 0.5 + _1584, _1595);
            }
            else
            {
                _1598 = _1191;
            }
            bool _1604;
            if (_718)
            {
                _1604 = Material.lookData[23].z > 0.0;
            }
            else
            {
                _1604 = false;
            }
            float4 _1623;
            float _1624;
            if (_1604)
            {
                float3 _1621 = _1188.xyz * mix(1.0, 0.5 + (0.5 * _726.z), Material.lookData[23].z * Material.lookData[23].w);
                _1623 = float4(_1621.x, _1621.y, _1621.z, _1188.w);
                _1624 = _1598 - (((1.0 - _726.z) * 0.60000002384185791015625) * Material.lookData[23].z);
            }
            else
            {
                _1623 = _1188;
                _1624 = _1598;
            }
            float _1645;
            if (Material.lookData[20].z > 0.0)
            {
                _1645 = mix(Material.shade.y, Material.lookData[19].y, fast::clamp(1.10000002384185791015625 - ((length(fwidth(_909)) / precise::max(length(fwidth(_584)), 9.9999997473787516355514526367188e-06)) * 0.300000011920928955078125), 0.0, 1.0) * Material.lookData[20].z);
            }
            else
            {
                _1645 = Material.shade.y;
            }
            float _2137;
            if (Material.lookData[20].x > 0.0)
            {
                float2 _1653 = _715 * Material.lookData[20].y;
                float2 _1654 = _1653 + float2(3.099999904632568359375, 7.69999980926513671875);
                float2 _1655 = floor(_1654);
                float2 _1656 = _1654 - _1655;
                float2 _1660 = (_1656 * _1656) * (float2(3.0) - (_1656 * 2.0));
                float _1664 = floor((_1655.x * 10.0) + 0.5);
                float _1669 = _1664 - (floor((_1664 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1673 = floor((_1655.y * 10.0) + 0.5);
                float _1681 = ((34.0 * _1669) + 1.0) * _1669;
                float _1687 = (_1681 - (floor((_1681 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1673 - (floor((_1673 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1692 = _1687 - (floor((_1687 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1695 = ((34.0 * _1692) + 1.0) * _1692;
                float _1701 = (_1695 - (floor((_1695 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1669;
                float _1706 = _1701 - (floor((_1701 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1709 = ((34.0 * _1706) + 1.0) * _1706;
                float2 _1716 = _1655 + float2(1.0, 0.0);
                float _1720 = floor((_1716.x * 10.0) + 0.5);
                float _1725 = _1720 - (floor((_1720 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1729 = floor((_1716.y * 10.0) + 0.5);
                float _1737 = ((34.0 * _1725) + 1.0) * _1725;
                float _1743 = (_1737 - (floor((_1737 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1729 - (floor((_1729 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1748 = _1743 - (floor((_1743 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1751 = ((34.0 * _1748) + 1.0) * _1748;
                float _1757 = (_1751 - (floor((_1751 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1725;
                float _1762 = _1757 - (floor((_1757 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1765 = ((34.0 * _1762) + 1.0) * _1762;
                float _1772 = _1660.x;
                float2 _1774 = _1655 + float2(0.0, 1.0);
                float _1778 = floor((_1774.x * 10.0) + 0.5);
                float _1783 = _1778 - (floor((_1778 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1787 = floor((_1774.y * 10.0) + 0.5);
                float _1795 = ((34.0 * _1783) + 1.0) * _1783;
                float _1801 = (_1795 - (floor((_1795 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1787 - (floor((_1787 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1806 = _1801 - (floor((_1801 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1809 = ((34.0 * _1806) + 1.0) * _1806;
                float _1815 = (_1809 - (floor((_1809 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1783;
                float _1820 = _1815 - (floor((_1815 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1823 = ((34.0 * _1820) + 1.0) * _1820;
                float2 _1830 = _1655 + float2(1.0);
                float _1834 = floor((_1830.x * 10.0) + 0.5);
                float _1839 = _1834 - (floor((_1834 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1843 = floor((_1830.y * 10.0) + 0.5);
                float _1851 = ((34.0 * _1839) + 1.0) * _1839;
                float _1857 = (_1851 - (floor((_1851 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1843 - (floor((_1843 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1862 = _1857 - (floor((_1857 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1865 = ((34.0 * _1862) + 1.0) * _1862;
                float _1871 = (_1865 - (floor((_1865 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1839;
                float _1876 = _1871 - (floor((_1871 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1879 = ((34.0 * _1876) + 1.0) * _1876;
                float2 _1891 = (_1653 * 2.7000000476837158203125) + float2(5.30000019073486328125, 2.900000095367431640625);
                float2 _1892 = floor(_1891);
                float2 _1893 = _1891 - _1892;
                float2 _1897 = (_1893 * _1893) * (float2(3.0) - (_1893 * 2.0));
                float _1901 = floor((_1892.x * 10.0) + 0.5);
                float _1906 = _1901 - (floor((_1901 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1910 = floor((_1892.y * 10.0) + 0.5);
                float _1918 = ((34.0 * _1906) + 1.0) * _1906;
                float _1924 = (_1918 - (floor((_1918 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1910 - (floor((_1910 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1929 = _1924 - (floor((_1924 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1932 = ((34.0 * _1929) + 1.0) * _1929;
                float _1938 = (_1932 - (floor((_1932 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1906;
                float _1943 = _1938 - (floor((_1938 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1946 = ((34.0 * _1943) + 1.0) * _1943;
                float2 _1953 = _1892 + float2(1.0, 0.0);
                float _1957 = floor((_1953.x * 10.0) + 0.5);
                float _1962 = _1957 - (floor((_1957 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1966 = floor((_1953.y * 10.0) + 0.5);
                float _1974 = ((34.0 * _1962) + 1.0) * _1962;
                float _1980 = (_1974 - (floor((_1974 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1966 - (floor((_1966 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1985 = _1980 - (floor((_1980 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1988 = ((34.0 * _1985) + 1.0) * _1985;
                float _1994 = (_1988 - (floor((_1988 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1962;
                float _1999 = _1994 - (floor((_1994 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2002 = ((34.0 * _1999) + 1.0) * _1999;
                float _2009 = _1897.x;
                float2 _2011 = _1892 + float2(0.0, 1.0);
                float _2015 = floor((_2011.x * 10.0) + 0.5);
                float _2020 = _2015 - (floor((_2015 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2024 = floor((_2011.y * 10.0) + 0.5);
                float _2032 = ((34.0 * _2020) + 1.0) * _2020;
                float _2038 = (_2032 - (floor((_2032 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2024 - (floor((_2024 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2043 = _2038 - (floor((_2038 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2046 = ((34.0 * _2043) + 1.0) * _2043;
                float _2052 = (_2046 - (floor((_2046 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2020;
                float _2057 = _2052 - (floor((_2052 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2060 = ((34.0 * _2057) + 1.0) * _2057;
                float2 _2067 = _1892 + float2(1.0);
                float _2071 = floor((_2067.x * 10.0) + 0.5);
                float _2076 = _2071 - (floor((_2071 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2080 = floor((_2067.y * 10.0) + 0.5);
                float _2088 = ((34.0 * _2076) + 1.0) * _2076;
                float _2094 = (_2088 - (floor((_2088 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2080 - (floor((_2080 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2099 = _2094 - (floor((_2094 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2102 = ((34.0 * _2099) + 1.0) * _2099;
                float _2108 = (_2102 - (floor((_2102 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2076;
                float _2113 = _2108 - (floor((_2108 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2116 = ((34.0 * _2113) + 1.0) * _2113;
                float _2129 = ((mix(mix((_1709 - (floor((_1709 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_1765 - (floor((_1765 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1772), mix((_1823 - (floor((_1823 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_1879 - (floor((_1879 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1772), _1660.y) * 0.64999997615814208984375) + (mix(mix((_1946 - (floor((_1946 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_2002 - (floor((_2002 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _2009), mix((_2060 - (floor((_2060 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_2116 - (floor((_2116 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _2009), _1897.y) * 0.3499999940395355224609375)) - (Material.lookData[20].x * 0.579999983310699462890625);
                _2137 = mix(1.0, smoothstep(0.0, 1.0, fast::clamp((_2129 * 4.0) + 0.5, 0.0, 1.0)), fast::clamp(Material.lookData[20].x * 4.0, 0.0, 1.0));
            }
            else
            {
                _2137 = 1.0;
            }
            float _2626;
            if (Material.lookData[19].z > 0.0)
            {
                float2 _2145 = _715 * Material.lookData[19].w;
                float2 _2146 = floor(_2145);
                float2 _2147 = _2145 - _2146;
                float2 _2151 = (_2147 * _2147) * (float2(3.0) - (_2147 * 2.0));
                float _2155 = floor((_2146.x * 10.0) + 0.5);
                float _2160 = _2155 - (floor((_2155 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2164 = floor((_2146.y * 10.0) + 0.5);
                float _2172 = ((34.0 * _2160) + 1.0) * _2160;
)msl")
        + std::string(R"msl(                float _2178 = (_2172 - (floor((_2172 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2164 - (floor((_2164 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2183 = _2178 - (floor((_2178 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2186 = ((34.0 * _2183) + 1.0) * _2183;
                float _2192 = (_2186 - (floor((_2186 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2160;
                float _2197 = _2192 - (floor((_2192 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2200 = ((34.0 * _2197) + 1.0) * _2197;
                float2 _2207 = _2146 + float2(1.0, 0.0);
                float _2211 = floor((_2207.x * 10.0) + 0.5);
                float _2216 = _2211 - (floor((_2211 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2220 = floor((_2207.y * 10.0) + 0.5);
                float _2228 = ((34.0 * _2216) + 1.0) * _2216;
                float _2234 = (_2228 - (floor((_2228 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2220 - (floor((_2220 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2239 = _2234 - (floor((_2234 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2242 = ((34.0 * _2239) + 1.0) * _2239;
                float _2248 = (_2242 - (floor((_2242 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2216;
                float _2253 = _2248 - (floor((_2248 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2256 = ((34.0 * _2253) + 1.0) * _2253;
                float _2263 = _2151.x;
                float2 _2265 = _2146 + float2(0.0, 1.0);
                float _2269 = floor((_2265.x * 10.0) + 0.5);
                float _2274 = _2269 - (floor((_2269 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2278 = floor((_2265.y * 10.0) + 0.5);
                float _2286 = ((34.0 * _2274) + 1.0) * _2274;
                float _2292 = (_2286 - (floor((_2286 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2278 - (floor((_2278 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2297 = _2292 - (floor((_2292 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2300 = ((34.0 * _2297) + 1.0) * _2297;
                float _2306 = (_2300 - (floor((_2300 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2274;
                float _2311 = _2306 - (floor((_2306 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2314 = ((34.0 * _2311) + 1.0) * _2311;
                float2 _2321 = _2146 + float2(1.0);
                float _2325 = floor((_2321.x * 10.0) + 0.5);
                float _2330 = _2325 - (floor((_2325 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2334 = floor((_2321.y * 10.0) + 0.5);
                float _2342 = ((34.0 * _2330) + 1.0) * _2330;
                float _2348 = (_2342 - (floor((_2342 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2334 - (floor((_2334 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2353 = _2348 - (floor((_2348 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2356 = ((34.0 * _2353) + 1.0) * _2353;
                float _2362 = (_2356 - (floor((_2356 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2330;
                float _2367 = _2362 - (floor((_2362 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2370 = ((34.0 * _2367) + 1.0) * _2367;
                float2 _2382 = (_2145 * 2.2999999523162841796875) + float2(5.19999980926513671875, 1.2999999523162841796875);
                float2 _2383 = floor(_2382);
                float2 _2384 = _2382 - _2383;
                float2 _2388 = (_2384 * _2384) * (float2(3.0) - (_2384 * 2.0));
                float _2392 = floor((_2383.x * 10.0) + 0.5);
                float _2397 = _2392 - (floor((_2392 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2401 = floor((_2383.y * 10.0) + 0.5);
                float _2409 = ((34.0 * _2397) + 1.0) * _2397;
                float _2415 = (_2409 - (floor((_2409 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2401 - (floor((_2401 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2420 = _2415 - (floor((_2415 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2423 = ((34.0 * _2420) + 1.0) * _2420;
                float _2429 = (_2423 - (floor((_2423 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2397;
                float _2434 = _2429 - (floor((_2429 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2437 = ((34.0 * _2434) + 1.0) * _2434;
                float2 _2444 = _2383 + float2(1.0, 0.0);
                float _2448 = floor((_2444.x * 10.0) + 0.5);
                float _2453 = _2448 - (floor((_2448 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2457 = floor((_2444.y * 10.0) + 0.5);
                float _2465 = ((34.0 * _2453) + 1.0) * _2453;
                float _2471 = (_2465 - (floor((_2465 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2457 - (floor((_2457 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2476 = _2471 - (floor((_2471 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2479 = ((34.0 * _2476) + 1.0) * _2476;
                float _2485 = (_2479 - (floor((_2479 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2453;
                float _2490 = _2485 - (floor((_2485 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2493 = ((34.0 * _2490) + 1.0) * _2490;
                float _2500 = _2388.x;
                float2 _2502 = _2383 + float2(0.0, 1.0);
                float _2506 = floor((_2502.x * 10.0) + 0.5);
                float _2511 = _2506 - (floor((_2506 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2515 = floor((_2502.y * 10.0) + 0.5);
                float _2523 = ((34.0 * _2511) + 1.0) * _2511;
                float _2529 = (_2523 - (floor((_2523 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2515 - (floor((_2515 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2534 = _2529 - (floor((_2529 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2537 = ((34.0 * _2534) + 1.0) * _2534;
                float _2543 = (_2537 - (floor((_2537 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2511;
                float _2548 = _2543 - (floor((_2543 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2551 = ((34.0 * _2548) + 1.0) * _2548;
                float2 _2558 = _2383 + float2(1.0);
                float _2562 = floor((_2558.x * 10.0) + 0.5);
                float _2567 = _2562 - (floor((_2562 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2571 = floor((_2558.y * 10.0) + 0.5);
                float _2579 = ((34.0 * _2567) + 1.0) * _2567;
                float _2585 = (_2579 - (floor((_2579 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2571 - (floor((_2571 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2590 = _2585 - (floor((_2585 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2593 = ((34.0 * _2590) + 1.0) * _2590;
                float _2599 = (_2593 - (floor((_2593 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2567;
                float _2604 = _2599 - (floor((_2599 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2607 = ((34.0 * _2604) + 1.0) * _2604;
                float _2621 = ((mix(mix((_2200 - (floor((_2200 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_2256 - (floor((_2256 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _2263), mix((_2314 - (floor((_2314 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_2370 - (floor((_2370 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _2263), _2151.y) * 0.699999988079071044921875) + (mix(mix((_2437 - (floor((_2437 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_2493 - (floor((_2493 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _2500), mix((_2551 - (floor((_2551 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_2607 - (floor((_2607 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _2500), _2388.y) * 0.300000011920928955078125)) - 0.36000001430511474609375;
                _2626 = mix(_1645, Material.lookData[19].y, fast::clamp(_2621 * 3.599999904632568359375, 0.0, 1.0) * Material.lookData[19].z);
            }
            else
            {
                _2626 = _1645;
            }
            float _2640;
            if (Material.lookData[66].y > 0.5)
            {
                _2640 = mix(_2626, Material.lookData[19].y, lookImage_soft_texture.sample(lookSampler_soft_texture, _715).x);
            }
            else
            {
                _2640 = _2626;
            }
            float _2647 = fast::clamp(((_1624 - Material.shade.x) / (_2640 + 0.001000000047497451305389404296875)) + 0.5, 0.0, 1.0);
            bool _2654 = Material.lookData[65].z > 0.5;
            float _2707;
            if (_2654)
            {
                uint2 _2659 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                uint _2660 = _2659.x;
                uint _2661 = _2659.y;
                float2 _2667 = float2(fast::clamp(_1624, 0.0, 1.0) * float(_2660), 0.5 * float(_2661)) - float2(0.5);
                float2 _2668 = floor(_2667);
                float2 _2669 = _2667 - _2668;
                int2 _2673 = int2(int(_2660), int(_2661)) - int2(1);
                int2 _2674 = int2(_2668);
                int2 _2675 = clamp(_2674, int2(0), _2673);
                int2 _2677 = clamp(_2674 + int2(1), int2(0), _2673);
                int _2678 = _2675.x;
                int _2685 = _2677.x;
                float _2691 = _2669.x;
                _2707 = mix(mix(lookImage_hint_texture.read(uint2(int3(_2678, _2675.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_2685, _2675.y, 0).xy), 0).x, _2691), mix(lookImage_hint_texture.read(uint2(int3(_2678, _2677.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_2685, _2677.y, 0).xy), 0).x, _2691), _2669.y);
            }
            else
            {
                _2707 = (_2647 * _2647) * (3.0 - (2.0 * _2647));
            }
            float _2745;
            if (Material.lookData[20].w > 0.0)
            {
                bool _2715 = Material.lookData[21].x > 0.5;
                float _2731;
                if (_2715)
                {
                    _2731 = (_1624 - Material.lookData[0].x) / Material.lookData[21].y;
                }
                else
                {
                    _2731 = (Material.lookData[0].x - _1624) / Material.lookData[21].y;
                }
                float _2732 = fast::clamp(_2731, 0.0, 1.0);
                float _2736 = (_2732 * _2732) * (3.0 - (2.0 * _2732));
                float _2744;
                if (_2715)
                {
                    _2744 = _2707 * mix(1.0, _2736, Material.lookData[20].w);
                }
                else
                {
                    _2744 = precise::max(_2707, _2736 * Material.lookData[20].w);
                }
                _2745 = _2744;
            }
            else
)msl")
        + std::string(R"msl(            {
                _2745 = _2707;
            }
            bool _2754;
            if (Material.lookData[66].x > 0.5)
            {
                _2754 = Material.lookData[21].z > 0.0;
            }
            else
            {
                _2754 = false;
            }
            float _2769;
            float _2770;
            if (_2754)
            {
                float _2764 = lookImage_paint_texture.sample(lookSampler_paint_texture, _715).x * Material.lookData[21].z;
                float _2765 = 1.0 - _2764;
                _2769 = (1.60000002384185791015625 * _2764) * _2765;
                _2770 = precise::min(_2745, _2765);
            }
            else
            {
                _2769 = 0.0;
                _2770 = _2745;
            }
            float4 _2777 = Material.lightMatrix * float4(_584, 1.0);
            float _2778 = _2777.w;
            float4 _2783 = _2777 / float4((abs(_2778) > 9.9999999747524270787835121154785e-07) ? _2778 : 1.0);
            float2 _2789 = float2(1.0 + _2783.x, 1.0 - _2783.y) * 0.5;
            float _2790 = _2783.z;
            float2 _2791 = dfdx(_2789);
            float2 _2792 = dfdy(_2789);
            float _2793 = dfdx(_2790);
            float _2794 = dfdy(_2790);
            float _2795 = _2791.x;
            float _2796 = _2792.y;
            float _2798 = _2791.y;
            float _2799 = _2792.x;
            float _2801 = (_2795 * _2796) - (_2798 * _2799);
            float2 _2816;
            if (abs(_2801) > 9.9999998245167004418121337039338e-15)
            {
                _2816 = float2((_2793 * _2796) - (_2798 * _2794), (_2795 * _2794) - (_2799 * _2793)) / float2(_2801);
            }
            else
            {
                _2816 = float2(0.0);
            }
            float2 _2831 = float2(dot(_584, Material.fakeU.xyz) + Material.fakeU.w, dot(_584, Material.fakeV.xyz) + Material.fakeV.w);
            float _2844 = (dot(_584, Material.fakeD.xyz) + Material.fakeD.w) - (Material.lookData[14].y * Material.fakeFront.w);
            float2 _2845 = dfdx(_2831);
            float2 _2846 = dfdy(_2831);
            float _2847 = dfdx(_2844);
            float _2848 = dfdy(_2844);
            float _2849 = _2845.x;
            float _2850 = _2846.y;
            float _2852 = _2845.y;
            float _2853 = _2846.x;
            float _2855 = (_2849 * _2850) - (_2852 * _2853);
            float2 _2870;
            if (abs(_2855) > 9.9999998245167004418121337039338e-15)
            {
                _2870 = float2((_2847 * _2850) - (_2852 * _2848), (_2849 * _2848) - (_2853 * _2847)) / float2(_2855);
            }
            else
            {
                _2870 = float2(0.0);
            }
            float2 _2872 = fast::clamp(_2870, float2(-4.0), float2(4.0)) * float2(0.000244140625);
            bool _2881;
            if (Material.shadowInfo.x > 0.5)
            {
                _2881 = Material.shadowInfo.y > 0.5;
            }
            else
            {
                _2881 = false;
            }
            bool _2887;
            if (_2881)
            {
                _2887 = Material.lookData[4].w > 0.0;
            }
            else
            {
                _2887 = false;
            }
            float _3196;
            float _3197;
            if (_2887)
            {
                float4 _2893 = _2777 / float4(_2778);
                float2 _2899 = float2(1.0 + _2893.x, 1.0 - _2893.y) * 0.5;
                bool _2902 = any(fast::clamp(_2899, float2(0.0), float2(1.0)) != _2899);
                bool _2904 = Material.shadowInfo.x > 1.5;
                float _2910;
                if (_2904)
                {
                    _2910 = 8000.0 * _2899.y;
                }
                else
                {
                    _2910 = 1500.0;
                }
                float _3096;
                if (Material.lookData[21].w > 0.0)
                {
                    float _2965;
                    float _2968;
                    _2965 = 0.0;
                    _2968 = 0.0;
                    for (int _2970 = 0; _2970 < 12; )
                    {
                        float2 _2983 = ((_2899 + (_425[_2970] * (0.006000000052154064178466796875 * Material.lookData[21].w))) * Material.shadowInfo.z) - float2(0.5);
                        float2 _2984 = floor(_2983);
                        float2 _2985 = _2983 - _2984;
                        int2 _2988 = int2(_2984);
                        int2 _2989 = int2(int(Material.shadowInfo.z) - 1);
                        int2 _2990 = clamp(_2988, int2(0), _2989);
                        int2 _2992 = clamp(_2988 + int2(1), int2(0), _2989);
                        int _2993 = _2990.x;
                        int _3000 = _2992.x;
                        float _3006 = _2985.x;
                        float _3022 = _2893.z - mix(mix(shadowMap.read(uint2(int3(_2993, _2990.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3000, _2990.y, 0).xy), 0).x, _3006), mix(shadowMap.read(uint2(int3(_2993, _2992.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3000, _2992.y, 0).xy), 0).x, _3006), _2985.y);
                        float _3025 = float((_3022 * _2910) > 0.300000011920928955078125);
                        _2965 += _3025;
                        _2968 += (_3022 * _3025);
                        _2970++;
                        continue;
                    }
                    float _3033 = ((fast::clamp((_2968 / precise::max(_2965, 1.0)) * 120.0, 0.0, 1.0) * 0.006000000052154064178466796875) * Material.lookData[21].w) + 0.00025000001187436282634735107421875;
                    float _3035;
                    _3035 = 0.0;
                    for (int _3038 = 0; _3038 < 12; )
                    {
                        float2 _3050 = ((_2899 + (_425[_3038] * _3033)) * Material.shadowInfo.z) - float2(0.5);
                        float2 _3051 = floor(_3050);
                        float2 _3052 = _3050 - _3051;
                        int2 _3055 = int2(_3051);
                        int2 _3056 = int2(int(Material.shadowInfo.z) - 1);
                        int2 _3057 = clamp(_3055, int2(0), _3056);
                        int2 _3059 = clamp(_3055 + int2(1), int2(0), _3056);
                        int _3060 = _3057.x;
                        int _3067 = _3059.x;
                        float _3073 = _3052.x;
                        _3035 += ((1.0 - fast::clamp((precise::max(_2893.z - mix(mix(shadowMap.read(uint2(int3(_3060, _3057.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3067, _3057.y, 0).xy), 0).x, _3073), mix(shadowMap.read(uint2(int3(_3060, _3059.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3067, _3059.y, 0).xy), 0).x, _3073), _3052.y), 0.0) * _2910) - 0.300000011920928955078125, 0.0, 1.0)) * 0.083333335816860198974609375);
                        _3038++;
                        continue;
                    }
                    _3096 = _3035;
                }
                else
                {
                    float2 _2919 = (_2899 * Material.shadowInfo.z) - float2(0.5);
                    float2 _2920 = floor(_2919);
                    float2 _2921 = _2919 - _2920;
                    int2 _2924 = int2(_2920);
                    int2 _2925 = int2(int(Material.shadowInfo.z) - 1);
                    int2 _2926 = clamp(_2924, int2(0), _2925);
                    int2 _2928 = clamp(_2924 + int2(1), int2(0), _2925);
                    int _2929 = _2926.x;
                    int _2936 = _2928.x;
                    float _2942 = _2921.x;
                    _3096 = 1.0 - fast::clamp((precise::max(_2893.z - mix(mix(shadowMap.read(uint2(int3(_2929, _2926.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_2936, _2926.y, 0).xy), 0).x, _2942), mix(shadowMap.read(uint2(int3(_2929, _2928.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_2936, _2928.y, 0).xy), 0).x, _2942), _2921.y), 0.0) * _2910) - 0.300000011920928955078125, 0.0, 1.0);
                }
                bool _3097 = false;
                bool _3098 = true;
                float _3195;
                if (Material.sss.x > 0.0)
                {
                    float _3118 = ((0.0199999995529651641845703125 * Material.sss.y) * (1.0 + (14.0 * Material.sss.w))) + (0.0030000000260770320892333984375 * Material.lookData[21].w);
                    float _3194;
                    do
                    {
                        if (_2902)
                        {
                            _3194 = 1.0;
                            break;
                        }
                        float _3128;
                        if (_2904)
                        {
                            _3128 = 8000.0 * _2899.y;
                        }
                        else
                        {
                            _3128 = 1500.0;
                        }
                        float _3130;
                        _3130 = 0.0;
                        for (int _3133 = 0; _3133 < 24; )
                        {
                            float2 _3139 = _426[_3133] * _3118;
                            float2 _3148 = ((_2899 + _3139) * Material.shadowInfo.z) - float2(0.5);
                            float2 _3149 = floor(_3148);
                            float2 _3150 = _3148 - _3149;
                            int2 _3153 = int2(_3149);
                            int2 _3154 = int2(int(Material.shadowInfo.z) - 1);
                            int2 _3155 = clamp(_3153, int2(0), _3154);
                            int2 _3157 = clamp(_3153 + int2(1), int2(0), _3154);
                            int _3158 = _3155.x;
                            int _3165 = _3157.x;
                            float _3171 = _3150.x;
                            _3130 += (1.0 - fast::clamp((precise::max((_2893.z + fast::clamp(dot(_3139, _2816), -0.0040000001899898052215576171875, 0.0040000001899898052215576171875)) - mix(mix(shadowMap.read(uint2(int3(_3158, _3155.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3165, _3155.y, 0).xy), 0).x, _3171), mix(shadowMap.read(uint2(int3(_3158, _3157.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3165, _3157.y, 0).xy), 0).x, _3171), _3150.y), 0.0) * _3128) - 0.300000011920928955078125, 0.0, 1.0));
                            _3133++;
                            continue;
                        }
                        _3194 = _3130 * 0.0416666679084300994873046875;
                        break;
                    } while(false);
                    _3195 = _3194;
                }
                else
                {
                    _3195 = 1.0;
                }
                _3196 = _3195;
                _3197 = mix(1.0, (!_2902) ? _3096 : 1.0, Material.lookData[4].w);
            }
            else
            {
                _3196 = 1.0;
                _3197 = 1.0;
            }
            float _3198 = precise::min(_2770, _3197);
            bool _3207;
            if (Material.through.w > 0.5)
            {
                _3207 = Material.lookData[13].y > 0.0;
            }
            else
            {
                _3207 = false;
            }
            float _3441;
            float _3442;
            float _3443;
            float _3444;
            if (_3207)
            {
                float2 _3223 = _2831 * 4096.0;
                float _3226 = Material.lookData[14].x * 48.0;
                uint2 _3228 = uint2(fakeMap.get_width(), fakeMap.get_height());
                int2 _3235 = int2(int(_3228.x) - 1, int(_3228.y) - 1);
                float2 _3236 = _3223 - float2(0.5);
                float2 _3237 = floor(_3236);
                float2 _3238 = _3236 - _3237;
                int2 _3239 = int2(_3237);
                int2 _3240 = clamp(_3239, int2(0), _3235);
                int2 _3242 = clamp(_3239 + int2(1), int2(0), _3235);
                int _3243 = _3240.x;
                int _3252 = _3242.x;
                float _3275 = _3238.x;
                float _3281;
)msl")
        + std::string(R"msl(                _3281 = mix(mix(float(fakeMap.read(uint2(int3(_3243, _3240.y, 0).xy), 0).x < _2844), float(fakeMap.read(uint2(int3(_3252, _3240.y, 0).xy), 0).x < _2844), _3275), mix(float(fakeMap.read(uint2(int3(_3243, _3242.y, 0).xy), 0).x < _2844), float(fakeMap.read(uint2(int3(_3252, _3242.y, 0).xy), 0).x < _2844), _3275), _3238.y);
                for (int _3284 = 0; _3284 < 12; )
                {
                    float2 _3290 = _425[_3284] * _3226;
                    float _3293 = _2844 + dot(_3290, _2872);
                    uint2 _3295 = uint2(fakeMap.get_width(), fakeMap.get_height());
                    int2 _3302 = int2(int(_3295.x) - 1, int(_3295.y) - 1);
                    float2 _3303 = (_3223 + _3290) - float2(0.5);
                    float2 _3304 = floor(_3303);
                    float2 _3305 = _3303 - _3304;
                    int2 _3306 = int2(_3304);
                    int2 _3307 = clamp(_3306, int2(0), _3302);
                    int2 _3309 = clamp(_3306 + int2(1), int2(0), _3302);
                    int _3310 = _3307.x;
                    int _3319 = _3309.x;
                    float _3342 = _3305.x;
                    _3281 += mix(mix(float(fakeMap.read(uint2(int3(_3310, _3307.y, 0).xy), 0).x < _3293), float(fakeMap.read(uint2(int3(_3319, _3307.y, 0).xy), 0).x < _3293), _3342), mix(float(fakeMap.read(uint2(int3(_3310, _3309.y, 0).xy), 0).x < _3293), float(fakeMap.read(uint2(int3(_3319, _3309.y, 0).xy), 0).x < _3293), _3342), _3305.y);
                    _3284++;
                    continue;
                }
                float _3347 = _3281 * 0.076923079788684844970703125;
                float _3351 = Material.lookData[13].y * (any(fast::clamp(_2831, float2(0.0), float2(1.0)) != _2831) ? 0.0 : smoothstep(mix(-0.100000001490116119384765625, 0.449999988079071044921875, Material.lookData[14].w), mix(0.20000000298023223876953125, 0.800000011920928955078125, Material.lookData[14].w), dot(_579, Material.fakeFront.xyz)));
                float _3437;
                if (Material.sss.x > 0.0)
                {
                    float _3367 = ((Material.lookData[14].x * 24.0) + ((Material.sss.y * 120.0) * (1.0 + (14.0 * Material.sss.w)))) * 2.0;
                    float _3369;
                    _3369 = 0.0;
                    for (int _3372 = 0; _3372 < 24; )
                    {
                        float2 _3378 = _426[_3372] * _3367;
                        float _3381 = _2844 + dot(_3378, _2872);
                        uint2 _3383 = uint2(fakeMap.get_width(), fakeMap.get_height());
                        int2 _3390 = int2(int(_3383.x) - 1, int(_3383.y) - 1);
                        float2 _3391 = (_3223 + _3378) - float2(0.5);
                        float2 _3392 = floor(_3391);
                        float2 _3393 = _3391 - _3392;
                        int2 _3394 = int2(_3392);
                        int2 _3395 = clamp(_3394, int2(0), _3390);
                        int2 _3397 = clamp(_3394 + int2(1), int2(0), _3390);
                        int _3398 = _3395.x;
                        int _3407 = _3397.x;
                        float _3430 = _3393.x;
                        _3369 += mix(mix(float(fakeMap.read(uint2(int3(_3398, _3395.y, 0).xy), 0).x < _3381), float(fakeMap.read(uint2(int3(_3407, _3395.y, 0).xy), 0).x < _3381), _3430), mix(float(fakeMap.read(uint2(int3(_3398, _3397.y, 0).xy), 0).x < _3381), float(fakeMap.read(uint2(int3(_3407, _3397.y, 0).xy), 0).x < _3381), _3430), _3393.y);
                        _3372++;
                        continue;
                    }
                    _3437 = 1.0 - (_3369 * 0.0416666679084300994873046875);
                }
                else
                {
                    _3437 = 1.0;
                }
                _3441 = 1.0 - _3347;
                _3442 = _3351;
                _3443 = _3437;
                _3444 = precise::min(_3198, 1.0 - (_3347 * _3351));
            }
            else
            {
                _3441 = 1.0;
                _3442 = 0.0;
                _3443 = 1.0;
                _3444 = _3198;
            }
            float3 _3458 = mix(Material.shadowColor.xyz, Material.shadowColor.xyz * _1623.xyz, float3(Material.shade.w)) * mix(float3(1.0), _479, float3(Material.shadowColor.w));
            float3 _3461 = float3(Material.shade.z);
            float3 _3478;
            if (Material.lookData[65].w > 0.5)
            {
                _3478 = mix(_1623.xyz, (lookImage_shadow_texture.sample(lookSampler_shadow_texture, _715).xyz * Material.color.xyz) * _3458, _3461);
            }
            else
            {
                _3478 = _1623.xyz * mix(float3(1.0), _3458, _3461);
            }
            float3 _3502;
            if (Material.lookData[15].y > 0.0)
            {
                float _3488 = Material.lookData[15].w * 0.5;
                _3502 = _3478 * mix(float3(1.0), mix(Material.lookData[16].xyz, float3(1.0), float3(smoothstep((Material.lookData[15].z - _3488) - 0.0005000000237487256526947021484375, (Material.lookData[15].z + _3488) + 0.0005000000237487256526947021484375, _1624))), float3(Material.lookData[15].y));
            }
            else
            {
                _3502 = _3478;
            }
            bool _3511;
            if ((isunordered(Material.lookData[17].x, 0.0) || Material.lookData[17].x == 0.0))
            {
                _3511 = Material.lookData[17].y != 1.0;
            }
            else
            {
                _3511 = true;
            }
            float3 _3533;
            if (_3511)
            {
                float _3516 = Material.lookData[17].x * 6.283185482025146484375;
                float _3517 = cos(_3516);
                float3 _3527 = ((_3502 * _3517) + (cross(float3(0.57735002040863037109375), _3502) * sin(_3516))) + (float3(0.57735002040863037109375) * (dot(float3(0.57735002040863037109375), _3502) * (1.0 - _3517)));
                _3533 = fast::clamp(mix(float3(dot(_3527, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625))), _3527, float3(Material.lookData[17].y)), float3(0.0), float3(1.0));
            }
            else
            {
                _3533 = _3502;
            }
            float3 _3535 = mix(_3533, _1623.xyz, float3(_3444));
            bool _3544;
            if (Material.lookData[66].z > 0.5)
            {
                _3544 = Material.lookData[19].x > 0.0;
            }
            else
            {
                _3544 = false;
            }
            float3 _3564;
            if (_3544)
            {
                float _3547 = fast::clamp(_1624, 0.0, 1.0);
                _3564 = mix(_3535, _1623.xyz * lookImage_ramp_texture.sample(lookSampler_ramp_texture, float2(precise::min(_3547, 0.0199999995529651641845703125 + (0.959999978542327880859375 * precise::max(_3197, _3547 * 0.4000000059604644775390625))), 0.5)).xyz, float3(Material.lookData[19].x));
            }
            else
            {
                _3564 = _3535;
            }
            float3 _3586;
            if (Material.lookData[17].z > 0.0)
            {
                _3586 = _3564 + ((_1623.xyz * Material.lookData[18].xyz) * ((((0.3499999940395355224609375 + (0.64999997615814208984375 * fast::clamp(0.5 - (0.5 * _909.y), 0.0, 1.0))) * (1.0 - _3444)) * Material.lookData[17].z) * 0.60000002384185791015625));
            }
            else
            {
                _3586 = _3564;
            }
            float3 _3603;
            if (Material.lookData[43].y > 0.0)
            {
                _3603 = mix(_3586, _1623.xyz * Material.lookData[44].xyz, float3((fast::clamp(-_1189, 0.0, 1.0) * Material.lookData[43].y) * _726.w));
            }
            else
            {
                _3603 = _3586;
            }
            float3 _4060;
            if (Material.sss.x > 0.0)
            {
                float _3614 = 1.0 + (14.0 * Material.sss.w);
                float _3615 = Material.sss.y * _3614;
                float _3936;
                float _3937;
                float _3938;
                float _3939;
                if (_2654)
                {
                    uint2 _3619 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3621 = _3619.y;
                    float2 _3625 = float2(0.0, 0.5 * float(_3621)) - float2(0.5);
                    float2 _3626 = floor(_3625);
                    float2 _3627 = _3625 - _3626;
                    int2 _3631 = int2(int(_3619.x), int(_3621)) - int2(1);
                    int2 _3632 = int2(_3626);
                    int2 _3633 = clamp(_3632, int2(0), _3631);
                    int2 _3635 = clamp(_3632 + int2(1), int2(0), _3631);
                    int _3636 = _3633.x;
                    int _3643 = _3635.x;
                    float _3649 = _3627.x;
                    float _3664 = mix(mix(lookImage_hint_texture.read(uint2(int3(_3636, _3633.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3643, _3633.y, 0).xy), 0).x, _3649), mix(lookImage_hint_texture.read(uint2(int3(_3636, _3635.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3643, _3635.y, 0).xy), 0).x, _3649), _3627.y);
                    uint2 _3666 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3667 = _3666.x;
                    uint _3668 = _3666.y;
                    float2 _3673 = float2(float(_3667), 0.5 * float(_3668)) - float2(0.5);
                    float2 _3674 = floor(_3673);
                    float2 _3675 = _3673 - _3674;
                    int2 _3679 = int2(int(_3667), int(_3668)) - int2(1);
                    int2 _3680 = int2(_3674);
                    int2 _3681 = clamp(_3680, int2(0), _3679);
                    int2 _3683 = clamp(_3680 + int2(1), int2(0), _3679);
                    int _3684 = _3681.x;
                    int _3691 = _3683.x;
                    float _3697 = _3675.x;
                    float _3712 = mix(mix(lookImage_hint_texture.read(uint2(int3(_3684, _3681.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3691, _3681.y, 0).xy), 0).x, _3697), mix(lookImage_hint_texture.read(uint2(int3(_3684, _3683.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3691, _3683.y, 0).xy), 0).x, _3697), _3675.y);
                    float _3713 = _3712 - _3664;
                    float _3718;
                    _3718 = 0.0;
                    float _3715 = 0.5;
                    int _3720 = 0;
                    for (; _3720 < 9; )
                    {
                        uint2 _3726 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                        uint _3727 = _3726.x;
                        uint _3728 = _3726.y;
                        float2 _3734 = float2((_3718 + _3715) * float(_3727), 0.5 * float(_3728)) - float2(0.5);
                        float2 _3735 = floor(_3734);
                        float2 _3736 = _3734 - _3735;
                        int2 _3740 = int2(int(_3727), int(_3728)) - int2(1);
                        int2 _3741 = int2(_3735);
                        int2 _3742 = clamp(_3741, int2(0), _3740);
                        int2 _3744 = clamp(_3741 + int2(1), int2(0), _3740);
                        int _3745 = _3742.x;
                        int _3752 = _3744.x;
                        float _3758 = _3736.x;
                        float _3777 = (mix(mix(lookImage_hint_texture.read(uint2(int3(_3745, _3742.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3752, _3742.y, 0).xy), 0).x, _3758), mix(lookImage_hint_texture.read(uint2(int3(_3745, _3744.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3752, _3744.y, 0).xy), 0).x, _3758), _3736.y) < (_3664 + (_3713 * 0.550000011920928955078125))) ? _3715 : 0.0;
                        _3715 *= 0.5;
                        _3718 += _3777;
                        _3720++;
)msl")
        + std::string(R"msl(                        continue;
                    }
                    uint2 _3780 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3781 = _3780.x;
                    uint _3782 = _3780.y;
                    float2 _3788 = float2((_3718 + 0.02999999932944774627685546875) * float(_3781), 0.5 * float(_3782)) - float2(0.5);
                    float2 _3789 = floor(_3788);
                    float2 _3790 = _3788 - _3789;
                    int2 _3794 = int2(int(_3781), int(_3782)) - int2(1);
                    int2 _3795 = int2(_3789);
                    int2 _3796 = clamp(_3795, int2(0), _3794);
                    int2 _3798 = clamp(_3795 + int2(1), int2(0), _3794);
                    int _3799 = _3796.x;
                    int _3806 = _3798.x;
                    float _3812 = _3790.x;
                    uint2 _3830 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3831 = _3830.x;
                    uint _3832 = _3830.y;
                    float2 _3838 = float2((_3718 - 0.02999999932944774627685546875) * float(_3831), 0.5 * float(_3832)) - float2(0.5);
                    float2 _3839 = floor(_3838);
                    float2 _3840 = _3838 - _3839;
                    int2 _3844 = int2(int(_3831), int(_3832)) - int2(1);
                    int2 _3845 = int2(_3839);
                    int2 _3846 = clamp(_3845, int2(0), _3844);
                    int2 _3848 = clamp(_3845 + int2(1), int2(0), _3844);
                    int _3849 = _3846.x;
                    int _3856 = _3848.x;
                    float _3862 = _3840.x;
                    float _3883 = fast::clamp(((0.0900000035762786865234375 * _3713) / precise::max(mix(mix(lookImage_hint_texture.read(uint2(int3(_3799, _3796.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3806, _3796.y, 0).xy), 0).x, _3812), mix(lookImage_hint_texture.read(uint2(int3(_3799, _3798.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3806, _3798.y, 0).xy), 0).x, _3812), _3790.y) - mix(mix(lookImage_hint_texture.read(uint2(int3(_3849, _3846.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3856, _3846.y, 0).xy), 0).x, _3862), mix(lookImage_hint_texture.read(uint2(int3(_3849, _3848.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3856, _3848.y, 0).xy), 0).x, _3862), _3840.y), 0.001000000047497451305389404296875)) - 0.070000000298023223876953125, 0.0199999995529651641845703125, 1.0);
                    uint2 _3888 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3889 = _3888.x;
                    uint _3890 = _3888.y;
                    float2 _3896 = float2(precise::max(_3718 - (_3883 * 0.5), 0.0) * float(_3889), 0.5 * float(_3890)) - float2(0.5);
                    float2 _3897 = floor(_3896);
                    float2 _3898 = _3896 - _3897;
                    int2 _3902 = int2(int(_3889), int(_3890)) - int2(1);
                    int2 _3903 = int2(_3897);
                    int2 _3904 = clamp(_3903, int2(0), _3902);
                    int2 _3906 = clamp(_3903 + int2(1), int2(0), _3902);
                    int _3907 = _3904.x;
                    int _3914 = _3906.x;
                    float _3920 = _3898.x;
                    _3936 = _3712;
                    _3937 = mix(mix(lookImage_hint_texture.read(uint2(int3(_3907, _3904.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3914, _3904.y, 0).xy), 0).x, _3920), mix(lookImage_hint_texture.read(uint2(int3(_3907, _3906.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3914, _3906.y, 0).xy), 0).x, _3920), _3898.y);
                    _3938 = _3718;
                    _3939 = _3883;
                }
                else
                {
                    _3936 = 1.0;
                    _3937 = 0.0;
                    _3938 = Material.shade.x;
                    _3939 = _2640;
                }
                float _3941 = precise::max(_3939 - 0.02999999932944774627685546875, 0.0);
                float _3942 = _3615 + _3941;
                float _3944 = fast::clamp(0.07999999821186065673828125 / _3942, 0.0, 1.0);
                float _3946 = mix(1.0, _2137, _3944 * _3944);
                float _3976 = ((0.89999997615814208984375 * powr(1.0 - Material.sss.w, 4.0)) / _3614) * (_3615 / _3942);
                float _3977 = precise::max(_2707, _2770);
                float _3982 = fast::clamp((_3977 - _3937) / precise::max(_3936 - _3937, 0.0500000007450580596923828125), 0.0, 1.0);
                float _3985 = fast::clamp(1.5 - (1.5 * _3982), 0.0, 1.0);
                float _3989 = _3985 * (_3985 * (3.0 - (2.0 * _3985)));
                float3 _4009 = float3(1.0) - fast::clamp((float3(fast::clamp(((_3938 - _1624) + ((_3939 - _3941) * 0.5)) / ((precise::min(_3615, precise::max(_3938, 0.0500000007450580596923828125)) * mix(0.3499999940395355224609375, 1.0, _3946)) + (_3941 * 0.5)), 0.0, 1.0), fast::clamp(1.0 - (2.0 * _3196), 0.0, 1.0) * step(0.001000000047497451305389404296875, Material.lookData[4].w), fast::clamp(1.0 - (2.0 * _3443), 0.0, 1.0) * step(0.001000000047497451305389404296875, _3442)) - float3(_3976)) / float3(1.0 - _3976), float3(0.0), float3(1.0));
                float3 _4018 = mix(_4009 * sqrt(_4009), (_4009 * _4009) * (float3(3.0) - (_4009 * 2.0)), float3(_3941 / _3942));
                float3 _4042 = float3(dot(_1623.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)));
                _4060 = mix(_3603, mix(precise::max(_3603 - ((_1623.xyz - _3533) * (precise::max(precise::min(_3444, _3977) - _3937, 0.0) * _3989)), precise::min(_3603, _3533)), mix(_1623.xyz * Material.sssColor.xyz, fast::clamp(_4042 + ((_1623.xyz - _4042) * 2.2000000476837158203125), float3(0.0), float3(1.0)), float3(Material.sss.z)), float3(precise::max(precise::min(precise::max(_4018.x, smoothstep(0.0, 1.0, fast::clamp(3.0 * _3982, 0.0, 1.0))), precise::min(_4018.y, _4018.z)) * precise::max(precise::max(_3989, precise::min(Material.lookData[4].w, (1.0 + Material.lookData[21].w) * (1.0 - _3197))), _3442 * fast::clamp(2.0 - (2.0 * _3441), 0.0, 1.0)), _2769 * (1.0 - _3444)))), float3(Material.sss.x * _3946));
            }
            else
            {
                _4060 = _3603;
            }
            float3 _4070 = fast::normalize(_578 + _580);
            float _4071 = dot(_909, _4070);
            float _4079 = powr(precise::max(_4071, 0.0), precise::max(Material.specular.w * Material.shine.y, 0.00999999977648258209228515625));
            float3 _4091 = (_4060 + (_1623.xyz * (((Material.extra.y * _911) * _911) * (1.0 - _3444)))) + (Material.specular.xyz * (mix(_4079, smoothstep(0.449999988079071044921875, 0.550000011920928955078125, _4079), Material.shine.z) * Material.shine.x));
            float3 _4121;
            if (Material.lookData[41].x > 0.0)
            {
                _4121 = _4091 + ((((_1623.xyz * 0.60000002384185791015625) + float3(0.4000000059604644775390625)) * Material.lookData[42].xyz) * (((powr(fast::clamp(dot(_580, fast::normalize((_909 * 0.3499999940395355224609375) - _578)), 0.0, 1.0) + 9.9999997473787516355514526367188e-05, Material.lookData[43].x) * Material.lookData[41].x) * _726.w) * (0.119999997317790985107421875 + (0.87999999523162841796875 * (1.0 - _911)))));
            }
            else
            {
                _4121 = _4091;
            }
            bool _4124 = Material.lookData[24].x > 0.0;
            bool _4130;
            if (_4124)
            {
                _4130 = Material.lookData[68].z < 0.5;
            }
            else
            {
                _4130 = false;
            }
            bool _4136;
            if (_4130)
            {
                _4136 = Material.lookData[68].y < 0.5;
            }
            else
            {
                _4136 = false;
            }
            float3 _4186;
            if (_4136)
            {
                float _4142 = Material.lookData[24].y * _726.y;
                float _4145 = fast::clamp(_4071, 0.0, 1.0);
                float _4147 = fast::clamp(dot(_578, _4070), 0.0, 1.0);
                float _4148 = Material.lookData[24].z * Material.lookData[24].z;
                float _4150 = _4148 * _4148;
                float _4153 = ((_4145 * _4145) * (_4150 - 1.0)) + 1.00010001659393310546875;
                float _4168 = (precise::min(_4150 / (((_4153 * _4153) * precise::max(0.100000001490116119384765625, _4147 * _4147)) * ((_4148 * 4.0) + 2.0)), 24.0) * fast::clamp(_1189 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3197));
                _4186 = (_4121 * (1.0 - ((_4142 * 0.550000011920928955078125) * fast::clamp(Material.lookData[24].x, 0.0, 1.0)))) + (mix(float3(0.2199999988079071044921875), _1623.xyz, float3(_4142)) * ((mix(_4168, smoothstep(0.699999988079071044921875, 0.949999988079071044921875, _4168) * 1.60000002384185791015625, Material.lookData[25].z) * Material.lookData[24].x) * _726.x));
            }
            else
            {
                _4186 = _4121;
            }
            bool _4192;
            if (_4124)
            {
                _4192 = Material.lookData[68].z < 0.5;
            }
            else
            {
                _4192 = false;
            }
            bool _4198;
            if (_4192)
            {
                _4198 = Material.lookData[68].y > 0.5;
            }
            else
            {
                _4198 = false;
            }
            float3 _4282;
            if (_4198)
            {
                float _4204 = Material.lookData[24].y * _726.y;
                float4 _4208 = lookImage_rough_texture.sample(lookSampler_rough_texture, _715);
                float _4233;
                if (Material.lookData[25].x > 2.5)
                {
                    _4233 = _4208.w;
                }
                else
                {
                    float _4231;
                    if (Material.lookData[25].x > 1.5)
                    {
                        _4231 = _4208.z;
                    }
                    else
                    {
                        float _4229;
                        if (Material.lookData[25].x > 0.5)
                        {
                            _4229 = _4208.y;
                        }
                        else
                        {
                            _4229 = _4208.x;
                        }
                        _4231 = _4229;
                    }
                    _4233 = _4231;
                }
                float _4238;
                if (Material.lookData[25].y > 0.5)
                {
                    _4238 = 1.0 - _4233;
                }
                else
                {
                    _4238 = _4233;
                }
                float _4240 = fast::clamp(_4238 * Material.lookData[24].z, 0.0500000007450580596923828125, 1.0);
                float _4241 = fast::clamp(_4071, 0.0, 1.0);
                float _4243 = fast::clamp(dot(_578, _4070), 0.0, 1.0);
                float _4244 = _4240 * _4240;
                float _4246 = _4244 * _4244;
                float _4249 = ((_4241 * _4241) * (_4246 - 1.0)) + 1.00010001659393310546875;
                float _4264 = (precise::min(_4246 / (((_4249 * _4249) * precise::max(0.100000001490116119384765625, _4243 * _4243)) * ((_4244 * 4.0) + 2.0)), 24.0) * fast::clamp(_1189 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3197));
                _4282 = (_4186 * (1.0 - ((_4204 * 0.550000011920928955078125) * fast::clamp(Material.lookData[24].x, 0.0, 1.0)))) + (mix(float3(0.2199999988079071044921875), _1623.xyz, float3(_4204)) * ((mix(_4264, smoothstep(0.699999988079071044921875, 0.949999988079071044921875, _4264) * 1.60000002384185791015625, Material.lookData[25].z) * Material.lookData[24].x) * _726.x));
)msl")
        + std::string(R"msl(            }
            else
            {
                _4282 = _4186;
            }
            bool _4288;
            if (_4124)
            {
                _4288 = Material.lookData[68].z > 0.5;
            }
            else
            {
                _4288 = false;
            }
            bool _4294;
            if (_4288)
            {
                _4294 = Material.lookData[68].y < 0.5;
            }
            else
            {
                _4294 = false;
            }
            float3 _4370;
            if (_4294)
            {
                float4 _4304 = lookImage_metal_texture.sample(lookSampler_metal_texture, _715);
                float _4325;
                if (Material.lookData[24].w > 2.5)
                {
                    _4325 = _4304.w;
                }
                else
                {
                    float _4323;
                    if (Material.lookData[24].w > 1.5)
                    {
                        _4323 = _4304.z;
                    }
                    else
                    {
                        float _4321;
                        if (Material.lookData[24].w > 0.5)
                        {
                            _4321 = _4304.y;
                        }
                        else
                        {
                            _4321 = _4304.x;
                        }
                        _4323 = _4321;
                    }
                    _4325 = _4323;
                }
                float _4326 = (Material.lookData[24].y * _726.y) * _4325;
                float _4329 = fast::clamp(_4071, 0.0, 1.0);
                float _4331 = fast::clamp(dot(_578, _4070), 0.0, 1.0);
                float _4332 = Material.lookData[24].z * Material.lookData[24].z;
                float _4334 = _4332 * _4332;
                float _4337 = ((_4329 * _4329) * (_4334 - 1.0)) + 1.00010001659393310546875;
                float _4352 = (precise::min(_4334 / (((_4337 * _4337) * precise::max(0.100000001490116119384765625, _4331 * _4331)) * ((_4332 * 4.0) + 2.0)), 24.0) * fast::clamp(_1189 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3197));
                _4370 = (_4282 * (1.0 - ((_4326 * 0.550000011920928955078125) * fast::clamp(Material.lookData[24].x, 0.0, 1.0)))) + (mix(float3(0.2199999988079071044921875), _1623.xyz, float3(_4326)) * ((mix(_4352, smoothstep(0.699999988079071044921875, 0.949999988079071044921875, _4352) * 1.60000002384185791015625, Material.lookData[25].z) * Material.lookData[24].x) * _726.x));
            }
            else
            {
                _4370 = _4282;
            }
            bool _4376;
            if (_4124)
            {
                _4376 = Material.lookData[68].z > 0.5;
            }
            else
            {
                _4376 = false;
            }
            bool _4382;
            if (_4376)
            {
                _4382 = Material.lookData[68].y > 0.5;
            }
            else
            {
                _4382 = false;
            }
            float3 _4492;
            if (_4382)
            {
                float4 _4392 = lookImage_metal_texture.sample(lookSampler_metal_texture, _715);
                float _4413;
                if (Material.lookData[24].w > 2.5)
                {
                    _4413 = _4392.w;
                }
                else
                {
                    float _4411;
                    if (Material.lookData[24].w > 1.5)
                    {
                        _4411 = _4392.z;
                    }
                    else
                    {
                        float _4409;
                        if (Material.lookData[24].w > 0.5)
                        {
                            _4409 = _4392.y;
                        }
                        else
                        {
                            _4409 = _4392.x;
                        }
                        _4411 = _4409;
                    }
                    _4413 = _4411;
                }
                float _4414 = (Material.lookData[24].y * _726.y) * _4413;
                float4 _4418 = lookImage_rough_texture.sample(lookSampler_rough_texture, _715);
                float _4443;
                if (Material.lookData[25].x > 2.5)
                {
                    _4443 = _4418.w;
                }
                else
                {
                    float _4441;
                    if (Material.lookData[25].x > 1.5)
                    {
                        _4441 = _4418.z;
                    }
                    else
                    {
                        float _4439;
                        if (Material.lookData[25].x > 0.5)
                        {
                            _4439 = _4418.y;
                        }
                        else
                        {
                            _4439 = _4418.x;
                        }
                        _4441 = _4439;
                    }
                    _4443 = _4441;
                }
                float _4448;
                if (Material.lookData[25].y > 0.5)
                {
                    _4448 = 1.0 - _4443;
                }
                else
                {
                    _4448 = _4443;
                }
                float _4450 = fast::clamp(_4448 * Material.lookData[24].z, 0.0500000007450580596923828125, 1.0);
                float _4451 = fast::clamp(_4071, 0.0, 1.0);
                float _4453 = fast::clamp(dot(_578, _4070), 0.0, 1.0);
                float _4454 = _4450 * _4450;
                float _4456 = _4454 * _4454;
                float _4459 = ((_4451 * _4451) * (_4456 - 1.0)) + 1.00010001659393310546875;
                float _4474 = (precise::min(_4456 / (((_4459 * _4459) * precise::max(0.100000001490116119384765625, _4453 * _4453)) * ((_4454 * 4.0) + 2.0)), 24.0) * fast::clamp(_1189 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3197));
                _4492 = (_4370 * (1.0 - ((_4414 * 0.550000011920928955078125) * fast::clamp(Material.lookData[24].x, 0.0, 1.0)))) + (mix(float3(0.2199999988079071044921875), _1623.xyz, float3(_4414)) * ((mix(_4474, smoothstep(0.699999988079071044921875, 0.949999988079071044921875, _4474) * 1.60000002384185791015625, Material.lookData[25].z) * Material.lookData[24].x) * _726.x));
            }
            else
            {
                _4492 = _4370;
            }
            bool _4495 = Material.lookData[25].w > 0.0;
            bool _4501;
            if (_4495)
            {
                _4501 = Material.lookData[68].z < 0.5;
            }
            else
            {
                _4501 = false;
            }
            bool _4507;
            if (_4501)
            {
                _4507 = Material.lookData[68].y < 0.5;
            }
            else
            {
                _4507 = false;
            }
            float3 _4560;
            if (_4507)
            {
                float3 _4517 = mix(float3(0.039999999105930328369140625), _1623.xyz, float3(Material.lookData[24].y * _726.y));
                float3 _4519 = reflect(-_580, _909);
                float _4530 = _4519.y;
                float _4540 = (_4530 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (Material.lookData[24].z * 0.5));
                _4560 = _4492 + (((mix(Material.lookData[27].xyz, Material.lookData[26].xyz, float3(fast::clamp((_4530 / ((0.0599999986588954925537109375 + (Material.lookData[24].z * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[26].xyz * ((exp((-_4540) * _4540) * 0.60000002384185791015625) * (1.0 - (Material.lookData[24].z * 0.699999988079071044921875))))) * (_4517 + ((float3(1.0) - _4517) * (powr(1.00010001659393310546875 - _911, 5.0) * (1.0 - Material.lookData[24].z))))) * (Material.lookData[25].w * _726.x));
            }
            else
            {
                _4560 = _4492;
            }
            bool _4566;
            if (_4495)
            {
                _4566 = Material.lookData[68].z < 0.5;
            }
            else
            {
                _4566 = false;
            }
            bool _4572;
            if (_4566)
            {
                _4572 = Material.lookData[68].y > 0.5;
            }
            else
            {
                _4572 = false;
            }
            float3 _4659;
            if (_4572)
            {
                float4 _4582 = lookImage_rough_texture.sample(lookSampler_rough_texture, _715);
                float _4607;
                if (Material.lookData[25].x > 2.5)
                {
                    _4607 = _4582.w;
                }
                else
                {
                    float _4605;
                    if (Material.lookData[25].x > 1.5)
                    {
                        _4605 = _4582.z;
                    }
                    else
                    {
                        float _4603;
                        if (Material.lookData[25].x > 0.5)
                        {
                            _4603 = _4582.y;
                        }
                        else
                        {
                            _4603 = _4582.x;
                        }
                        _4605 = _4603;
                    }
                    _4607 = _4605;
                }
                float _4612;
                if (Material.lookData[25].y > 0.5)
                {
                    _4612 = 1.0 - _4607;
                }
                else
                {
                    _4612 = _4607;
                }
                float _4614 = fast::clamp(_4612 * Material.lookData[24].z, 0.0500000007450580596923828125, 1.0);
                float3 _4618 = mix(float3(0.039999999105930328369140625), _1623.xyz, float3(Material.lookData[24].y * _726.y));
                float3 _4620 = reflect(-_580, _909);
                float _4629 = _4620.y;
                float _4639 = (_4629 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (_4614 * 0.5));
                _4659 = _4560 + (((mix(Material.lookData[27].xyz, Material.lookData[26].xyz, float3(fast::clamp((_4629 / ((0.0599999986588954925537109375 + (_4614 * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[26].xyz * ((exp((-_4639) * _4639) * 0.60000002384185791015625) * (1.0 - (_4614 * 0.699999988079071044921875))))) * (_4618 + ((float3(1.0) - _4618) * (powr(1.00010001659393310546875 - _911, 5.0) * (1.0 - _4614))))) * (Material.lookData[25].w * _726.x));
            }
            else
            {
                _4659 = _4560;
            }
            bool _4665;
            if (_4495)
            {
                _4665 = Material.lookData[68].z > 0.5;
            }
            else
            {
                _4665 = false;
            }
            bool _4671;
            if (_4665)
            {
                _4671 = Material.lookData[68].y < 0.5;
            }
            else
            {
                _4671 = false;
            }
            float3 _4750;
            if (_4671)
            {
                float4 _4681 = lookImage_metal_texture.sample(lookSampler_metal_texture, _715);
                float _4702;
                if (Material.lookData[24].w > 2.5)
                {
                    _4702 = _4681.w;
                }
                else
                {
                    float _4700;
                    if (Material.lookData[24].w > 1.5)
                    {
                        _4700 = _4681.z;
                    }
                    else
                    {
                        float _4698;
                        if (Material.lookData[24].w > 0.5)
                        {
                            _4698 = _4681.y;
                        }
                        else
                        {
)msl")
        + std::string(R"msl(                            _4698 = _4681.x;
                        }
                        _4700 = _4698;
                    }
                    _4702 = _4700;
                }
                float3 _4707 = mix(float3(0.039999999105930328369140625), _1623.xyz, float3((Material.lookData[24].y * _726.y) * _4702));
                float3 _4709 = reflect(-_580, _909);
                float _4720 = _4709.y;
                float _4730 = (_4720 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (Material.lookData[24].z * 0.5));
                _4750 = _4659 + (((mix(Material.lookData[27].xyz, Material.lookData[26].xyz, float3(fast::clamp((_4720 / ((0.0599999986588954925537109375 + (Material.lookData[24].z * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[26].xyz * ((exp((-_4730) * _4730) * 0.60000002384185791015625) * (1.0 - (Material.lookData[24].z * 0.699999988079071044921875))))) * (_4707 + ((float3(1.0) - _4707) * (powr(1.00010001659393310546875 - _911, 5.0) * (1.0 - Material.lookData[24].z))))) * (Material.lookData[25].w * _726.x));
            }
            else
            {
                _4750 = _4659;
            }
            bool _4756;
            if (_4495)
            {
                _4756 = Material.lookData[68].z > 0.5;
            }
            else
            {
                _4756 = false;
            }
            bool _4762;
            if (_4756)
            {
                _4762 = Material.lookData[68].y > 0.5;
            }
            else
            {
                _4762 = false;
            }
            float3 _4875;
            if (_4762)
            {
                float4 _4772 = lookImage_metal_texture.sample(lookSampler_metal_texture, _715);
                float _4793;
                if (Material.lookData[24].w > 2.5)
                {
                    _4793 = _4772.w;
                }
                else
                {
                    float _4791;
                    if (Material.lookData[24].w > 1.5)
                    {
                        _4791 = _4772.z;
                    }
                    else
                    {
                        float _4789;
                        if (Material.lookData[24].w > 0.5)
                        {
                            _4789 = _4772.y;
                        }
                        else
                        {
                            _4789 = _4772.x;
                        }
                        _4791 = _4789;
                    }
                    _4793 = _4791;
                }
                float4 _4798 = lookImage_rough_texture.sample(lookSampler_rough_texture, _715);
                float _4823;
                if (Material.lookData[25].x > 2.5)
                {
                    _4823 = _4798.w;
                }
                else
                {
                    float _4821;
                    if (Material.lookData[25].x > 1.5)
                    {
                        _4821 = _4798.z;
                    }
                    else
                    {
                        float _4819;
                        if (Material.lookData[25].x > 0.5)
                        {
                            _4819 = _4798.y;
                        }
                        else
                        {
                            _4819 = _4798.x;
                        }
                        _4821 = _4819;
                    }
                    _4823 = _4821;
                }
                float _4828;
                if (Material.lookData[25].y > 0.5)
                {
                    _4828 = 1.0 - _4823;
                }
                else
                {
                    _4828 = _4823;
                }
                float _4830 = fast::clamp(_4828 * Material.lookData[24].z, 0.0500000007450580596923828125, 1.0);
                float3 _4834 = mix(float3(0.039999999105930328369140625), _1623.xyz, float3((Material.lookData[24].y * _726.y) * _4793));
                float3 _4836 = reflect(-_580, _909);
                float _4845 = _4836.y;
                float _4855 = (_4845 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (_4830 * 0.5));
                _4875 = _4750 + (((mix(Material.lookData[27].xyz, Material.lookData[26].xyz, float3(fast::clamp((_4845 / ((0.0599999986588954925537109375 + (_4830 * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[26].xyz * ((exp((-_4855) * _4855) * 0.60000002384185791015625) * (1.0 - (_4830 * 0.699999988079071044921875))))) * (_4834 + ((float3(1.0) - _4834) * (powr(1.00010001659393310546875 - _911, 5.0) * (1.0 - _4830))))) * (Material.lookData[25].w * _726.x));
            }
            else
            {
                _4875 = _4750;
            }
            float3 _5066;
            if (Material.lookData[32].x > 0.0)
            {
                float3 _4883 = float3(0.0, 1.0, 0.0) - (_909 * _909.y);
                float3 _4915;
                if (Material.lookData[35].y > 0.5)
                {
                    float3 _4895 = dfdx(_584);
                    float3 _4896 = dfdy(_584);
                    float3 _4909 = (cross(_4896, _909) * dfdx(_715).y) + (cross(_909, _4895) * dfdy(_715).y);
                    _4915 = _4909 * (((dot(_909, cross(_4895, _4896)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_4909, _4909) + 9.9999999600419720025001879548654e-13));
                }
                else
                {
                    _4915 = _4883 / float3(sqrt(dot(_4883, _4883) + 9.9999997473787516355514526367188e-05));
                }
                float _4919 = _715.x * Material.lookData[35].x;
                float _4920 = floor(_4919);
                float _4921 = _4919 - _4920;
                float _4924 = floor((_4920 * 10.0) + 0.5);
                float _4929 = _4924 - (floor((_4924 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _4930 = floor(73.5);
                float _4935 = _4930 - (floor((_4930 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _4938 = ((34.0 * _4929) + 1.0) * _4929;
                float _4944 = (_4938 - (floor((_4938 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _4935;
                float _4949 = _4944 - (floor((_4944 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _4952 = ((34.0 * _4949) + 1.0) * _4949;
                float _4958 = (_4952 - (floor((_4952 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _4929;
                float _4963 = _4958 - (floor((_4958 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _4966 = ((34.0 * _4963) + 1.0) * _4963;
                float _4976 = floor(((_4920 + 1.0) * 10.0) + 0.5);
                float _4981 = _4976 - (floor((_4976 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _4984 = ((34.0 * _4981) + 1.0) * _4981;
                float _4990 = (_4984 - (floor((_4984 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _4935;
                float _4995 = _4990 - (floor((_4990 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _4998 = ((34.0 * _4995) + 1.0) * _4995;
                float _5004 = (_4998 - (floor((_4998 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _4981;
                float _5009 = _5004 - (floor((_5004 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5012 = ((34.0 * _5009) + 1.0) * _5009;
                float _5046 = dot(fast::normalize(_4915 + (_909 * ((((mix((_4966 - (floor((_4966 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_5012 - (floor((_5012 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_4921 * _4921) * (3.0 - (2.0 * _4921))) - 0.5) * Material.lookData[34].w) * 0.5) - Material.lookData[34].x))), fast::normalize(_580 + mix(_578, float3(0.0, 0.3499999940395355224609375, 0.0), float3(Material.lookData[34].z))));
                _5066 = _4875 + (Material.lookData[33].xyz * ((((powr(sqrt(fast::clamp(1.0 - (_5046 * _5046), 0.0, 1.0)), 6.0 / (((Material.lookData[34].y * Material.lookData[34].y) * 0.89999997615814208984375) + 0.0040000001899898052215576171875)) * smoothstep(-1.0, 0.0, _5046)) * Material.lookData[32].x) * _726.x) * (0.3499999940395355224609375 + (0.64999997615814208984375 * _3444))));
            }
            else
            {
                _5066 = _4875;
            }
            float3 _5261;
            if (Material.lookData[35].z > 0.0)
            {
                float3 _5074 = float3(0.0, 1.0, 0.0) - (_909 * _909.y);
                float3 _5106;
                if (Material.lookData[35].y > 0.5)
                {
                    float3 _5086 = dfdx(_584);
                    float3 _5087 = dfdy(_584);
                    float3 _5100 = (cross(_5087, _909) * dfdx(_715).y) + (cross(_909, _5086) * dfdy(_715).y);
                    _5106 = _5100 * (((dot(_909, cross(_5086, _5087)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_5100, _5100) + 9.9999999600419720025001879548654e-13));
                }
                else
                {
                    _5106 = _5074 / float3(sqrt(dot(_5074, _5074) + 9.9999997473787516355514526367188e-05));
                }
                float _5111 = (_715.x * Material.lookData[35].x) + 17.0;
                float _5112 = floor(_5111);
                float _5113 = _5111 - _5112;
                float _5116 = floor((_5112 * 10.0) + 0.5);
                float _5121 = _5116 - (floor((_5116 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5122 = floor(73.5);
                float _5127 = _5122 - (floor((_5122 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5130 = ((34.0 * _5121) + 1.0) * _5121;
                float _5136 = (_5130 - (floor((_5130 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5127;
                float _5141 = _5136 - (floor((_5136 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5144 = ((34.0 * _5141) + 1.0) * _5141;
                float _5150 = (_5144 - (floor((_5144 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5121;
                float _5155 = _5150 - (floor((_5150 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5158 = ((34.0 * _5155) + 1.0) * _5155;
                float _5168 = floor(((_5112 + 1.0) * 10.0) + 0.5);
                float _5173 = _5168 - (floor((_5168 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5176 = ((34.0 * _5173) + 1.0) * _5173;
                float _5182 = (_5176 - (floor((_5176 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5127;
                float _5187 = _5182 - (floor((_5182 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5190 = ((34.0 * _5187) + 1.0) * _5187;
                float _5196 = (_5190 - (floor((_5190 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5173;
                float _5201 = _5196 - (floor((_5196 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5204 = ((34.0 * _5201) + 1.0) * _5201;
                float _5235 = fast::clamp(Material.lookData[34].y * 1.60000002384185791015625, 0.0, 1.0);
                float _5241 = dot(fast::normalize(_5106 + (_909 * ((((mix((_5158 - (floor((_5158 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_5204 - (floor((_5204 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_5113 * _5113) * (3.0 - (2.0 * _5113))) - 0.5) * Material.lookData[34].w) * 0.5) - Material.lookData[37].x))), fast::normalize(_580 + mix(_578, float3(0.0, 0.3499999940395355224609375, 0.0), float3(Material.lookData[34].z))));
)msl")
        + std::string(R"msl(                _5261 = _5066 + ((_1623.xyz * Material.lookData[36].xyz) * ((((powr(sqrt(fast::clamp(1.0 - (_5241 * _5241), 0.0, 1.0)), 6.0 / (((_5235 * _5235) * 0.89999997615814208984375) + 0.0040000001899898052215576171875)) * smoothstep(-1.0, 0.0, _5241)) * Material.lookData[35].z) * _726.x) * (0.3499999940395355224609375 + (0.64999997615814208984375 * _3444))));
            }
            else
            {
                _5261 = _5066;
            }
            float3 _5282;
            if (Material.lookData[47].x > 0.0)
            {
                _5282 = _5261 + (Material.lookData[48].xyz * (((powr(1.00010001659393310546875 - _911, Material.lookData[49].x) * Material.lookData[47].x) * _726.x) * (0.3499999940395355224609375 + (0.64999997615814208984375 * _3444))));
            }
            else
            {
                _5282 = _5261;
            }
            float3 _5349;
            if (Material.lookData[49].y > 0.0)
            {
                float3 _5292 = dfdx(_584);
                float3 _5293 = dfdy(_584);
                float2 _5294 = dfdx(_715);
                float2 _5295 = dfdy(_715);
                float3 _5300 = cross(_5293, _909);
                float3 _5301 = cross(_909, _5292);
                bool _5302 = false;
                bool _5303 = true;
                float3 _5318;
                if ((isunordered(Material.lookData[49].w, 0.5) || Material.lookData[49].w <= 0.5))
                {
                    _5318 = (_5300 * _5294.y) + (_5301 * _5295.y);
                }
                else
                {
                    _5318 = (_5300 * _5294.x) + (_5301 * _5295.x);
                }
                float _5329 = dot(fast::normalize(_5318 * (((dot(_909, cross(_5292, _5293)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_5318, _5318) + 9.9999999600419720025001879548654e-13))), _4070);
                _5349 = _5282 + (((_1623.xyz * 0.699999988079071044921875) + float3(0.1500000059604644775390625)) * ((((powr(sqrt(fast::clamp(1.0 - (_5329 * _5329), 0.0, 1.0)), 6.0 / (((Material.lookData[49].z * Material.lookData[49].z) * 0.89999997615814208984375) + 0.0040000001899898052215576171875)) * smoothstep(-1.0, 0.0, _5329)) * Material.lookData[49].y) * _726.x) * (0.25 + (0.75 * _3444))));
            }
            else
            {
                _5349 = _5282;
            }
            bool _5352 = Material.lookData[28].z > 0.0;
            bool _5358;
            if (_5352)
            {
                _5358 = Material.lookData[67].y > 0.5;
            }
            else
            {
                _5358 = false;
            }
            float3 _5396;
            if (_5358)
            {
                float4 _5366 = lookImage_matcap1_texture.sample(lookSampler_matcap1_texture, ((_920 * float2(0.4900000095367431640625, -0.4900000095367431640625)) + float2(0.5)));
                float3 _5371 = _5366.xyz * Material.lookData[29].xyz;
                float3 _5376 = _5349 + _5371;
                float3 _5393;
                if (Material.lookData[28].w > 2.5)
                {
                    _5393 = _5371;
                }
                else
                {
                    float3 _5392;
                    if (Material.lookData[28].w > 1.5)
                    {
                        _5392 = _5376 - (_5349 * _5371);
                    }
                    else
                    {
                        float3 _5389;
                        if (Material.lookData[28].w > 0.5)
                        {
                            _5389 = _5349 * _5371;
                        }
                        else
                        {
                            _5389 = _5376;
                        }
                        _5392 = _5389;
                    }
                    _5393 = _5392;
                }
                _5396 = mix(_5349, _5393, float3(Material.lookData[28].z * _737.x));
            }
            else
            {
                _5396 = _5349;
            }
            bool _5402;
            if (_5352)
            {
                _5402 = Material.lookData[67].y < 0.5;
            }
            else
            {
                _5402 = false;
            }
            float3 _5446;
            if (_5402)
            {
                float2 _5405 = _920 - float2(-0.3499999940395355224609375, 0.449999988079071044921875);
                float _5409 = fast::clamp(1.0 - (dot(_5405, _5405) * 2.599999904632568359375), 0.0, 1.0);
                float3 _5421 = float3(((_5409 * _5409) * 0.89999997615814208984375) + (fast::clamp((_919 * 0.5) + 0.20000000298023223876953125, 0.0, 1.0) * 0.1500000059604644775390625)) * Material.lookData[29].xyz;
                float3 _5426 = _5396 + _5421;
                float3 _5443;
                if (Material.lookData[28].w > 2.5)
                {
                    _5443 = _5421;
                }
                else
                {
                    float3 _5442;
                    if (Material.lookData[28].w > 1.5)
                    {
                        _5442 = _5426 - (_5396 * _5421);
                    }
                    else
                    {
                        float3 _5439;
                        if (Material.lookData[28].w > 0.5)
                        {
                            _5439 = _5396 * _5421;
                        }
                        else
                        {
                            _5439 = _5426;
                        }
                        _5442 = _5439;
                    }
                    _5443 = _5442;
                }
                _5446 = mix(_5396, _5443, float3(Material.lookData[28].z * _737.x));
            }
            else
            {
                _5446 = _5396;
            }
            bool _5449 = Material.lookData[30].x > 0.0;
            bool _5455;
            if (_5449)
            {
                _5455 = Material.lookData[67].z > 0.5;
            }
            else
            {
                _5455 = false;
            }
            float3 _5493;
            if (_5455)
            {
                float4 _5463 = lookImage_matcap2_texture.sample(lookSampler_matcap2_texture, ((_920 * float2(0.4900000095367431640625, -0.4900000095367431640625)) + float2(0.5)));
                float3 _5468 = _5463.xyz * Material.lookData[31].xyz;
                float3 _5473 = _5446 + _5468;
                float3 _5490;
                if (Material.lookData[30].y > 2.5)
                {
                    _5490 = _5468;
                }
                else
                {
                    float3 _5489;
                    if (Material.lookData[30].y > 1.5)
                    {
                        _5489 = _5473 - (_5446 * _5468);
                    }
                    else
                    {
                        float3 _5486;
                        if (Material.lookData[30].y > 0.5)
                        {
                            _5486 = _5446 * _5468;
                        }
                        else
                        {
                            _5486 = _5473;
                        }
                        _5489 = _5486;
                    }
                    _5490 = _5489;
                }
                _5493 = mix(_5446, _5490, float3(Material.lookData[30].x * _737.y));
            }
            else
            {
                _5493 = _5446;
            }
            bool _5499;
            if (_5449)
            {
                _5499 = Material.lookData[67].z < 0.5;
            }
            else
            {
                _5499 = false;
            }
            float3 _5543;
            if (_5499)
            {
                float2 _5502 = _920 - float2(-0.3499999940395355224609375, 0.449999988079071044921875);
                float _5506 = fast::clamp(1.0 - (dot(_5502, _5502) * 2.599999904632568359375), 0.0, 1.0);
                float3 _5518 = float3(((_5506 * _5506) * 0.89999997615814208984375) + (fast::clamp((_919 * 0.5) + 0.20000000298023223876953125, 0.0, 1.0) * 0.1500000059604644775390625)) * Material.lookData[31].xyz;
                float3 _5523 = _5493 + _5518;
                float3 _5540;
                if (Material.lookData[30].y > 2.5)
                {
                    _5540 = _5518;
                }
                else
                {
                    float3 _5539;
                    if (Material.lookData[30].y > 1.5)
                    {
                        _5539 = _5523 - (_5493 * _5518);
                    }
                    else
                    {
                        float3 _5536;
                        if (Material.lookData[30].y > 0.5)
                        {
                            _5536 = _5493 * _5518;
                        }
                        else
                        {
                            _5536 = _5523;
                        }
                        _5539 = _5536;
                    }
                    _5540 = _5539;
                }
                _5543 = mix(_5493, _5540, float3(Material.lookData[30].x * _737.y));
            }
            else
            {
                _5543 = _5493;
            }
            float3 _5570;
            if (Material.lookData[54].z > 0.0)
            {
                float _5551 = 1.0 - _911;
                float _5553 = (Material.lookData[54].w * _5551) * 6.283185482025146484375;
                _5570 = _5543 + ((float3(0.5) + (cos(float3(_5553, _5553 + 2.094399929046630859375, _5553 + 4.188789844512939453125)) * 0.5)) * (((Material.lookData[54].z * _737.w) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _5551))) * (0.4000000059604644775390625 + (0.60000002384185791015625 * _3444))));
            }
            else
            {
                _5570 = _5543;
            }
            float3 _5648;
            if (Material.lookData[28].x > 0.0)
            {
                float _5579 = 0.039999999105930328369140625 + (0.959999978542327880859375 * powr(1.00010001659393310546875 - _911, 5.0));
                float _5582 = fast::clamp(_4071, 0.0, 1.0);
                float _5584 = fast::clamp(dot(_578, _4070), 0.0, 1.0);
                float _5585 = Material.lookData[28].y * Material.lookData[28].y;
                float _5587 = _5585 * _5585;
                float _5590 = ((_5582 * _5582) * (_5587 - 1.0)) + 1.00010001659393310546875;
                float3 _5613 = reflect(-_580, _909);
                float _5622 = _5613.y;
                float _5632 = (_5622 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (Material.lookData[28].y * 0.5));
                _5648 = (_5570 * (1.0 - ((_5579 * 0.5) * Material.lookData[28].x))) + ((float3(((precise::min(_5587 / (((_5590 * _5590) * precise::max(0.100000001490116119384765625, _5584 * _5584)) * ((_5585 * 4.0) + 2.0)), 24.0) * fast::clamp(_1189 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3197))) * 0.300000011920928955078125) + ((mix(Material.lookData[27].xyz, Material.lookData[26].xyz, float3(fast::clamp((_5622 / ((0.0599999986588954925537109375 + (Material.lookData[28].y * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[26].xyz * ((exp((-_5632) * _5632) * 0.60000002384185791015625) * (1.0 - (Material.lookData[28].y * 0.699999988079071044921875))))) * _5579)) * (Material.lookData[28].x * _726.x));
            }
            else
            {
                _5648 = _5570;
            }
            float3 _5941;
            if (_1178)
            {
                float _5651 = fast::clamp(_4071, 0.0, 1.0);
                float _5653 = fast::clamp(dot(_578, _4070), 0.0, 1.0);
                float _5656 = ((_5651 * _5651) * (-0.99385344982147216796875)) + 1.00010001659393310546875;
                float2 _5679 = float2((_715.x * 34.0) + (_715.y * 11.0), (_715.y * 34.0) - (_715.x * 11.0));
                float2 _5680 = floor(_5679);
)msl")
        + std::string(R"msl(                float2 _5681 = _5680 + float2(8.80000019073486328125, 3.400000095367431640625);
                float _5685 = floor((_5681.x * 10.0) + 0.5);
                float _5690 = _5685 - (floor((_5685 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5694 = floor((_5681.y * 10.0) + 0.5);
                float _5702 = ((34.0 * _5690) + 1.0) * _5690;
                float _5708 = (_5702 - (floor((_5702 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_5694 - (floor((_5694 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _5713 = _5708 - (floor((_5708 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5716 = ((34.0 * _5713) + 1.0) * _5713;
                float _5722 = (_5716 - (floor((_5716 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5690;
                float _5727 = _5722 - (floor((_5722 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5730 = ((34.0 * _5727) + 1.0) * _5727;
                float _5737 = 0.0599999986588954925537109375 + ((_5730 - (floor((_5730 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.000553633202798664569854736328125);
                float _5742 = floor((_5680.x * 10.0) + 0.5);
                float _5747 = _5742 - (floor((_5742 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5751 = floor((_5680.y * 10.0) + 0.5);
                float _5759 = ((34.0 * _5747) + 1.0) * _5747;
                float _5765 = (_5759 - (floor((_5759 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_5751 - (floor((_5751 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _5770 = _5765 - (floor((_5765 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5773 = ((34.0 * _5770) + 1.0) * _5770;
                float _5779 = (_5773 - (floor((_5773 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5747;
                float _5784 = _5779 - (floor((_5779 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5787 = ((34.0 * _5784) + 1.0) * _5784;
                float2 _5795 = _5680 + float2(5.099999904632568359375, 9.19999980926513671875);
                float _5799 = floor((_5795.x * 10.0) + 0.5);
                float _5804 = _5799 - (floor((_5799 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5808 = floor((_5795.y * 10.0) + 0.5);
                float _5816 = ((34.0 * _5804) + 1.0) * _5804;
                float _5822 = (_5816 - (floor((_5816 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_5808 - (floor((_5808 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _5827 = _5822 - (floor((_5822 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5830 = ((34.0 * _5827) + 1.0) * _5827;
                float _5836 = (_5830 - (floor((_5830 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5804;
                float _5841 = _5836 - (floor((_5836 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5844 = ((34.0 * _5841) + 1.0) * _5841;
                float2 _5853 = fract(_5679) - float2(0.25 + ((_5787 - (floor((_5787 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.001730103860609233379364013671875), 0.25 + ((_5844 - (floor((_5844 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.001730103860609233379364013671875));
                float2 _5854 = _5680 + float2(2.7000000476837158203125, 1.2999999523162841796875);
                float _5858 = floor((_5854.x * 10.0) + 0.5);
                float _5863 = _5858 - (floor((_5858 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5867 = floor((_5854.y * 10.0) + 0.5);
                float _5875 = ((34.0 * _5863) + 1.0) * _5863;
                float _5881 = (_5875 - (floor((_5875 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_5867 - (floor((_5867 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _5886 = _5881 - (floor((_5881 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5889 = ((34.0 * _5886) + 1.0) * _5886;
                float _5895 = (_5889 - (floor((_5889 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5863;
                float _5900 = _5895 - (floor((_5895 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5903 = ((34.0 * _5900) + 1.0) * _5900;
                float _5921;
                if (((_5903 - (floor((_5903 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375) < (Material.lookData[45].y * 0.449999988079071044921875))
                {
                    _5921 = fast::clamp(1.0 - (length(_5853) / _5737), 0.0, 1.0);
                }
                else
                {
                    _5921 = 0.0;
                }
                _5941 = _5648 + (float3(1.0) * ((((((precise::min(0.0026567080058157444000244140625 / ((_5656 * _5656) * precise::max(0.100000001490116119384765625, _5653 * _5653)), 24.0) * fast::clamp(_1189 * 2.0, 0.0, 1.0)) * 0.25) + (powr(1.00010001659393310546875 - _911, 4.0) * 0.3499999940395355224609375)) + (((_5921 * 0.3499999940395355224609375) + (smoothstep(0.3499999940395355224609375, 0.60000002384185791015625, _5921) * fast::clamp(1.0 - (length(_5853 - float2(-0.02999999932944774627685546875, -0.039999999105930328369140625)) / (_5737 * 0.5)), 0.0, 1.0))) * (0.3499999940395355224609375 + (0.64999997615814208984375 * _3444)))) * Material.lookData[45].x) * _726.x));
            }
            else
            {
                _5941 = _5648;
            }
            float3 _6336;
            if (Material.lookData[52].y > 0.0)
            {
                float2 _5949 = _715 * Material.lookData[54].x;
                float2 _5950 = floor(_5949);
                float _5954 = floor((_5950.x * 10.0) + 0.5);
                float _5959 = _5954 - (floor((_5954 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5963 = floor((_5950.y * 10.0) + 0.5);
                float _5971 = ((34.0 * _5959) + 1.0) * _5959;
                float _5977 = (_5971 - (floor((_5971 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_5963 - (floor((_5963 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _5982 = _5977 - (floor((_5977 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5985 = ((34.0 * _5982) + 1.0) * _5982;
                float _5991 = (_5985 - (floor((_5985 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5959;
                float _5996 = _5991 - (floor((_5991 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5999 = ((34.0 * _5996) + 1.0) * _5996;
                float2 _6006 = _5950 + float2(3.099999904632568359375, 8.69999980926513671875);
                float _6010 = floor((_6006.x * 10.0) + 0.5);
                float _6015 = _6010 - (floor((_6010 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6019 = floor((_6006.y * 10.0) + 0.5);
                float _6027 = ((34.0 * _6015) + 1.0) * _6015;
                float _6033 = (_6027 - (floor((_6027 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6019 - (floor((_6019 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6038 = _6033 - (floor((_6033 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6041 = ((34.0 * _6038) + 1.0) * _6038;
                float _6047 = (_6041 - (floor((_6041 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6015;
                float _6052 = _6047 - (floor((_6047 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6055 = ((34.0 * _6052) + 1.0) * _6052;
                float2 _6062 = _5950 + float2(7.69999980926513671875, 1.89999997615814208984375);
                float _6066 = floor((_6062.x * 10.0) + 0.5);
                float _6071 = _6066 - (floor((_6066 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6075 = floor((_6062.y * 10.0) + 0.5);
                float _6083 = ((34.0 * _6071) + 1.0) * _6071;
                float _6089 = (_6083 - (floor((_6083 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6075 - (floor((_6075 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6094 = _6089 - (floor((_6089 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6097 = ((34.0 * _6094) + 1.0) * _6094;
                float _6103 = (_6097 - (floor((_6097 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6071;
                float _6108 = _6103 - (floor((_6103 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6111 = ((34.0 * _6108) + 1.0) * _6108;
                float3 _6120 = (float3((_5999 - (floor((_5999 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_6055 - (floor((_6055 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_6111 - (floor((_6111 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375) * 2.0) - float3(1.0);
                float2 _6122 = _5950 + float2(1.7000000476837158203125, 6.099999904632568359375);
                float _6126 = floor((_6122.x * 10.0) + 0.5);
                float _6131 = _6126 - (floor((_6126 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6135 = floor((_6122.y * 10.0) + 0.5);
                float _6143 = ((34.0 * _6131) + 1.0) * _6131;
                float _6149 = (_6143 - (floor((_6143 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6135 - (floor((_6135 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6154 = _6149 - (floor((_6149 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6157 = ((34.0 * _6154) + 1.0) * _6154;
                float _6163 = (_6157 - (floor((_6157 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6131;
                float _6168 = _6163 - (floor((_6163 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6171 = ((34.0 * _6168) + 1.0) * _6168;
                float2 _6179 = _5950 + float2(9.19999980926513671875, 2.2999999523162841796875);
                float _6183 = floor((_6179.x * 10.0) + 0.5);
                float _6188 = _6183 - (floor((_6183 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6192 = floor((_6179.y * 10.0) + 0.5);
                float _6200 = ((34.0 * _6188) + 1.0) * _6188;
                float _6206 = (_6200 - (floor((_6200 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6192 - (floor((_6192 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6211 = _6206 - (floor((_6206 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6214 = ((34.0 * _6211) + 1.0) * _6211;
                float _6220 = (_6214 - (floor((_6214 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6188;
                float _6225 = _6220 - (floor((_6220 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6228 = ((34.0 * _6225) + 1.0) * _6225;
                float2 _6237 = fract(_5949) - float2(0.3499999940395355224609375 + ((_6171 - (floor((_6171 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.001038062386214733123779296875), 0.3499999940395355224609375 + ((_6228 - (floor((_6228 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.001038062386214733123779296875));
                float2 _6238 = _5950 + float2(11.30000019073486328125, 4.19999980926513671875);
                float _6242 = floor((_6238.x * 10.0) + 0.5);
)msl")
        + std::string(R"msl(                float _6247 = _6242 - (floor((_6242 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6251 = floor((_6238.y * 10.0) + 0.5);
                float _6259 = ((34.0 * _6247) + 1.0) * _6247;
                float _6265 = (_6259 - (floor((_6259 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6251 - (floor((_6251 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6270 = _6265 - (floor((_6265 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6273 = ((34.0 * _6270) + 1.0) * _6270;
                float _6279 = (_6273 - (floor((_6273 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6247;
                float _6284 = _6279 - (floor((_6279 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6287 = ((34.0 * _6284) + 1.0) * _6284;
                _6336 = _5941 + (Material.lookData[53].xyz * ((((((powr(fast::clamp(dot(fast::normalize(_909 + (_6120 * 0.449999988079071044921875)), _4070), 0.0, 1.0) + 9.9999997473787516355514526367188e-05, 60.0) + (0.07999999821186065673828125 * powr(fast::clamp(dot(fast::normalize(_6120 + (_580 * 0.4000000059604644775390625)), _580), 0.0, 1.0) + 9.9999997473787516355514526367188e-05, 24.0))) * float(((_6287 - (floor((_6287 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375) < Material.lookData[54].y)) * fast::clamp(1.0 - (dot(_6237, _6237) * 9.0), 0.0, 1.0)) * fast::clamp(1.5 - precise::max(fwidth(_5949.x), fwidth(_5949.y)), 0.0, 1.0)) * Material.lookData[52].y) * _737.w));
            }
            else
            {
                _6336 = _5941;
            }
            float3 _6448;
            if (Material.lookData[55].x > 0.0)
            {
                float3 _6348 = floor((reflect(-_580, _909) * Material.lookData[57].x) + float3(0.5));
                float _6350 = _6348.z;
                float2 _6354 = _6348.xy + float2(_6350 * 3.7000000476837158203125, _6350 * 1.89999997615814208984375);
                float _6358 = floor((_6354.x * 10.0) + 0.5);
                float _6363 = _6358 - (floor((_6358 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6367 = floor((_6354.y * 10.0) + 0.5);
                float _6375 = ((34.0 * _6363) + 1.0) * _6363;
                float _6381 = (_6375 - (floor((_6375 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6367 - (floor((_6367 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6386 = _6381 - (floor((_6381 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6389 = ((34.0 * _6386) + 1.0) * _6386;
                float _6395 = (_6389 - (floor((_6389 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6363;
                float _6400 = _6395 - (floor((_6395 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6403 = ((34.0 * _6400) + 1.0) * _6400;
                float _6416 = fast::clamp(_4071, 0.0, 1.0);
                float _6418 = fast::clamp(dot(_578, _4070), 0.0, 1.0);
                float _6421 = ((_6416 * _6416) * (-0.999792635440826416015625)) + 1.00010001659393310546875;
                _6448 = _6336 + ((((Material.lookData[56].xyz * ((_1623.xyz * 0.699999988079071044921875) + float3(0.300000011920928955078125))) * ((powr((_6403 - (floor((_6403 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, 5.0) * 1.39999997615814208984375) + (powr(1.00010001659393310546875 - _911, 3.0) * 0.60000002384185791015625))) + float3((precise::min(0.000100777600891888141632080078125 / ((_6421 * _6421) * precise::max(0.100000001490116119384765625, _6418 * _6418)), 24.0) * fast::clamp(_1189 * 2.0, 0.0, 1.0)) * 0.119999997317790985107421875)) * ((Material.lookData[55].x * _737.w) * (0.449999988079071044921875 + (0.550000011920928955078125 * _3444))));
            }
            else
            {
                _6448 = _6336;
            }
            float3 _6553;
            if (Material.lookData[58].x > 0.0)
            {
                float2 _6467 = _715 - float2(Material.lookData[62].x, Material.lookData[62].y);
                float2 _6475;
                if (Material.lookData[62].w > 1.5)
                {
                    _6475 = float2(Material.lookData[63].x, Material.lookData[63].y);
                }
                else
                {
                    _6475 = float2(1.0 - Material.lookData[62].x, Material.lookData[62].y);
                }
                float2 _6476 = _715 - _6475;
                bool _6483;
                if (Material.lookData[62].w > 0.5)
                {
                    _6483 = dot(_6476, _6476) < dot(_6467, _6467);
                }
                else
                {
                    _6483 = false;
                }
                float2 _6487 = select(_6467, _6476, bool2(_6483)) / float2(Material.lookData[62].z);
                float3 _6488 = dfdx(_584);
                float3 _6489 = dfdy(_584);
                float3 _6502 = (cross(_6489, _909) * dfdx(_715).x) + (cross(_909, _6488) * dfdy(_715).x);
                float3 _6509 = dfdx(_584);
                float3 _6510 = dfdy(_584);
                float3 _6523 = (cross(_6510, _909) * dfdx(_715).y) + (cross(_909, _6509) * dfdy(_715).y);
                float2 _6530 = float2(dot(_578, _6502 * (((dot(_909, cross(_6488, _6489)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_6502, _6502) + 9.9999999600419720025001879548654e-13))), dot(_578, _6523 * (((dot(_909, cross(_6509, _6510)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_6523, _6523) + 9.9999999600419720025001879548654e-13))));
                float _6531 = length(_6487);
                float _6538 = fast::clamp((-dot(_6487, _6530)) / ((_6531 * length(_6530)) + 0.001000000047497451305389404296875), 0.0, 1.0);
                _6553 = _6448 + ((_1623.xyz * Material.lookData[59].xyz) * (((((_6538 * _6538) * smoothstep(0.1500000059604644775390625, 0.60000002384185791015625, _6531)) * (1.0 - smoothstep(0.800000011920928955078125, 1.0499999523162841796875, _6531))) * Material.lookData[58].x) * 1.5));
            }
            else
            {
                _6553 = _6448;
            }
            float3 _6606;
            if (Material.lookData[60].x > 0.0)
            {
                float2 _6572 = _715 - float2(Material.lookData[62].x, Material.lookData[62].y);
                float2 _6580;
                if (Material.lookData[62].w > 1.5)
                {
                    _6580 = float2(Material.lookData[63].x, Material.lookData[63].y);
                }
                else
                {
                    _6580 = float2(1.0 - Material.lookData[62].x, Material.lookData[62].y);
                }
                float2 _6581 = _715 - _6580;
                bool _6588;
                if (Material.lookData[62].w > 0.5)
                {
                    _6588 = dot(_6581, _6581) < dot(_6572, _6572);
                }
                else
                {
                    _6588 = false;
                }
                float2 _6592 = select(_6572, _6581, bool2(_6588)) / float2(Material.lookData[62].z);
                float _6597 = _6592.x;
                _6606 = _6553 * mix(float3(1.0), Material.lookData[61].xyz, float3(smoothstep(0.0500000007450580596923828125, 0.75, ((0.100000001490116119384765625 * _6597) * _6597) - _6592.y) * Material.lookData[60].x));
            }
            else
            {
                _6606 = _6553;
            }
            float3 _6622 = _6606 + (Material.rim.xyz * ((smoothstep(1.0 - Material.extra.x, 1.0, 1.0 - _911) * Material.rim.w) * (0.5 + (0.5 * _3444))));
            if (Material.switches.w > 2.5)
            {
                if (_1623.w < 0.0199999995529651641845703125)
                {
                    discard_fragment();
                }
                float _6630 = fast::clamp(_1623.w, 0.0, 1.0);
                _6853 = float4(fast::clamp(_6622, float3(0.0), float3(1.0)) * _6630, _6630);
                break;
            }
            float3 _6667;
            if (Material.through.x > 0.0)
            {
                uint2 _6643 = uint2(throughTexture.get_width(), throughTexture.get_height());
                float4 _6658 = throughTexture.read(uint2(int3(min(int2(gl_FragCoord.xy), (int2(int(_6643.x), int(_6643.y)) - int2(1))), 0).xy), 0);
                _6667 = (fast::clamp(_6622, float3(0.0), float3(1.0)) * (1.0 - (_6658.w * Material.through.x))) + (_6658.xyz * Material.through.x);
            }
            else
            {
                _6667 = _6622;
            }
            if (_1623.w < 0.0039215688593685626983642578125)
            {
                discard_fragment();
            }
            _6853 = float4(_6667, _1623.w);
            break;
        }
        bool _6678 = Material.shadowInfo.x > 0.5;
        float4 _6687;
        if (_6678)
        {
            _6687 = Material.color;
        }
        else
        {
            _6687 = Material.color * _465;
        }
        float4 _6694;
        if (Material.switches.x > 0.5)
        {
            _6694 = _6687 * _461;
        }
        else
        {
            _6694 = _6687;
        }
        float4 _6719;
        if (_470)
        {
            _6719 = _6694 * _474;
        }
        else
        {
            float4 _6717;
            if (Material.switches.y > 1.5)
            {
                _6717 = float4(_6694.xyz + _474.xyz, _6694.w * _474.w);
            }
            else
            {
                float4 _6706;
                if (Material.switches.y > 0.5)
                {
                    _6706 = _6694 * _474;
                }
                else
                {
                    _6706 = _6694;
                }
                _6717 = _6706;
            }
            _6719 = _6717;
        }
        float4 _6848;
        if (_6678)
        {
            float3 _6726 = fast::normalize(in.in_var_TEXCOORD5);
            float3 _6730 = fast::normalize(Material.toLight.xyz);
            float4 _6741 = Material.lightMatrix * float4(Material.eyeTime.xyz - in.in_var_TEXCOORD6, 1.0);
            float4 _6744 = _6741 / float4(_6741.w);
            float2 _6750 = float2(1.0 + _6744.x, 1.0 - _6744.y) * 0.5;
            bool _6753 = any(fast::clamp(_6750, float2(0.0), float2(1.0)) != _6750);
            float _6761;
            if (Material.shadowInfo.x > 1.5)
            {
                _6761 = 8000.0 * _6750.y;
            }
            else
            {
                _6761 = 1500.0;
            }
            float2 _6766 = (_6750 * Material.shadowInfo.z) - float2(0.5);
            float2 _6767 = floor(_6766);
            float2 _6768 = _6766 - _6767;
            int2 _6771 = int2(_6767);
            int2 _6772 = int2(int(Material.shadowInfo.z) - 1);
            int2 _6773 = clamp(_6771, int2(0), _6772);
            int2 _6775 = clamp(_6771 + int2(1), int2(0), _6772);
            int _6776 = _6773.x;
            int _6783 = _6775.x;
            float _6789 = _6768.x;
            bool _6811 = false;
            bool _6812 = true;
            bool _6813 = !_6753;
            float _6826;
            if (_6813)
            {
                _6826 = precise::min(fast::clamp(dot(_6726, _6730) * 3.0, 0.0, 1.0), (Material.shadowInfo.y < 0.5) ? 1.0 : (_6813 ? (1.0 - fast::clamp((precise::max(_6744.z - mix(mix(shadowMap.read(uint2(int3(_6776, _6773.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_6783, _6773.y, 0).xy), 0).x, _6789), mix(shadowMap.read(uint2(int3(_6776, _6775.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_6783, _6775.y, 0).xy), 0).x, _6789), _6768.y), 0.0) * _6761) - 0.300000011920928955078125, 0.0, 1.0)) : 1.0));
            }
            else
            {
                _6826 = 1.0;
            }
)msl")
        + std::string(R"msl(            float3 _6846 = (_6719.xyz * mix(_479, float3(1.0), float3(_6826))) + (fast::clamp(Material.specular.xyz * powr(precise::max(dot(_6726, fast::normalize(_6730 + fast::normalize(in.in_var_TEXCOORD6))), 0.0), precise::max(Material.specular.w, 0.100000001490116119384765625)), float3(0.0), float3(1.0)) * _6826);
            _6848 = float4(_6846.x, _6846.y, _6846.z, _6719.w);
        }
        else
        {
            float3 _6724 = _6719.xyz + in.in_var_TEXCOORD4;
            _6848 = float4(_6724.x, _6724.y, _6724.z, _6719.w);
        }
        if (_6848.w < 0.0039215688593685626983642578125)
        {
            discard_fragment();
        }
        _6853 = _6848;
        break;
    } while(false);
    out.out_var_SV_Target0 = _6853;
    return out;
}

)msl");
    return text.c_str();
}

// edge.vert.hlsl
inline const char* EdgeVertexMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Frame
{
    float4x4 viewProjection;
};

struct main0_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct main0_in
{
    float3 in_var_TEXCOORD0 [[attribute(0)]];
    float4 in_var_TEXCOORD1 [[attribute(1)]];
};

vertex main0_out main0(main0_in in [[stage_in]], constant type_Frame& Frame [[buffer(0)]])
{
    main0_out out = {};
    out.gl_Position = Frame.viewProjection * float4(in.in_var_TEXCOORD0, 1.0);
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD1.zyxw;
    return out;
}

)msl");
    return text.c_str();
}

// edge.frag.hlsl
inline const char* EdgeFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct main0_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment main0_out main0(main0_in in [[stage_in]])
{
    main0_out out = {};
    if (in.in_var_TEXCOORD0.w < 0.0039215688593685626983642578125)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = in.in_var_TEXCOORD0;
    return out;
}

)msl");
    return text.c_str();
}

// shadow.frag.hlsl
inline const char* ShadowFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct main0_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment main0_out main0(main0_in in [[stage_in]])
{
    main0_out out = {};
    if (in.in_var_TEXCOORD0.w < 0.0039215688593685626983642578125)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = float4(0.603921592235565185546875, 0.603921592235565185546875, 0.603921592235565185546875, in.in_var_TEXCOORD0.w);
    return out;
}

)msl");
    return text.c_str();
}

// cast.vert.hlsl
inline const char* CastVertexMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Frame
{
    float4x4 lightMatrix;
};

struct main0_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct main0_in
{
    float3 in_var_TEXCOORD0 [[attribute(0)]];
};

vertex main0_out main0(main0_in in [[stage_in]], constant type_Frame& Frame [[buffer(0)]])
{
    main0_out out = {};
    float4 _33 = Frame.lightMatrix * float4(in.in_var_TEXCOORD0, 1.0);
    float2 _38 = _33.xy + (float2(0.00048828125, -0.00048828125) * _33.w);
    out.gl_Position = float4(_38.x, _38.y, _33.z, _33.w);
    out.out_var_TEXCOORD0 = _33.zw;
    return out;
}

)msl");
    return text.c_str();
}

// cast.frag.hlsl
inline const char* CastFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct main0_out
{
    float out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment main0_out main0(main0_in in [[stage_in]])
{
    main0_out out = {};
    out.out_var_SV_Target0 = in.in_var_TEXCOORD0.x / in.in_var_TEXCOORD0.y;
    return out;
}

)msl");
    return text.c_str();
}

// fake.vert.hlsl
inline const char* FakeVertexMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Frame
{
    float4x4 toScreen;
    float4 shiftClip;
    float4 shiftWorld;
};

struct main0_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct main0_in
{
    float3 in_var_TEXCOORD0 [[attribute(0)]];
    float3 in_var_TEXCOORD1 [[attribute(1)]];
};

vertex main0_out main0(main0_in in [[stage_in]], constant type_Frame& Frame [[buffer(0)]])
{
    main0_out out = {};
    float4 _39 = Frame.toScreen * float4(in.in_var_TEXCOORD0, 1.0);
    float _53;
    if (Frame.shiftWorld.w < 0.0)
    {
        _53 = float(dot(in.in_var_TEXCOORD1, Frame.shiftWorld.xyz) > 0.0);
    }
    else
    {
        _53 = Frame.shiftWorld.w;
    }
    float2 _59 = _39.xy + (Frame.shiftClip.xy * _53);
    out.gl_Position = float4(_59.x, _59.y, _39.z, _39.w);
    out.out_var_TEXCOORD0 = _39.zw;
    return out;
}

)msl");
    return text.c_str();
}

// ray.frag.hlsl
inline const char* RayFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Material
{
    float4 diffuse;
    float4 switches;
    float4 toLight;
    float4 sun;
    float4 eye;
    float4 surface;
    float4 custom;
    float4 emissive;
    float4 albedoScale;
    float4 env;
    float4x4 lightMatrix;
    float4 shadowInfo;
    float4 shadowColor;
    float4 cameraRight;
    float4 cameraUp;
    float4 cameraForward;
    float4 mapOn;
    float4 mapOn2;
    float4 mapLoop;
    float4 mapLoop2;
    float4 sdfInfo;
    float4 headFront;
    float4 headUp;
    float4 headRight;
};

struct main0_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float3 in_var_TEXCOORD5 [[user(locn5)]];
    float3 in_var_TEXCOORD6 [[user(locn6)]];
};

fragment main0_out main0(main0_in in [[stage_in]], constant type_Material& Material [[buffer(0)]], texture2d<float> baseTexture [[texture(0)]], texture2d<float> envDiffuse [[texture(1)]], texture2d<float> envSpecular [[texture(2)]], texture2d<float> brdfLut [[texture(3)]], texture2d<float> normalMap [[texture(4)]], texture2d<float> normalSubMap [[texture(5)]], texture2d<float> smoothnessMap [[texture(6)]], texture2d<float> metalnessMap [[texture(7)]], texture2d<float> occlusionMap [[texture(8)]], texture2d<float> emissiveMap [[texture(9)]], texture2d<float> sdfMap [[texture(10)]], texture2d<float> shadowMap [[texture(11)]], sampler baseSampler [[sampler(0)]], sampler envDiffuseSampler [[sampler(1)]], sampler envSpecularSampler [[sampler(2)]], sampler brdfSampler [[sampler(3)]], sampler normalSampler [[sampler(4)]], sampler normalSubSampler [[sampler(5)]], sampler smoothnessSampler [[sampler(6)]], sampler metalnessSampler [[sampler(7)]], sampler occlusionSampler [[sampler(8)]], sampler emissiveSampler [[sampler(9)]], sampler sdfSampler [[sampler(10)]])
{
    main0_out out = {};
    bool _200 = Material.switches.x > 0.5;
    float4 _208;
    if (_200)
    {
        _208 = baseTexture.sample(baseSampler, in.in_var_TEXCOORD0);
    }
    else
    {
        _208 = float4(1.0);
    }
    float _212 = _208.w * Material.diffuse.w;
    if (_212 < 0.0039215688593685626983642578125)
    {
        discard_fragment();
    }
    float3 _227;
    if (_200)
    {
        _227 = _208.xyz * Material.diffuse.xyz;
    }
    else
    {
        _227 = Material.diffuse.xyz;
    }
    float3 _228 = _227 * float3(0.077399380505084991455078125);
    float3 _232 = powr((precise::max(_227, float3(9.9999997473787516355514526367188e-06)) + float3(0.054999999701976776123046875)) * float3(0.947867333889007568359375), float3(2.400000095367431640625));
    float _240;
    if (_227.x < 0.040449999272823333740234375)
    {
        _240 = _228.x;
    }
    else
    {
        _240 = _232.x;
    }
    float _248;
    if (_227.y < 0.040449999272823333740234375)
    {
        _248 = _228.y;
    }
    else
    {
        _248 = _232.y;
    }
    float _256;
    if (_227.z < 0.040449999272823333740234375)
    {
        _256 = _228.z;
    }
    else
    {
        _256 = _232.z;
    }
    float3 _261 = float3(_240, _248, _256) * Material.albedoScale.xyz;
    float _295;
    if (Material.mapOn.z > 0.5)
    {
        float4 _277 = smoothnessMap.sample(smoothnessSampler, (in.in_var_TEXCOORD0 * Material.mapLoop.z));
        float _278 = _277.x;
        float _292;
        if (Material.mapOn2.z > 1.5)
        {
            _292 = 1.0 - _278;
        }
        else
        {
            float _290;
            if (Material.mapOn2.z > 0.5)
            {
                _290 = 1.0 - sqrt(_278);
            }
            else
            {
                _290 = _278;
            }
            _292 = _290;
        }
        _295 = fast::clamp(_292 * Material.surface.x, 0.0, 1.0);
    }
    else
    {
        _295 = Material.surface.x;
    }
    float _311;
    if (Material.mapOn.w > 0.5)
    {
        _311 = fast::clamp(metalnessMap.sample(metalnessSampler, (in.in_var_TEXCOORD0 * Material.mapLoop.w)).x * Material.surface.y, 0.0, 1.0);
    }
    else
    {
        _311 = Material.surface.y;
    }
    float _327;
    if (Material.mapOn2.x > 0.5)
    {
        _327 = fast::clamp(occlusionMap.sample(occlusionSampler, (in.in_var_TEXCOORD0 * Material.mapLoop2.x)).x, 0.0, 1.0);
    }
    else
    {
        _327 = 1.0;
    }
    float _562;
    if (Material.sdfInfo.x > 0.5)
    {
        float3 _336 = fast::normalize(Material.toLight.xyz);
        float2 _351 = float2(1.0 - in.in_var_TEXCOORD0.x, in.in_var_TEXCOORD0.y);
        float4 _355 = sdfMap.sample(sdfSampler, in.in_var_TEXCOORD0);
        float4 _359 = sdfMap.sample(sdfSampler, _351);
        float4 _365 = sdfMap.sample(sdfSampler, in.in_var_TEXCOORD0);
        float _368 = precise::min(0.02999999932944774627685546875 + (0.3499999940395355224609375 * Material.sdfInfo.y), 0.100000001490116119384765625);
        float _374 = 1.0 / ((0.01200000010430812835693359375 + (0.300000011920928955078125 * Material.sdfInfo.y)) + ((40.0 * Material.sdfInfo.y) * Material.sdfInfo.y));
        float4 _377;
        float4 _380;
        _377 = float4(0.001000000047497451305389404296875);
        _380 = _365 * 0.001000000047497451305389404296875;
        for (int _382 = 0; _382 < 40; )
        {
            float _386 = float(_382);
            float _387 = _386 + 0.5;
            float _389 = _386 * 2.399960041046142578125;
            float _399 = _368 * 0.0949999988079071044921875;
            float4 _403 = sdfMap.sample(sdfSampler, (in.in_var_TEXCOORD0 + (float2(cos(_389), sin(_389)) * (sqrt(_387 * 0.02500000037252902984619140625) * _368))), gradient2d(float2(_399, 0.0), float2(0.0, _399)));
            float4 _405 = (_403 - _365) * _374;
            float4 _409 = fast::clamp(float4(1.0) - ((_405 * _405) * 0.25), float4(0.0), float4(1.0));
            float4 _421 = _409 * (_409 * (exp(_387 * (-0.0500000007450580596923828125)) * fast::clamp(precise::max(precise::max(_403.x, _403.y), _403.z) * 40.0, 0.0, 1.0)));
            _377 += _421;
            _380 += (_403 * _421);
            _382++;
            continue;
        }
        float4 _423 = _380 / _377;
        float4 _427 = sdfMap.sample(sdfSampler, _351);
        float4 _430;
        float4 _433;
        _430 = float4(0.001000000047497451305389404296875);
        _433 = _427 * 0.001000000047497451305389404296875;
        for (int _435 = 0; _435 < 40; )
        {
            float _439 = float(_435);
            float _440 = _439 + 0.5;
            float _442 = _439 * 2.399960041046142578125;
            float _452 = _368 * 0.0949999988079071044921875;
            float4 _456 = sdfMap.sample(sdfSampler, (_351 + (float2(cos(_442), sin(_442)) * (sqrt(_440 * 0.02500000037252902984619140625) * _368))), gradient2d(float2(_452, 0.0), float2(0.0, _452)));
            float4 _458 = (_456 - _427) * _374;
            float4 _462 = fast::clamp(float4(1.0) - ((_458 * _458) * 0.25), float4(0.0), float4(1.0));
            float4 _474 = _462 * (_462 * (exp(_440 * (-0.0500000007450580596923828125)) * fast::clamp(precise::max(precise::max(_456.x, _456.y), _456.z) * 40.0, 0.0, 1.0)));
            _430 += _474;
            _433 += (_456 * _474);
            _435++;
            continue;
        }
        float4 _476 = _433 / _430;
        float _481 = fast::clamp((dot(_336, Material.headRight.xyz) * 8.3333339691162109375) + 0.5, 0.0, 1.0);
        float _488;
        if (Material.sdfInfo.z > 0.5)
        {
            _488 = 1.0 - _481;
        }
        else
        {
            _488 = _481;
        }
        bool _491 = Material.sdfInfo.w > 0.5;
        float _500;
        if (_491)
        {
            _500 = (_423.x + _423.y) * 0.5;
        }
        else
        {
            _500 = _423.x;
        }
        float _509;
        if (_491)
        {
            _509 = (_476.x + _476.y) * 0.5;
        }
        else
        {
            _509 = _476.x;
        }
        float _523;
        if (_491)
        {
            _523 = precise::max(precise::max(_355.x, _355.y), precise::max(_359.x, _359.y));
        }
        else
        {
            _523 = precise::max(_355.x, _359.x);
        }
        float3 _525 = _336 - (Material.headUp.xyz * dot(_336, Material.headUp.xyz));
        float _526 = length(_525);
        float _536 = _500 * 40.0;
        float _545 = _509 * 40.0;
        _562 = _327 * mix(1.0, smoothstep(-Material.sdfInfo.y, Material.sdfInfo.y, mix((_500 + (0.5 * fast::clamp(_536 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _536, 0.0, 1.0)), (_509 + (0.5 * fast::clamp(_545 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _545, 0.0, 1.0)), _488) - ((acos(fast::clamp(dot(_525, Material.headFront.xyz) / precise::max(_526, 9.9999997473787516355514526367188e-05), -1.0, 1.0)) * 0.3183098733425140380859375) * fast::clamp(_526 * 20.0, 0.0, 1.0))), fast::clamp(_523 * 40.0, 0.0, 1.0));
    }
    else
    {
        _562 = _327;
    }
    int _566 = int(Material.surface.w + 0.5);
    bool _578;
    if (any((Material.emissive.xyz * Material.emissive.w) > float3(0.0)))
    {
        _578 = _566 == 0;
    }
    else
    {
        _578 = false;
    }
    int _579 = _578 ? 2 : _566;
    float _584 = 1.0 - _311;
    float3 _585 = _261 * _584;
    float3 _589 = mix(float3(fast::clamp(0.07999999821186065673828125 * Material.surface.z, 0.0, 1.0)), precise::max(float3(0.0199999995529651641845703125), _261), float3(_311));
    float3 _605;
    float3 _606;
    if (_579 != 0)
    {
        float3 _604;
        if (_579 != 4)
        {
            _604 = Material.custom.yzw * _584;
        }
        else
        {
            _604 = Material.custom.yzw;
        }
        _605 = _604;
        _606 = float3(dot(_589, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)));
    }
    else
    {
        _605 = Material.custom.yzw;
        _606 = _589;
    }
    float3 _610 = Material.eye.xyz - in.in_var_TEXCOORD6;
    float3 _611 = fast::normalize(in.in_var_TEXCOORD6);
    float3 _612 = fast::normalize(in.in_var_TEXCOORD5);
    bool _621;
    if ((isunordered(Material.mapOn.x, 0.5) || Material.mapOn.x <= 0.5))
    {
        _621 = Material.mapOn.y > 0.5;
    }
    else
    {
        _621 = true;
    }
    float3 _715;
    if (_621)
    {
        bool _624 = Material.mapOn.x > 0.5;
        float3 _643;
        if (_624)
        {
            float3 _636 = (normalMap.sample(normalSampler, (in.in_var_TEXCOORD0 * Material.mapLoop.x)).xyz * 2.0) - float3(1.0);
            float2 _640 = _636.xy * Material.mapLoop2.z;
            _643 = fast::normalize(float3(_640.x, _640.y, _636.z));
        }
        else
        {
            _643 = float3(0.0, 0.0, 1.0);
        }
        float3 _678;
        if (Material.mapOn.y > 0.5)
        {
            float4 _655 = normalSubMap.sample(normalSubSampler, (in.in_var_TEXCOORD0 * Material.mapLoop.y));
            float3 _658 = (_655.xyz * 2.0) - float3(1.0);
            float2 _662 = _658.xy * Material.mapLoop2.w;
            float3 _664 = fast::normalize(float3(_662.x, _662.y, _658.z));
            float3 _677;
            if (_624)
            {
                float3 _668 = _643 + float3(0.0, 0.0, 1.0);
                float3 _669 = _664 * float3(-1.0, -1.0, 1.0);
                _677 = fast::normalize(((_668 * dot(_668, _669)) / float3(_668.z)) - _669);
            }
            else
            {
                _677 = _664;
            }
            _678 = _677;
        }
        else
        {
            _678 = _643;
        }
        float2 _681 = dfdx(in.in_var_TEXCOORD0);
        float2 _682 = dfdy(in.in_var_TEXCOORD0);
        float3 _683 = cross(dfdy(_610), _612);
        float3 _684 = cross(_612, dfdx(_610));
        float3 _689 = (_683 * _681.x) + (_684 * _682.x);
        float3 _694 = (_683 * _681.y) + (_684 * _682.y);
)msl")
        + std::string(R"msl(        _715 = fast::normalize(((fast::normalize(_689 * (1.0 / (dot(_689, _689) + 9.9999999747524270787835121154785e-07))) * _678.x) + ((-fast::normalize(_694 * (1.0 / (dot(_694, _694) + 9.9999999747524270787835121154785e-07)))) * _678.y)) + (_612 * _678.z));
    }
    else
    {
        _715 = _612;
    }
    float3 _719 = fast::normalize(Material.toLight.xyz);
    float3 _720 = _611 + _719;
    float3 _721 = fast::normalize(_720);
    float _723 = fast::clamp(dot(_715, _721), 0.0, 1.0);
    float _724 = dot(_715, _719);
    float _725 = fast::clamp(_724, 0.0, 1.0);
    float _727 = fast::clamp(dot(_611, _721), 0.0, 1.0);
    float _728 = dot(_715, _611);
    float _729 = abs(_728);
    float _730 = _729 + 9.9999997473787516355514526367188e-06;
    float _731 = 1.0 - _295;
    float _733 = precise::max(_731 * _731, 0.001000000047497451305389404296875);
    bool _742;
    if (Material.shadowInfo.x > 0.5)
    {
        _742 = Material.shadowInfo.y > 0.5;
    }
    else
    {
        _742 = false;
    }
    float _905;
    if (_742)
    {
        bool _747 = Material.shadowInfo.w > 0.0;
        float3 _752;
        if (_747)
        {
            _752 = _612 * 0.07999999821186065673828125;
        }
        else
        {
            _752 = float3(0.0);
        }
        float _904;
        do
        {
            float4 _762 = Material.lightMatrix * float4(_610 + _752, 1.0);
            float4 _765 = _762 / float4(_762.w);
            float2 _771 = float2(1.0 + _765.x, 1.0 - _765.y) * 0.5;
            if (any(fast::clamp(_771, float2(0.0), float2(1.0)) != _771))
            {
                _904 = 1.0;
                break;
            }
            float _787;
            if (_747)
            {
                _787 = Material.shadowInfo.w;
            }
            else
            {
                float _786;
                if (Material.shadowInfo.x > 1.5)
                {
                    _786 = 8000.0 * _771.y;
                }
                else
                {
                    _786 = 1500.0;
                }
                _787 = _786;
            }
            float _790 = 1.0 / Material.shadowInfo.z;
            float _791 = _747 ? 0.15399999916553497314453125 : 0.2999999821186065673828125;
            float2 _792 = dfdx(_771);
            float2 _793 = dfdy(_771);
            float _794 = _765.z;
            float _795 = dfdx(_794);
            float _796 = dfdy(_794);
            float _797 = _792.x;
            float _798 = _793.y;
            float _800 = _792.y;
            float _801 = _793.x;
            float _803 = (_797 * _798) - (_800 * _801);
            float2 _818;
            if (abs(_803) > 9.9999999600419720025001879548654e-13)
            {
                _818 = float2((_795 * _798) - (_796 * _800), (_796 * _797) - (_795 * _801)) / float2(_803);
            }
            else
            {
                _818 = float2(0.0);
            }
            float _819 = Material.shadowInfo.z / _787;
            float2 _824 = fast::clamp(_818, float2(_819 * (-3.0)), float2(3.0 * _819));
            float _826;
            float _829;
            int _831;
            _826 = 0.0;
            _829 = 0.0;
            _831 = -2;
            float _827;
            float _830;
            for (; _831 <= 2; _826 = _827, _829 = _830, _831++)
            {
                _827 = _826;
                _830 = _829;
                for (int _840 = -2; _840 <= 2; )
                {
                    float _844 = float(_840);
                    float _847 = float(_831);
                    float _850 = (3.0 - abs(_844)) * (3.0 - abs(_847));
                    float2 _852 = float2(_844, _847) * _790;
                    float2 _855 = ((_771 + _852) * Material.shadowInfo.z) - float2(0.5);
                    float2 _856 = floor(_855);
                    float2 _857 = _855 - _856;
                    int2 _860 = int2(_856);
                    int2 _861 = int2(int(Material.shadowInfo.z) - 1);
                    int2 _862 = clamp(_860, int2(0), _861);
                    int2 _864 = clamp(_860 + int2(1), int2(0), _861);
                    int _865 = _862.x;
                    int _872 = _864.x;
                    float _878 = _857.x;
                    _827 += _850;
                    _830 += (_850 * (1.0 - fast::clamp((precise::max((_794 + dot(_824, _852)) - mix(mix(shadowMap.read(uint2(int3(_865, _862.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_872, _862.y, 0).xy), 0).x, _878), mix(shadowMap.read(uint2(int3(_865, _864.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_872, _864.y, 0).xy), 0).x, _878), _857.y), 0.0) * _787) - _791, 0.0, 1.0)));
                    _840++;
                    continue;
                }
            }
            _904 = _829 / _826;
            break;
        } while(false);
        _905 = _904;
    }
    else
    {
        _905 = 1.0;
    }
    float _911 = fast::clamp((abs(_725) + (2.0 * _562)) - 1.0, 0.0, 1.0) * _905;
    float _916 = _733 * (0.5 + ((2.0 * _727) * _727));
    float _918 = 1.0 - precise::max(_730, 0.100000001490116119384765625);
    float _919 = _918 * _918;
    float _923 = 1.0 - _725;
    float _924 = _923 * _923;
    float3 _968;
    if (_579 == 8)
    {
        _968 = mix(_605, float3(1.0), float3(smoothstep(Material.custom.x - 0.0199999995529651641845703125, Material.custom.x, ((_724 * 0.5) + 0.5) * _911)));
    }
    else
    {
        float3 _960;
        if (_579 == 9)
        {
            float _945 = 1.0 - _727;
            float _946 = _945 * _945;
            _960 = mix(_605, float3(1.0), float3(fast::clamp(((_724 * Material.custom.x) + 1.0) - Material.custom.x, 0.0, 1.0) * (_562 * _905))) * (float3(1.0) - mix(_606, float3(fast::clamp(dot(_606, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3((_946 * _946) * _945)));
        }
        else
        {
            _960 = float3((((mix(1.0, _916, (_919 * _919) * _918) * mix(1.0, _916, (_924 * _924) * _923)) * mix(1.0, 0.662251651287078857421875, _733)) * _725) * _911);
        }
        _968 = _960;
    }
    bool _969 = _579 == 5;
    float3 _1175;
    if (_969)
    {
        float _1131 = _733 * _733;
        float _1135 = (((_723 * _1131) - _723) * _723) + 1.0;
        float _1138 = 1.0 - _733;
        float _1152 = 1.0 - _727;
        float _1153 = _1152 * _1152;
        float3 _1156 = float3((_1153 * _1153) * _1152);
        _1175 = mix(mix(_606, float3(fast::clamp(dot(_606, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), _1156) * ((_1131 / (_1135 * _1135)) * (0.5 / ((_725 * ((_730 * _1138) + _733)) + (_730 * ((_725 * _1138) + _733))))), mix(_605, float3(1.0), _1156) * (0.125 * (((2.0 + (1.0 / _733)) * powr(1.0 - (_723 * _723), 0.5 / _733)) / ((_725 + _730) - (_725 * _730)))), float3(Material.custom.x));
    }
    else
    {
        float3 _1130;
        if (_579 == 6)
        {
            float _1083 = 1.0 - Material.custom.x;
            float _1085 = precise::max(_1083 * _1083, 0.001000000047497451305389404296875);
            float _1086 = _733 * _733;
            float _1090 = (((_723 * _1086) - _723) * _723) + 1.0;
            float _1093 = 1.0 - _733;
            float _1107 = 1.0 - _727;
            float _1108 = _1107 * _1107;
            float _1110 = (_1108 * _1108) * _1107;
            float _1114 = _1085 * _1085;
            float _1118 = (((_723 * _1114) - _723) * _723) + 1.0;
            float _1124 = (_1114 / (_1118 * _1118)) / (((4.0 * _727) * _727) + 9.9999997473787516355514526367188e-06);
            float _1125 = mix(0.039999999105930328369140625, 1.0, _1110);
            _1130 = mix(mix(_606, float3(fast::clamp(dot(_606, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(_1110)) * ((_1086 / (_1090 * _1090)) * (0.5 / ((_725 * ((_730 * _1093) + _733)) + (_730 * ((_725 * _1093) + _733))))), float4(_1124, _1124, _1124, _1125).xyz, float3(_1125));
        }
        else
        {
            float3 _1082;
            if (_579 == 4)
            {
                float _1076 = exp2((10.0 * _295) + 1.0);
                _1082 = float3(((_1076 + 2.0) * 0.125) * powr(_723, _1076));
            }
            else
            {
                float3 _1073;
                if (_579 == 3)
                {
                    float3 _1025 = float3(dot(_715, Material.cameraRight.xyz), dot(_715, Material.cameraUp.xyz), dot(_715, Material.cameraForward.xyz));
                    float3 _1029 = float3(dot(_721, Material.cameraRight.xyz), dot(_721, Material.cameraUp.xyz), dot(_721, Material.cameraForward.xyz));
                    float3 _1032 = _1025 * _605.x;
                    float3 _1034 = fast::normalize(cross(_1025, float3(0.0, 1.0, 0.0)) + _1032);
                    float _1040 = rsqrt(1.0 - (Material.custom.x * 0.89999997615814208984375));
                    float _1042 = 1.0 / (_733 * _1040);
                    float _1043 = _1040 / _733;
                    float _1045 = dot(_1034, _1029) * _1042;
                    float _1048 = dot(fast::normalize(cross(_1025, _1034) + _1032), _1029) * _1043;
                    float _1052 = ((_1045 * _1045) + (_1048 * _1048)) + (_723 * _723);
                    float _1056 = 1.0 - _733;
                    float _1066 = 1.0 - _727;
                    float _1067 = _1066 * _1066;
                    _1073 = mix(_606, float3(1.0), float3((_1067 * _1067) * _1066)) * (((_1042 * _1043) / (_1052 * _1052)) * (0.5 / ((_725 * ((_730 * _1056) + _733)) + (_730 * ((_725 * _1056) + _733)))));
                }
                else
                {
                    float _985 = _733 * _733;
                    float _989 = (((_723 * _985) - _723) * _723) + 1.0;
                    float _992 = 1.0 - _733;
                    float _1006 = 1.0 - _727;
                    float _1007 = _1006 * _1006;
                    _1073 = mix(_606, float3(fast::clamp(dot(_606, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3((_1007 * _1007) * _1006)) * ((_985 / (_989 * _989)) * (0.5 / ((_725 * ((_730 * _992) + _733)) + (_730 * ((_725 * _992) + _733)))));
                }
                _1082 = _1073;
            }
            _1130 = _1082;
        }
        _1175 = _1130;
    }
    bool _1178 = _579 != 1;
    bool _1182;
    if (_1178)
    {
        _1182 = _579 == 7;
    }
    else
    {
        _1182 = true;
    }
    float3 _1196;
    if (_1182)
    {
        _1196 = ((_605 * _924) * powr(1.0 - fast::clamp(-_724, 0.0, 1.0), 3.0 / (Material.custom.x + 0.001000000047497451305389404296875))) * fast::clamp(Material.custom.x - 0.039999999105930328369140625, 0.0, 1.0);
    }
    else
    {
        _1196 = float3(0.0);
    }
    float3 _1210 = -_611;
    float3 _1267;
    if (_969)
    {
        float _1250 = 0.069989979267120361328125 - _729;
        float _1258 = (_731 * 2.0) + (-1.2999999523162841796875);
        float _1262 = precise::max(1.0 - (_1258 * _1258), 0.4000000059604644775390625) * ((0.23999999463558197021484375 * exp2((_1250 * _1250) * (-50.0))) + ((0.999989986419677734375 - _729) * 0.20000000298023223876953125));
        _1267 = (_605 * _1262) + float3(_1262 * 0.02999999932944774627685546875);
    }
    else
    {
        float4 _1223 = brdfLut.sample(brdfSampler, float2(_730, _295), level(0.0));
        float3 _1224 = _1223.xyz;
        float3 _1225 = _1224 * float3(0.077399380505084991455078125);
        float3 _1229 = powr((precise::max(_1224, float3(9.9999997473787516355514526367188e-06)) + float3(0.054999999701976776123046875)) * float3(0.947867333889007568359375), float3(2.400000095367431640625));
        float _1237;
        if (_1223.x < 0.040449999272823333740234375)
        {
            _1237 = _1225.x;
        }
        else
        {
            _1237 = _1229.x;
        }
        float _1245;
        if (_1223.y < 0.040449999272823333740234375)
        {
            _1245 = _1225.y;
        }
        else
        {
            _1245 = _1229.y;
        }
        _1267 = (_606 * _1237) + float3(_1245);
    }
)msl")
        + std::string(R"msl(    float3 _1286;
    if (_579 == 3)
    {
        float3 _1273 = _715 * _605.x;
        float3 _1278 = fast::normalize(cross(_715, fast::normalize(cross(_715, float3(0.0, 1.0, 0.0)) + _1273)) + _1273);
        _1286 = reflect(_1210, fast::normalize(mix(_715, cross(cross(_1210, _1278), _1278), float3(Material.custom.x * Material.custom.x))));
    }
    else
    {
        _1286 = reflect(_1210, _715);
    }
    float3 _1289 = fast::clamp(_715, float3(-1.0), float3(1.0));
    float4 _1300 = envDiffuse.sample(envDiffuseSampler, float2(0.5 - (precise::atan2(_1289.x, _1289.z) * 0.15915493667125701904296875), acos(_1289.y) * 0.3183098733425140380859375), level(0.0));
    float _1301 = _1300.w;
    float3 _1305 = _1300.xyz * (_1301 / (1.0009765625 - _1301));
    float3 _1306 = fast::clamp(_1286, float3(-1.0), float3(1.0));
    float2 _1315 = float2(0.5 - (precise::atan2(_1306.x, _1306.z) * 0.15915493667125701904296875), acos(_1306.y) * 0.3183098733425140380859375);
    float4 _1319 = envSpecular.sample(envSpecularSampler, _1315, level(mix(Material.env.x, 0.0, _295 * _295)));
    float _1320 = _1319.w;
    float3 _1327 = _1305 * Material.env.y;
    float3 _1328 = (_1319.xyz * (_1320 / (1.0009765625 - _1320))) * _1267;
    float3 _1394;
    float3 _1395;
    if (_579 == 6)
    {
        float _1377 = 0.999989986419677734375 - _729;
        float _1378 = _1377 * _1377;
        float4 _1386 = envSpecular.sample(envSpecularSampler, _1315, level(mix(Material.env.x, 0.0, Material.custom.x * Material.custom.x)));
        float _1387 = _1386.w;
        _1394 = _1327;
        _1395 = mix(_1328, _1386.xyz * (_1387 / (1.0009765625 - _1387)), float3(0.039999999105930328369140625 + ((precise::max(Material.custom.x, 0.039999999105930328369140625) - 0.039999999105930328369140625) * ((_1378 * _1378) * _1377))));
    }
    else
    {
        bool _1336;
        if (_1178)
        {
            _1336 = _579 == 7;
        }
        else
        {
            _1336 = true;
        }
        bool _1341;
        if (!_1336)
        {
            _1341 = _579 == 4;
        }
        else
        {
            _1341 = true;
        }
        float3 _1372;
        if (_1341)
        {
            float3 _1347 = fast::clamp(-_715, float3(-1.0), float3(1.0));
            float4 _1358 = envDiffuse.sample(envDiffuseSampler, float2(0.5 - (precise::atan2(_1347.x, _1347.z) * 0.15915493667125701904296875), acos(_1347.y) * 0.3183098733425140380859375), level(0.0));
            float _1359 = _1358.w;
            _1372 = _1327 + (((((_1305 + (_1358.xyz * (_1359 / (1.0009765625 - _1359)))) * _605) * Material.custom.x) * 0.5) * Material.env.w);
        }
        else
        {
            _1372 = _1327;
        }
        _1394 = _1372;
        _1395 = _1328;
    }
    float3 _1409 = ((((((_968 + (_1196 * _905)) * Material.sun.xyz) + (Material.shadowColor.xyz * (1.0 - _905))) + (_1394 * _562)) * _585) + ((_1175 * (_725 * _911)) * Material.sun.xyz)) + ((_1395 * Material.env.z) * fast::clamp((powr(_730 + _562, _295) - 1.0) + _562, 0.0, 1.0));
    bool _1410 = _579 == 4;
    float3 _1467;
    if (_1410)
    {
        float3 _1422 = fast::clamp(fast::normalize(_1210 - ((((_715 - (_611 * _728)) * Material.custom.x) * 0.039999999105930328369140625) * 8.0)), float3(-1.0), float3(1.0));
        float4 _1433 = envSpecular.sample(envSpecularSampler, float2(0.5 - (precise::atan2(_1422.x, _1422.z) * 0.15915493667125701904296875), acos(_1422.y) * 0.3183098733425140380859375), level(0.0));
        float _1434 = _1433.w;
        float3 _1442 = -_719;
        float _1449 = 1.0 - fast::clamp(_728, 0.0, 1.0);
        float _1450 = _1449 * _1449;
        _1467 = mix((_1433.xyz * (_1434 / (1.0009765625 - _1434))) * precise::max(float3(0.0199999995529651641845703125), _585), _1409, mix(_606, float3(1.0), float3(((_1450 * _1450) * _1449) / (40.0 - (39.0 * _295)))) * _212) + (((_605 * Material.custom.x) * mix(_606, float3(1.0), float3(1.0 - fast::clamp(dot(fast::normalize(_720 * float3(0.5)), _1442), 0.0, 1.0)))) * fast::clamp(dot(_715, _1442), 0.0, 1.0));
    }
    else
    {
        _1467 = _1409;
    }
    float3 _1469 = Material.emissive.xyz * float3(0.077399380505084991455078125);
    float3 _1473 = powr((precise::max(Material.emissive.xyz, float3(9.9999997473787516355514526367188e-06)) + float3(0.054999999701976776123046875)) * float3(0.947867333889007568359375), float3(2.400000095367431640625));
    float _1481;
    if (Material.emissive.x < 0.040449999272823333740234375)
    {
        _1481 = _1469.x;
    }
    else
    {
        _1481 = _1473.x;
    }
    float _1489;
    if (Material.emissive.y < 0.040449999272823333740234375)
    {
        _1489 = _1469.y;
    }
    else
    {
        _1489 = _1473.y;
    }
    float _1497;
    if (Material.emissive.z < 0.040449999272823333740234375)
    {
        _1497 = _1469.z;
    }
    else
    {
        _1497 = _1473.z;
    }
    float3 _1545;
    if (Material.mapOn2.y > 0.5)
    {
        float4 _1510 = emissiveMap.sample(emissiveSampler, (in.in_var_TEXCOORD0 * Material.mapLoop2.y));
        float3 _1513 = _1510.xyz * _1510.w;
        float3 _1514 = _1513 * float3(0.077399380505084991455078125);
        float3 _1518 = powr((precise::max(_1513, float3(9.9999997473787516355514526367188e-06)) + float3(0.054999999701976776123046875)) * float3(0.947867333889007568359375), float3(2.400000095367431640625));
        float _1526;
        if (_1513.x < 0.040449999272823333740234375)
        {
            _1526 = _1514.x;
        }
        else
        {
            _1526 = _1518.x;
        }
        float _1534;
        if (_1513.y < 0.040449999272823333740234375)
        {
            _1534 = _1514.y;
        }
        else
        {
            _1534 = _1518.y;
        }
        float _1542;
        if (_1513.z < 0.040449999272823333740234375)
        {
            _1542 = _1514.z;
        }
        else
        {
            _1542 = _1518.z;
        }
        _1545 = float3(_1526, _1534, _1542) * Material.emissive.xyz;
    }
    else
    {
        _1545 = float3(_1481, _1489, _1497);
    }
    float3 _1557;
    if (_579 == 2)
    {
        _1557 = _1467 + ((_1545 * Material.emissive.w) * mix(float3(1.0), float3(0.60000002384185791015625, 0.449999988079071044921875, 0.25), float3(powr(1.0 - fast::clamp(_728, 0.0, 1.0), 2.5))));
    }
    else
    {
        _1557 = _1467;
    }
    float4 _1564 = float4(_1557 * Material.sun.w, 4.0);
    float4 _1565 = _1564 * 1.4249999523162841796875;
    float4 _1573 = (((_1564 * (_1565 + float4(0.0500000007450580596923828125))) + float4(0.0040000001899898052215576171875)) / ((_1564 * (_1565 + float4(0.60000002384185791015625))) + float4(0.0491000004112720489501953125))) - float4(0.082099996507167816162109375);
    float3 _1578 = precise::max(float3(6.1035199905745685100555419921875e-05), fast::clamp(_1573.xyz / _1573.www, float3(0.0), float3(1.0)));
    out.out_var_SV_Target0 = float4(precise::min(_1578 * 12.9200000762939453125, (powr(precise::max(_1578, float3(0.00313066993840038776397705078125)), float3(0.4166666567325592041015625)) * 1.05499994754791259765625) - float3(0.054999999701976776123046875)), _1410 ? 1.0 : _212);
    return out;
}

)msl");
    return text.c_str();
}

// sky.vert.hlsl
inline const char* SkyVertexMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct main0_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

vertex main0_out main0(uint gl_VertexIndex [[vertex_id]])
{
    main0_out out = {};
    float2 _28 = (float2(float((gl_VertexIndex << 1u) & 2u), float(gl_VertexIndex & 2u)) * 2.0) - float2(1.0);
    out.gl_Position = float4(_28, 1.0, 1.0);
    out.out_var_TEXCOORD0 = _28;
    return out;
}

)msl");
    return text.c_str();
}

// sky.frag.hlsl
inline const char* SkyFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Sky
{
    float4 forward;
    float4 right;
    float4 up;
};

struct main0_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment main0_out main0(main0_in in [[stage_in]], constant type_Sky& Sky [[buffer(0)]], texture2d<float> skybox [[texture(0)]], sampler skySampler [[sampler(0)]])
{
    main0_out out = {};
    float3 _83 = fast::clamp(fast::normalize((Sky.forward.xyz + (Sky.right.xyz * in.in_var_TEXCOORD0.x)) + (Sky.up.xyz * in.in_var_TEXCOORD0.y)), float3(-1.0), float3(1.0));
    float4 _94 = skybox.sample(skySampler, float2(0.5 - (precise::atan2(_83.x, _83.z) * 0.15915493667125701904296875), acos(_83.y) * 0.3183098733425140380859375), level(0.0));
    float3 _107;
    if (Sky.right.w > 0.5)
    {
        float _101 = _94.w;
        _107 = _94.xyz * (_101 / (1.0009765625 - _101));
    }
    else
    {
        _107 = _94.xyz;
    }
    float4 _114 = float4(_107 * Sky.forward.w, 4.0);
    float4 _115 = _114 * 1.4249999523162841796875;
    float4 _123 = (((_114 * (_115 + float4(0.0500000007450580596923828125))) + float4(0.0040000001899898052215576171875)) / ((_114 * (_115 + float4(0.60000002384185791015625))) + float4(0.0491000004112720489501953125))) - float4(0.082099996507167816162109375);
    float3 _128 = precise::max(float3(6.1035199905745685100555419921875e-05), fast::clamp(_123.xyz / _123.www, float3(0.0), float3(1.0)));
    out.out_var_SV_Target0 = float4(precise::min(_128 * 12.9200000762939453125, (powr(precise::max(_128, float3(0.00313066993840038776397705078125)), float3(0.4166666567325592041015625)) * 1.05499994754791259765625) - float3(0.054999999701976776123046875)), 1.0);
    return out;
}

)msl");
    return text.c_str();
}

// alt.frag.hlsl
inline const char* AltFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Material
{
    float4 color;
    float4 toLight;
    float4 eye;
    float4 specular;
    float4 cameraRight;
    float4 cameraUp;
    float4 shadowTint;
    float4x4 lightMatrix;
    float4 shadowInfo;
    float4 base;
    float4 highlight;
    float4 selfMul;
    float4 reflection;
    float4 images;
    float4 normalInfo;
    float4 edge;
    float4 shadowUse;
    float4 lighting;
    float4 fills;
    float4 fillOn;
    float4 sdfA;
    float4 sdfB;
    float4 sdfC;
    float4x4 mmdMatrix;
    float4 esInfo;
    float4 mmdLight;
    float4 aoInfo;
    float4 pane;
    float4 headFront;
    float4 headUp;
    float4 headRight;
    float4 headCenter;
};

struct main0_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float3 in_var_TEXCOORD5 [[user(locn5)]];
    float3 in_var_TEXCOORD6 [[user(locn6)]];
};

fragment main0_out main0(main0_in in [[stage_in]], constant type_Material& Material [[buffer(0)]], texture2d<float> baseTexture [[texture(0)]], texture2d<float> toonTexture [[texture(1)]], texture2d<float> sphereTexture [[texture(2)]], texture2d<float> hintTexture [[texture(3)]], texture2d<float> shadowColorTexture [[texture(4)]], texture2d<float> highlightTexture [[texture(5)]], texture2d<float> biasTexture [[texture(6)]], texture2d<float> normalTexture [[texture(7)]], texture2d<float> edgeTexture [[texture(8)]], texture2d<float> sdfMap [[texture(9)]], texture2d<float> shadowMap [[texture(10)]], texture2d<float> dropMask [[texture(11)]], texture2d<float> depthMap [[texture(12)]], texture2d<float> mmdShadowMap [[texture(13)]], texture2d<float> aoMap [[texture(14)]], sampler baseSampler [[sampler(0)]], sampler toonSampler [[sampler(1)]], sampler sphereSampler [[sampler(2)]], sampler hintSampler [[sampler(3)]], sampler shadowColorSampler [[sampler(4)]], sampler highlightSampler [[sampler(5)]], sampler biasSampler [[sampler(6)]], sampler normalSampler [[sampler(7)]], sampler edgeSampler [[sampler(8)]], sampler sdfSampler [[sampler(9)]], float4 gl_FragCoord [[position]])
{
    main0_out out = {};
    float4 _2843;
    do
    {
        bool _200 = Material.edge.x > 0.5;
        bool _206;
        if (_200)
        {
            _206 = Material.edge.w > 0.5;
        }
        else
        {
            _206 = false;
        }
        if (_206)
        {
            _2843 = fast::clamp(edgeTexture.sample(edgeSampler, in.in_var_TEXCOORD0), float4(0.0), float4(1.0));
            break;
        }
        float3 _217 = fast::normalize(Material.toLight.xyz);
        float3 _223 = fast::normalize(mix(fast::normalize(in.in_var_TEXCOORD5), _217, float3(Material.normalInfo.w)));
        float3 _224 = fast::normalize(in.in_var_TEXCOORD6);
        float3 _228 = Material.eye.xyz - in.in_var_TEXCOORD6;
        bool _231 = Material.shadowInfo.x > 0.5;
        float2 _289;
        float3 _290;
        if (Material.images.z > 0.5)
        {
            float3 _237 = dfdx(_224);
            float3 _238 = dfdy(_224);
            float2 _239 = dfdx(in.in_var_TEXCOORD0);
            float2 _240 = dfdy(in.in_var_TEXCOORD0);
            float3 _241 = cross(_237, _238);
            float3 _242 = cross(_238, _241);
            float3 _243 = cross(_241, _237);
            float3x3 _256 = float3x3(fast::normalize((_242 * _239.x) + (_243 * _240.x)), fast::normalize((_242 * _239.y) + (_243 * _240.y)), _223);
            float2 _276;
            if (Material.normalInfo.y > 0.0)
            {
                _276 = in.in_var_TEXCOORD0 + (fast::normalize(_256 * _224).xy * (Material.normalInfo.y * normalTexture.sample(normalSampler, (in.in_var_TEXCOORD0 * Material.normalInfo.x)).w));
            }
            else
            {
                _276 = in.in_var_TEXCOORD0;
            }
            _289 = _276;
            _290 = fast::normalize(_256 * ((normalTexture.sample(normalSampler, (_276 * Material.normalInfo.x)).xyz * 2.0) - float3(1.0)));
        }
        else
        {
            _289 = in.in_var_TEXCOORD0;
            _290 = _223;
        }
        bool _293 = Material.lighting.z > 0.5;
        float _294 = dot(_290, _217);
        float _295 = dot(_290, _224);
        float _302;
        if (_293)
        {
            _302 = (1.0 + _294) * 0.5;
        }
        else
        {
            _302 = fast::clamp(_294, 0.0, 1.0);
        }
        float2 _723;
        float _724;
        if (Material.sdfA.x > 0.0)
        {
            float3 _311 = fast::normalize(Material.mmdLight.xyz);
            float2 _324 = float2(1.0 - _289.x, _289.y);
            float4 _328 = sdfMap.sample(sdfSampler, _289);
            float4 _332 = sdfMap.sample(sdfSampler, _324);
            bool _335 = Material.sdfA.y > 3.5;
            bool _339;
            if (_335)
            {
                _339 = Material.sdfA.y < 4.5;
            }
            else
            {
                _339 = false;
            }
            float4 _345 = sdfMap.sample(sdfSampler, _289);
            float _348 = precise::min(0.02999999932944774627685546875 + (0.3499999940395355224609375 * Material.sdfC.x), 0.100000001490116119384765625);
            float _354 = 1.0 / ((0.01200000010430812835693359375 + (0.300000011920928955078125 * Material.sdfC.x)) + ((40.0 * Material.sdfC.x) * Material.sdfC.x));
            float4 _357;
            float4 _360;
            _357 = float4(0.001000000047497451305389404296875);
            _360 = _345 * 0.001000000047497451305389404296875;
            float4 _358;
            float4 _361;
            for (int _362 = 0; _362 < 40; _357 = _358, _360 = _361, _362++)
            {
                float _367 = float(_362);
                float _368 = _367 + 0.5;
                float _370 = _367 * 2.399960041046142578125;
                float _380 = _348 * 0.0949999988079071044921875;
                float4 _384 = sdfMap.sample(sdfSampler, (_289 + (float2(cos(_370), sin(_370)) * (sqrt(_368 * 0.02500000037252902984619140625) * _348))), gradient2d(float2(_380, 0.0), float2(0.0, _380)));
                float4 _386 = (_384 - _345) * _354;
                float4 _390 = fast::clamp(float4(1.0) - ((_386 * _386) * 0.25), float4(0.0), float4(1.0));
                float _402;
                if (_339)
                {
                    _402 = _384.w;
                }
                else
                {
                    _402 = precise::max(precise::max(_384.x, _384.y), _384.z);
                }
                float4 _407 = _390 * (_390 * (exp(_368 * (-0.0500000007450580596923828125)) * fast::clamp(_402 * 40.0, 0.0, 1.0)));
                _361 = _360 + (_384 * _407);
                _358 = _357 + _407;
            }
            float4 _409 = _360 / _357;
            float4 _413 = sdfMap.sample(sdfSampler, _324);
            float4 _416;
            float4 _419;
            _416 = float4(0.001000000047497451305389404296875);
            _419 = _413 * 0.001000000047497451305389404296875;
            float4 _417;
            float4 _420;
            for (int _421 = 0; _421 < 40; _416 = _417, _419 = _420, _421++)
            {
                float _426 = float(_421);
                float _427 = _426 + 0.5;
                float _429 = _426 * 2.399960041046142578125;
                float _439 = _348 * 0.0949999988079071044921875;
                float4 _443 = sdfMap.sample(sdfSampler, (_324 + (float2(cos(_429), sin(_429)) * (sqrt(_427 * 0.02500000037252902984619140625) * _348))), gradient2d(float2(_439, 0.0), float2(0.0, _439)));
                float4 _445 = (_443 - _413) * _354;
                float4 _449 = fast::clamp(float4(1.0) - ((_445 * _445) * 0.25), float4(0.0), float4(1.0));
                float _461;
                if (_339)
                {
                    _461 = _443.w;
                }
                else
                {
                    _461 = precise::max(precise::max(_443.x, _443.y), _443.z);
                }
                float4 _466 = _449 * (_449 * (exp(_427 * (-0.0500000007450580596923828125)) * fast::clamp(_461 * 40.0, 0.0, 1.0)));
                _420 = _419 + (_443 * _466);
                _417 = _416 + _466;
            }
            float4 _468 = _419 / _416;
            float _469 = dot(_311, Material.headUp.xyz);
            float _470 = dot(_311, Material.headRight.xyz);
            float _476 = fast::clamp(((_470 / Material.sdfB.y) * 0.5) + 0.5, 0.0, 1.0);
            float _483;
            if (Material.sdfA.w > 0.5)
            {
                _483 = 1.0 - _476;
            }
            else
            {
                _483 = _476;
            }
            float _484 = _409.x;
            float _485 = _409.y;
            float _486 = _328.x;
            float _488 = precise::max(_486, _328.y);
            float _543;
            float _544;
            float _545;
            if (Material.sdfA.y > 4.5)
            {
                _543 = precise::max(_488, precise::max(_332.x, _332.y));
                _544 = (_468.x + _468.y) * 0.5;
                _545 = (_484 + _485) * 0.5;
            }
            else
            {
                float _540;
                float _541;
                float _542;
                if (_335)
                {
                    _540 = precise::max(_328.w, _332.w);
                    _541 = _468.w;
                    _542 = _409.w;
                }
                else
                {
                    float _537;
                    float _538;
                    float _539;
                    if (Material.sdfA.y > 2.5)
                    {
                        float _522 = fast::clamp((dot(_228 - Material.headCenter.xyz, Material.headRight.xyz) * 20.0) + 0.5, 0.0, 1.0);
                        _537 = _488;
                        _538 = mix(_485, _484, _522);
                        _539 = mix(_484, _485, _522);
                    }
                    else
                    {
                        bool _529;
                        if (Material.sdfA.y > 0.5)
                        {
                            _529 = Material.sdfA.y < 1.5;
                        }
                        else
                        {
                            _529 = false;
                        }
                        float _535;
                        float _536;
                        if (_529)
                        {
                            _535 = precise::max(_486, _332.x);
                            _536 = _468.x;
                        }
                        else
                        {
                            _535 = _488;
                            _536 = _485;
                        }
                        _537 = _535;
                        _538 = _536;
                        _539 = _484;
                    }
                    _540 = _537;
                    _541 = _538;
                    _542 = _539;
                }
                _543 = _540;
                _544 = _541;
                _545 = _542;
            }
            bool _548 = Material.sdfA.z > 1.5;
            float _566;
            if (_548)
            {
                _566 = acos(fast::clamp((2.0 * _545) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
            }
            else
            {
                float _565;
                if (Material.sdfA.z > 0.5)
                {
                    _565 = acos(fast::clamp(1.0 - (2.0 * _545), -1.0, 1.0)) * 0.3183098733425140380859375;
                }
                else
                {
                    _565 = _545;
                }
                _566 = _565;
            }
            float _567 = _566 * 40.0;
            float _593;
            if (_548)
            {
                _593 = acos(fast::clamp((2.0 * _544) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
            }
            else
            {
                float _592;
)msl")
        + std::string(R"msl(                if (Material.sdfA.z > 0.5)
                {
                    _592 = acos(fast::clamp(1.0 - (2.0 * _544), -1.0, 1.0)) * 0.3183098733425140380859375;
                }
                else
                {
                    _592 = _544;
                }
                _593 = _592;
            }
            float _594 = _593 * 40.0;
            float3 _605 = _311 - (Material.headUp.xyz * _469);
            float _606 = length(_605);
            float _619 = (mix((_566 + (0.5 * fast::clamp(_567 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _567, 0.0, 1.0)), (_593 + (0.5 * fast::clamp(_594 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _594, 0.0, 1.0)), _483) - ((acos(fast::clamp(dot(_605, Material.headFront.xyz) / precise::max(_606, 9.9999997473787516355514526367188e-05), -1.0, 1.0)) * 0.3183098733425140380859375) * fast::clamp(_606 * 20.0, 0.0, 1.0))) - Material.sdfB.x;
            bool _624;
            if (Material.sdfA.y > 1.5)
            {
                _624 = Material.sdfA.y < 2.5;
            }
            else
            {
                _624 = false;
            }
            float _625 = float(_624);
            float _631 = _409.w;
            float _649;
            if (_548)
            {
                _649 = acos(fast::clamp((2.0 * _631) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
            }
            else
            {
                float _648;
                if (Material.sdfA.z > 0.5)
                {
                    _648 = acos(fast::clamp(1.0 - (2.0 * _631), -1.0, 1.0)) * 0.3183098733425140380859375;
                }
                else
                {
                    _648 = _631;
                }
                _649 = _648;
            }
            float _650 = _649 * 40.0;
            float _659 = _409.z;
            float _677;
            if (_548)
            {
                _677 = acos(fast::clamp((2.0 * _659) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
            }
            else
            {
                float _676;
                if (Material.sdfA.z > 0.5)
                {
                    _676 = acos(fast::clamp(1.0 - (2.0 * _659), -1.0, 1.0)) * 0.3183098733425140380859375;
                }
                else
                {
                    _676 = _659;
                }
                _677 = _676;
            }
            float _678 = _677 * 40.0;
            float3 _689 = _311 - (Material.headRight.xyz * _470);
            float _690 = length(_689);
            float _714 = smoothstep(-Material.sdfC.x, Material.sdfC.x, mix(_619, precise::min(_619, (mix((_649 + (0.5 * fast::clamp(_650 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _650, 0.0, 1.0)), (_677 + (0.5 * fast::clamp(_678 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _678, 0.0, 1.0)), mix(1.0, fast::clamp(((_469 / Material.sdfB.y) * 0.5) + 0.5, 0.0, 1.0), _625)) - ((acos(fast::clamp(dot(_689, Material.headFront.xyz) / precise::max(_690, 9.9999997473787516355514526367188e-05), -1.0, 1.0)) * 0.3183098733425140380859375) * fast::clamp(_690 * 20.0, 0.0, 1.0))) - Material.sdfB.x), (mix(fast::clamp(_469, 0.0, 1.0), 1.0, _625) * fast::clamp(1.0 - abs(_470), 0.0, 1.0)) * Material.sdfB.z));
            float _720 = Material.sdfA.x * mix(1.0, fast::clamp(_543 * 40.0, 0.0, 1.0), Material.sdfB.w);
            _723 = float2(_714, _720);
            _724 = mix(_302, _714, _720);
        }
        else
        {
            _723 = float2(0.0);
            _724 = _302;
        }
        float _1995;
        if (_231)
        {
            float _1994;
            if (Material.shadowInfo.y < 0.5)
            {
                float _956;
                do
                {
                    float4 _741 = Material.lightMatrix * float4(_228, 1.0);
                    float4 _744 = _741 / float4(_741.w);
                    float2 _750 = float2(1.0 + _744.x, 1.0 - _744.y) * 0.5;
                    if (any(fast::clamp(_750, float2(0.0), float2(1.0)) != _750))
                    {
                        _956 = 0.0;
                        break;
                    }
                    bool _756 = Material.shadowInfo.x > 1.5;
                    float _762;
                    if (_756)
                    {
                        _762 = 8000.0 * _750.y;
                    }
                    else
                    {
                        _762 = 1500.0;
                    }
                    if (Material.shadowUse.y <= 0.0)
                    {
                        float2 _772 = (_750 * Material.shadowInfo.z) - float2(0.5);
                        float2 _773 = floor(_772);
                        float2 _774 = _772 - _773;
                        int2 _777 = int2(_773);
                        int2 _778 = int2(int(Material.shadowInfo.z) - 1);
                        int2 _779 = clamp(_777, int2(0), _778);
                        int2 _781 = clamp(_777 + int2(1), int2(0), _778);
                        int _782 = _779.x;
                        int _789 = _781.x;
                        float _795 = _774.x;
                        _956 = fast::clamp((precise::max(_744.z - mix(mix(shadowMap.read(uint2(int3(_782, _779.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_789, _779.y, 0).xy), 0).x, _795), mix(shadowMap.read(uint2(int3(_782, _781.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_789, _781.y, 0).xy), 0).x, _795), _774.y), 0.0) * _762) - 0.300000011920928955078125, 0.0, 1.0);
                        break;
                    }
                    float _816 = Material.shadowUse.y * 0.0001220703125;
                    float _817 = _744.z;
                    float2 _823;
                    if (_756)
                    {
                        _823 = _750 + float2(_816, 0.0);
                    }
                    else
                    {
                        _823 = _750;
                    }
                    float2 _827 = (_823 * Material.shadowInfo.z) - float2(0.5);
                    float2 _828 = floor(_827);
                    float2 _829 = _827 - _828;
                    int2 _832 = int2(_828);
                    int2 _833 = int2(int(Material.shadowInfo.z) - 1);
                    int2 _834 = clamp(_832, int2(0), _833);
                    int2 _836 = clamp(_832 + int2(1), int2(0), _833);
                    int _837 = _834.x;
                    int _844 = _836.x;
                    float _850 = _829.x;
                    float _873;
                    _873 = 2.0 * fast::clamp((precise::max(_817 - mix(mix(shadowMap.read(uint2(int3(_837, _834.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_844, _834.y, 0).xy), 0).x, _850), mix(shadowMap.read(uint2(int3(_837, _836.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_844, _836.y, 0).xy), 0).x, _850), _829.y), 0.0) * _762) - 0.300000011920928955078125, 0.0, 1.0);
                    float _874;
                    for (int _876 = -1; _876 <= 1; _873 = _874, _876++)
                    {
                        _874 = _873;
                        float _882;
                        for (int _884 = -1; _884 <= 1; _874 = _882, _884++)
                        {
                            bool _893;
                            if (_884 == 0)
                            {
                                _893 = _876 == 0;
                            }
                            else
                            {
                                _893 = false;
                            }
                            if (_893)
                            {
                                _882 = _874;
                                continue;
                            }
                            bool _899;
                            if (_756)
                            {
                                _899 = _884 == 1;
                            }
                            else
                            {
                                _899 = false;
                            }
                            bool _903;
                            if (_899)
                            {
                                _903 = _876 == 0;
                            }
                            else
                            {
                                _903 = false;
                            }
                            if (_903)
                            {
                                _882 = _874;
                                continue;
                            }
                            float2 _912 = ((_750 + (float2(float(_884), float(_876)) * _816)) * Material.shadowInfo.z) - float2(0.5);
                            float2 _913 = floor(_912);
                            float2 _914 = _912 - _913;
                            int2 _915 = int2(_913);
                            int2 _916 = clamp(_915, int2(0), _833);
                            int2 _918 = clamp(_915 + int2(1), int2(0), _833);
                            int _919 = _916.x;
                            int _926 = _918.x;
                            float _932 = _914.x;
                            _882 = _874 + fast::clamp((precise::max(_817 - mix(mix(shadowMap.read(uint2(int3(_919, _916.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_926, _916.y, 0).xy), 0).x, _932), mix(shadowMap.read(uint2(int3(_919, _918.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_926, _918.y, 0).xy), 0).x, _932), _914.y), 0.0) * _762) - 0.300000011920928955078125, 0.0, 1.0);
                        }
                    }
                    _956 = fast::clamp(_873 * 0.111111111938953399658203125, 0.0, 1.0);
                    break;
                } while(false);
                _1994 = 1.0 - (_956 * Material.shadowUse.x);
            }
            else
            {
                float _1993;
                if (Material.shadowInfo.y < 1.5)
                {
                    float _1117;
                    do
                    {
                        float4 _973 = Material.lightMatrix * float4(_228, 1.0);
                        float4 _976 = _973 / float4(_973.w);
                        float2 _982 = float2(1.0 + _976.x, 1.0 - _976.y) * 0.5;
                        float2 _983 = dfdx(_982);
                        float2 _984 = dfdy(_982);
                        float _985 = _976.z;
                        float _986 = dfdx(_985);
                        float _987 = dfdy(_985);
                        if (any(fast::clamp(_982, float2(0.0), float2(1.0)) != _982))
                        {
                            _1117 = 0.0;
                            break;
                        }
                        bool _995 = Material.shadowInfo.w > 0.0;
                        float _1006;
                        if (_995)
                        {
                            _1006 = Material.shadowInfo.w;
                        }
                        else
                        {
                            float _1005;
                            if (Material.shadowInfo.x > 1.5)
                            {
                                _1005 = 8000.0 * _982.y;
                            }
                            else
                            {
                                _1005 = 1500.0;
                            }
                            _1006 = _1005;
                        }
                        float _1007 = _995 ? 0.15399999916553497314453125 : 0.2999999821186065673828125;
                        float _1010 = 1.0 / Material.shadowInfo.z;
                        float _1011 = _983.x;
                        float _1012 = _984.y;
                        float _1014 = _983.y;
                        float _1015 = _984.x;
                        float _1017 = (_1011 * _1012) - (_1014 * _1015);
                        float2 _1032;
                        if (abs(_1017) > 9.9999999600419720025001879548654e-13)
                        {
)msl")
        + std::string(R"msl(                            _1032 = float2((_986 * _1012) - (_987 * _1014), (_987 * _1011) - (_986 * _1015)) / float2(_1017);
                        }
                        else
                        {
                            _1032 = float2(0.0);
                        }
                        float _1033 = Material.shadowInfo.z / _1006;
                        float2 _1038 = fast::clamp(_1032, float2(_1033 * (-3.0)), float2(3.0 * _1033));
                        float _1040;
                        float _1043;
                        int _1045;
                        _1040 = 0.0;
                        _1043 = 0.0;
                        _1045 = -2;
                        float _1041;
                        float _1044;
                        for (; _1045 <= 2; _1040 = _1041, _1043 = _1044, _1045++)
                        {
                            _1041 = _1040;
                            _1044 = _1043;
                            for (int _1054 = -2; _1054 <= 2; )
                            {
                                float _1058 = float(_1054);
                                float _1061 = float(_1045);
                                float _1064 = (3.0 - abs(_1058)) * (3.0 - abs(_1061));
                                float2 _1066 = float2(_1058, _1061) * _1010;
                                float2 _1071 = ((_982 + _1066) * Material.shadowInfo.z) - float2(0.5);
                                float2 _1072 = floor(_1071);
                                float2 _1073 = _1071 - _1072;
                                int2 _1076 = int2(_1072);
                                int2 _1077 = int2(int(Material.shadowInfo.z) - 1);
                                int2 _1078 = clamp(_1076, int2(0), _1077);
                                int2 _1080 = clamp(_1076 + int2(1), int2(0), _1077);
                                int _1081 = _1078.x;
                                int _1088 = _1080.x;
                                float _1094 = _1073.x;
                                _1041 += _1064;
                                _1044 += (_1064 * fast::clamp((precise::max((_985 + dot(_1038, _1066)) - mix(mix(shadowMap.read(uint2(int3(_1081, _1078.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_1088, _1078.y, 0).xy), 0).x, _1094), mix(shadowMap.read(uint2(int3(_1081, _1080.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_1088, _1080.y, 0).xy), 0).x, _1094), _1073.y), 0.0) * _1006) - _1007, 0.0, 1.0));
                                _1054++;
                                continue;
                            }
                        }
                        _1117 = _1043 / _1040;
                        break;
                    } while(false);
                    _1993 = mix(_724, 1.0 - _1117, Material.shadowUse.x);
                }
                else
                {
                    float _1992;
                    if (Material.shadowInfo.y < 3.5)
                    {
                        float4 _1132 = float4(_228, 1.0);
                        float4 _1133 = Material.lightMatrix * _1132;
                        float4 _1136 = _1133 / float4(_1133.w);
                        float2 _1142 = float2(1.0 + _1136.x, 1.0 - _1136.y) * 0.5;
                        float2 _1143 = dfdx(_1142);
                        float2 _1144 = dfdy(_1142);
                        float _1145 = _1136.z;
                        float _1146 = dfdx(_1145);
                        float _1147 = dfdy(_1145);
                        float _1822;
                        if (Material.shadowInfo.w <= 0.0)
                        {
                            float _1287;
                            do
                            {
                                float2 _1156 = dfdx(_1142);
                                float2 _1157 = dfdy(_1142);
                                float _1158 = dfdx(_1145);
                                float _1159 = dfdy(_1145);
                                if (any(fast::clamp(_1142, float2(0.0), float2(1.0)) != _1142))
                                {
                                    _1287 = 0.0;
                                    break;
                                }
                                bool _1165 = Material.shadowInfo.w > 0.0;
                                float _1176;
                                if (_1165)
                                {
                                    _1176 = Material.shadowInfo.w;
                                }
                                else
                                {
                                    float _1175;
                                    if (Material.shadowInfo.x > 1.5)
                                    {
                                        _1175 = 8000.0 * _1142.y;
                                    }
                                    else
                                    {
                                        _1175 = 1500.0;
                                    }
                                    _1176 = _1175;
                                }
                                float _1177 = _1165 ? 0.15399999916553497314453125 : 0.2999999821186065673828125;
                                float _1180 = 1.0 / Material.shadowInfo.z;
                                float _1181 = _1156.x;
                                float _1182 = _1157.y;
                                float _1184 = _1156.y;
                                float _1185 = _1157.x;
                                float _1187 = (_1181 * _1182) - (_1184 * _1185);
                                float2 _1202;
                                if (abs(_1187) > 9.9999999600419720025001879548654e-13)
                                {
                                    _1202 = float2((_1158 * _1182) - (_1159 * _1184), (_1159 * _1181) - (_1158 * _1185)) / float2(_1187);
                                }
                                else
                                {
                                    _1202 = float2(0.0);
                                }
                                float _1203 = Material.shadowInfo.z / _1176;
                                float2 _1208 = fast::clamp(_1202, float2(_1203 * (-3.0)), float2(3.0 * _1203));
                                float _1210;
                                float _1213;
                                int _1215;
                                _1210 = 0.0;
                                _1213 = 0.0;
                                _1215 = -2;
                                float _1211;
                                float _1214;
                                for (; _1215 <= 2; _1210 = _1211, _1213 = _1214, _1215++)
                                {
                                    _1211 = _1210;
                                    _1214 = _1213;
                                    for (int _1224 = -2; _1224 <= 2; )
                                    {
                                        float _1228 = float(_1224);
                                        float _1231 = float(_1215);
                                        float _1234 = (3.0 - abs(_1228)) * (3.0 - abs(_1231));
                                        float2 _1236 = float2(_1228, _1231) * _1180;
                                        float2 _1241 = ((_1142 + _1236) * Material.shadowInfo.z) - float2(0.5);
                                        float2 _1242 = floor(_1241);
                                        float2 _1243 = _1241 - _1242;
                                        int2 _1246 = int2(_1242);
                                        int2 _1247 = int2(int(Material.shadowInfo.z) - 1);
                                        int2 _1248 = clamp(_1246, int2(0), _1247);
                                        int2 _1250 = clamp(_1246 + int2(1), int2(0), _1247);
                                        int _1251 = _1248.x;
                                        int _1258 = _1250.x;
                                        float _1264 = _1243.x;
                                        _1211 += _1234;
                                        _1214 += (_1234 * fast::clamp((precise::max((_1145 + dot(_1208, _1236)) - mix(mix(shadowMap.read(uint2(int3(_1251, _1248.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_1258, _1248.y, 0).xy), 0).x, _1264), mix(shadowMap.read(uint2(int3(_1251, _1250.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_1258, _1250.y, 0).xy), 0).x, _1264), _1243.y), 0.0) * _1176) - _1177, 0.0, 1.0));
                                        _1224++;
                                        continue;
                                    }
                                }
                                _1287 = _1213 / _1210;
                                break;
                            } while(false);
                            _1822 = 1.0 - _1287;
                        }
                        else
                        {
                            float _1821;
                            if (!any(fast::clamp(_1142, float2(0.0), float2(1.0)) != _1142))
                            {
                                float2 _1304 = float2(length(float4(Material.lightMatrix[0][0u], Material.lightMatrix[1][0u], Material.lightMatrix[2][0u], Material.lightMatrix[3][0u]).xyz), length(float4(Material.lightMatrix[0][1u], Material.lightMatrix[1][1u], Material.lightMatrix[2][1u], Material.lightMatrix[3][1u]).xyz)) * 0.5;
                                float _1308 = length(float4(Material.lightMatrix[0][2u], Material.lightMatrix[1][2u], Material.lightMatrix[2][2u], Material.lightMatrix[3][2u]).xyz);
                                float _1309 = _1143.x;
                                float _1310 = _1144.y;
                                float _1312 = _1143.y;
                                float _1313 = _1144.x;
                                float _1315 = (_1309 * _1310) - (_1312 * _1313);
                                float2 _1330;
                                if (abs(_1315) > 9.9999999600419720025001879548654e-13)
                                {
                                    _1330 = float2((_1146 * _1310) - (_1147 * _1312), (_1147 * _1309) - (_1146 * _1313)) / float2(_1315);
                                }
                                else
                                {
                                    _1330 = float2(0.0);
                                }
                                float _1332 = _1304.x;
                                float2 _1338 = fast::clamp(_1330, float2(((-4.0) * _1308) / _1332), float2((4.0 * _1308) / _1332));
                                bool _1341 = Material.esInfo.z > 0.5;
                                float _1345 = (_1341 ? 0.063499994575977325439453125 : 0.08499999344348907470703125) * Material.esInfo.y;
                                float _1350 = (0.0379000008106231689453125 * Material.esInfo.x) * precise::max(1.0, Material.esInfo.y);
                                float _1351 = _1345 * _1345;
                                float _1356 = sqrt((_1351 * 0.25) + ((_1350 * _1350) * 4.80000019073486328125));
                                float _1358;
                                float _1361;
                                _1358 = 0.0;
                                _1361 = 0.0;
                                for (int _1363 = 0; _1363 < 16; )
                                {
                                    float _1367 = float(_1363);
                                    float _1368 = _1367 + 0.5;
                                    float _1370 = _1367 * 2.399960041046142578125;
                                    float _1372 = exp(_1368 * (-0.125));
                                    float2 _1380 = (float2(cos(_1370), sin(_1370)) * ((sqrt(_1368 * 0.0625) * 2.0) * _1356)) * _1304;
                                    float2 _1387 = ((_1142 + _1380) * Material.shadowInfo.z) - float2(0.5);
                                    float2 _1388 = floor(_1387);
)msl")
        + std::string(R"msl(                                    float2 _1389 = _1387 - _1388;
                                    int2 _1392 = int2(_1388);
                                    int2 _1393 = int2(int(Material.shadowInfo.z) - 1);
                                    int2 _1394 = clamp(_1392, int2(0), _1393);
                                    int2 _1396 = clamp(_1392 + int2(1), int2(0), _1393);
                                    int _1397 = _1394.x;
                                    int _1404 = _1396.x;
                                    float _1410 = _1389.x;
                                    _1358 += (_1372 * precise::max((_1145 + dot(_1338, _1380)) - mix(mix(shadowMap.read(uint2(int3(_1397, _1394.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_1404, _1394.y, 0).xy), 0).x, _1410), mix(shadowMap.read(uint2(int3(_1397, _1396.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_1404, _1396.y, 0).xy), 0).x, _1410), _1389.y), 0.0));
                                    _1361 += _1372;
                                    _1363++;
                                    continue;
                                }
                                float _1430 = _1358 / (_1361 * _1308);
                                float _1437 = _1350 * (sqrt((0.011540000326931476593017578125 * _1430) / powr(Material.esInfo.y, 2.5)) + (0.000600000028498470783233642578125 * length(in.in_var_TEXCOORD6)));
                                float _1441 = sqrt((_1351 * 0.36000001430511474609375) + (_1437 * _1437));
                                float _1443;
                                float _1446;
                                _1443 = 0.0;
                                _1446 = 0.0;
                                for (int _1448 = 0; _1448 < 32; )
                                {
                                    float _1452 = float(_1448);
                                    float _1453 = _1452 + 0.5;
                                    float _1455 = _1452 * 2.399960041046142578125;
                                    float _1457 = exp(_1453 * (-0.0625));
                                    float2 _1465 = (float2(cos(_1455), sin(_1455)) * ((sqrt(_1453 * 0.03125) * 2.0) * _1441)) * _1304;
                                    float2 _1472 = ((_1142 + _1465) * Material.shadowInfo.z) - float2(0.5);
                                    float2 _1473 = floor(_1472);
                                    float2 _1474 = _1472 - _1473;
                                    int2 _1477 = int2(_1473);
                                    int2 _1478 = int2(int(Material.shadowInfo.z) - 1);
                                    int2 _1479 = clamp(_1477, int2(0), _1478);
                                    int2 _1481 = clamp(_1477 + int2(1), int2(0), _1478);
                                    int _1482 = _1479.x;
                                    int _1489 = _1481.x;
                                    float _1495 = _1474.x;
                                    _1443 += _1457;
                                    _1446 += (_1457 * fast::clamp(((precise::max((_1145 + dot(_1338, _1465)) - mix(mix(shadowMap.read(uint2(int3(_1482, _1479.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_1489, _1479.y, 0).xy), 0).x, _1495), mix(shadowMap.read(uint2(int3(_1482, _1481.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_1489, _1481.y, 0).xy), 0).x, _1495), _1474.y), 0.0) / _1308) * 0.57700002193450927734375) / Material.esInfo.y, 0.0, 1.0));
                                    _1448++;
                                    continue;
                                }
                                float _1519 = 1.0 - (_1446 / _1443);
                                float _1820;
                                if (_1341)
                                {
                                    float _1819;
                                    do
                                    {
                                        float4 _1526 = Material.mmdMatrix * _1132;
                                        float4 _1529 = _1526 / float4(_1526.w);
                                        float2 _1535 = float2(1.0 + _1529.x, 1.0 - _1529.y) * 0.5;
                                        bool _1544;
                                        if (!any(fast::clamp(_1535, float2(0.0), float2(1.0)) != _1535))
                                        {
                                            _1544 = _1529.z > 1.0;
                                        }
                                        else
                                        {
                                            _1544 = true;
                                        }
                                        if (_1544)
                                        {
                                            _1819 = _1519;
                                            break;
                                        }
                                        float2 _1550 = (_1535 * Material.shadowInfo.z) - float2(0.5);
                                        float2 _1553 = floor(_1550);
                                        int2 _1554 = int2(_1553);
                                        float2 _1555 = _1550 - _1553;
                                        int2 _1556 = int2(int(Material.shadowInfo.z) - 1);
                                        int2 _1557 = clamp(_1554, int2(0), _1556);
                                        int2 _1559 = clamp(_1554 + int2(1), int2(0), _1556);
                                        int _1560 = _1557.x;
                                        int _1567 = _1559.x;
                                        float _1573 = _1555.x;
                                        float _1589 = _1529.z;
                                        bool _1592 = Material.shadowInfo.x > 1.5;
                                        float _1599;
                                        if (_1592)
                                        {
                                            _1599 = (8000.0 * _1535.y) - 0.300000011920928955078125;
                                        }
                                        else
                                        {
                                            _1599 = 1499.699951171875;
                                        }
                                        float2 _1602 = _1535 + float2(0.0003333333297632634639739990234375, 0.0);
                                        float2 _1604 = (_1602 * Material.shadowInfo.z) - float2(0.5);
                                        float2 _1605 = floor(_1604);
                                        int2 _1606 = int2(_1605);
                                        float2 _1607 = _1604 - _1605;
                                        int2 _1608 = clamp(_1606, int2(0), _1556);
                                        int2 _1610 = clamp(_1606 + int2(1), int2(0), _1556);
                                        int _1611 = _1608.x;
                                        int _1618 = _1610.x;
                                        float _1624 = _1607.x;
                                        float _1648;
                                        if (_1592)
                                        {
                                            _1648 = (8000.0 * _1602.y) - 0.300000011920928955078125;
                                        }
                                        else
                                        {
                                            _1648 = 1499.699951171875;
                                        }
                                        float2 _1652 = _1535 - float2(0.0003333333297632634639739990234375, 0.0);
                                        float2 _1654 = (_1652 * Material.shadowInfo.z) - float2(0.5);
                                        float2 _1655 = floor(_1654);
                                        int2 _1656 = int2(_1655);
                                        float2 _1657 = _1654 - _1655;
                                        int2 _1658 = clamp(_1656, int2(0), _1556);
                                        int2 _1660 = clamp(_1656 + int2(1), int2(0), _1556);
                                        int _1661 = _1658.x;
                                        int _1668 = _1660.x;
                                        float _1674 = _1657.x;
                                        float _1698;
                                        if (_1592)
                                        {
                                            _1698 = (8000.0 * _1652.y) - 0.300000011920928955078125;
                                        }
                                        else
                                        {
                                            _1698 = 1499.699951171875;
                                        }
                                        float _1701 = (fast::clamp(precise::max(_1589 - mix(mix(mmdShadowMap.read(uint2(int3(_1560, _1557.y, 0).xy), 0).x, mmdShadowMap.read(uint2(int3(_1567, _1557.y, 0).xy), 0).x, _1573), mix(mmdShadowMap.read(uint2(int3(_1560, _1559.y, 0).xy), 0).x, mmdShadowMap.read(uint2(int3(_1567, _1559.y, 0).xy), 0).x, _1573), _1555.y), 0.0) * _1599, 0.0, 1.0) + fast::clamp(precise::max(_1589 - mix(mix(mmdShadowMap.read(uint2(int3(_1611, _1608.y, 0).xy), 0).x, mmdShadowMap.read(uint2(int3(_1618, _1608.y, 0).xy), 0).x, _1624), mix(mmdShadowMap.read(uint2(int3(_1611, _1610.y, 0).xy), 0).x, mmdShadowMap.read(uint2(int3(_1618, _1610.y, 0).xy), 0).x, _1624), _1607.y), 0.0) * _1648, 0.0, 1.0)) + fast::clamp(precise::max(_1589 - mix(mix(mmdShadowMap.read(uint2(int3(_1661, _1658.y, 0).xy), 0).x, mmdShadowMap.read(uint2(int3(_1668, _1658.y, 0).xy), 0).x, _1674), mix(mmdShadowMap.read(uint2(int3(_1661, _1660.y, 0).xy), 0).x, mmdShadowMap.read(uint2(int3(_1668, _1660.y, 0).xy), 0).x, _1674), _1657.y), 0.0) * _1698, 0.0, 1.0);
                                        float2 _1702 = _1535 + float2(0.0, 0.0003333333297632634639739990234375);
                                        float2 _1704 = (_1702 * Material.shadowInfo.z) - float2(0.5);
                                        float2 _1705 = floor(_1704);
                                        int2 _1706 = int2(_1705);
                                        float2 _1707 = _1704 - _1705;
                                        int2 _1708 = clamp(_1706, int2(0), _1556);
                                        int2 _1710 = clamp(_1706 + int2(1), int2(0), _1556);
                                        int _1711 = _1708.x;
                                        int _1718 = _1710.x;
                                        float _1724 = _1707.x;
                                        float _1748;
                                        if (_1592)
                                        {
                                            _1748 = (8000.0 * _1702.y) - 0.300000011920928955078125;
                                        }
                                        else
                                        {
                                            _1748 = 1499.699951171875;
                                        }
                                        float2 _1752 = _1535 - float2(0.0, 0.0003333333297632634639739990234375);
                                        float2 _1754 = (_1752 * Material.shadowInfo.z) - float2(0.5);
                                        float2 _1755 = floor(_1754);
                                        int2 _1756 = int2(_1755);
                                        float2 _1757 = _1754 - _1755;
                                        int2 _1758 = clamp(_1756, int2(0), _1556);
                                        int2 _1760 = clamp(_1756 + int2(1), int2(0), _1556);
                                        int _1761 = _1758.x;
                                        int _1768 = _1760.x;
                                        float _1774 = _1757.x;
                                        float _1798;
)msl")
        + std::string(R"msl(                                        if (_1592)
                                        {
                                            _1798 = (8000.0 * _1752.y) - 0.300000011920928955078125;
                                        }
                                        else
                                        {
                                            _1798 = 1499.699951171875;
                                        }
                                        float _1802 = 5.0 - ((_1701 + fast::clamp(precise::max(_1589 - mix(mix(mmdShadowMap.read(uint2(int3(_1711, _1708.y, 0).xy), 0).x, mmdShadowMap.read(uint2(int3(_1718, _1708.y, 0).xy), 0).x, _1724), mix(mmdShadowMap.read(uint2(int3(_1711, _1710.y, 0).xy), 0).x, mmdShadowMap.read(uint2(int3(_1718, _1710.y, 0).xy), 0).x, _1724), _1707.y), 0.0) * _1748, 0.0, 1.0)) + fast::clamp(precise::max(_1589 - mix(mix(mmdShadowMap.read(uint2(int3(_1761, _1758.y, 0).xy), 0).x, mmdShadowMap.read(uint2(int3(_1768, _1758.y, 0).xy), 0).x, _1774), mix(mmdShadowMap.read(uint2(int3(_1761, _1760.y, 0).xy), 0).x, mmdShadowMap.read(uint2(int3(_1768, _1760.y, 0).xy), 0).x, _1774), _1757.y), 0.0) * _1798, 0.0, 1.0));
                                        float _1803 = _1802 * 0.20000000298023223876953125;
                                        float _1808 = fast::clamp(4.0 * (1.0 - length(_1529.xy)), 0.0, 1.0);
                                        _1819 = mix(_1519, mix(mix(_1519, _1803, _1808), precise::min(_1519, mix(1.0, _1803, _1808)), fast::clamp(_1430 * 0.046199999749660491943359375, 0.0, 1.0)), powr(fast::clamp(_295 * 1.7000000476837158203125, 0.0, 1.0), 0.699999988079071044921875));
                                        break;
                                    } while(false);
                                    _1820 = _1819;
                                }
                                else
                                {
                                    _1820 = _1519;
                                }
                                _1821 = _1820;
                            }
                            else
                            {
                                _1821 = 1.0;
                            }
                            _1822 = _1821;
                        }
                        _1992 = mix(1.0, precise::min(_1822, fast::clamp(dot(_290, Material.mmdLight.xyz) * Material.esInfo.w, 0.0, 1.0)), Material.shadowUse.x);
                    }
                    else
                    {
                        float _1987;
                        do
                        {
                            float4 _1843 = Material.lightMatrix * float4(_228, 1.0);
                            float4 _1846 = _1843 / float4(_1843.w);
                            float2 _1852 = float2(1.0 + _1846.x, 1.0 - _1846.y) * 0.5;
                            float2 _1853 = dfdx(_1852);
                            float2 _1854 = dfdy(_1852);
                            float _1855 = _1846.z;
                            float _1856 = dfdx(_1855);
                            float _1857 = dfdy(_1855);
                            if (any(fast::clamp(_1852, float2(0.0), float2(1.0)) != _1852))
                            {
                                _1987 = 0.0;
                                break;
                            }
                            bool _1865 = Material.shadowInfo.w > 0.0;
                            float _1876;
                            if (_1865)
                            {
                                _1876 = Material.shadowInfo.w;
                            }
                            else
                            {
                                float _1875;
                                if (Material.shadowInfo.x > 1.5)
                                {
                                    _1875 = 8000.0 * _1852.y;
                                }
                                else
                                {
                                    _1875 = 1500.0;
                                }
                                _1876 = _1875;
                            }
                            float _1877 = _1865 ? 0.15399999916553497314453125 : 0.2999999821186065673828125;
                            float _1880 = 1.0 / Material.shadowInfo.z;
                            float _1881 = _1853.x;
                            float _1882 = _1854.y;
                            float _1884 = _1853.y;
                            float _1885 = _1854.x;
                            float _1887 = (_1881 * _1882) - (_1884 * _1885);
                            float2 _1902;
                            if (abs(_1887) > 9.9999999600419720025001879548654e-13)
                            {
                                _1902 = float2((_1856 * _1882) - (_1857 * _1884), (_1857 * _1881) - (_1856 * _1885)) / float2(_1887);
                            }
                            else
                            {
                                _1902 = float2(0.0);
                            }
                            float _1903 = Material.shadowInfo.z / _1876;
                            float2 _1908 = fast::clamp(_1902, float2(_1903 * (-3.0)), float2(3.0 * _1903));
                            float _1910;
                            float _1913;
                            int _1915;
                            _1910 = 0.0;
                            _1913 = 0.0;
                            _1915 = -2;
                            float _1911;
                            float _1914;
                            for (; _1915 <= 2; _1910 = _1911, _1913 = _1914, _1915++)
                            {
                                _1911 = _1910;
                                _1914 = _1913;
                                for (int _1924 = -2; _1924 <= 2; )
                                {
                                    float _1928 = float(_1924);
                                    float _1931 = float(_1915);
                                    float _1934 = (3.0 - abs(_1928)) * (3.0 - abs(_1931));
                                    float2 _1936 = float2(_1928, _1931) * _1880;
                                    float2 _1941 = ((_1852 + _1936) * Material.shadowInfo.z) - float2(0.5);
                                    float2 _1942 = floor(_1941);
                                    float2 _1943 = _1941 - _1942;
                                    int2 _1946 = int2(_1942);
                                    int2 _1947 = int2(int(Material.shadowInfo.z) - 1);
                                    int2 _1948 = clamp(_1946, int2(0), _1947);
                                    int2 _1950 = clamp(_1946 + int2(1), int2(0), _1947);
                                    int _1951 = _1948.x;
                                    int _1958 = _1950.x;
                                    float _1964 = _1943.x;
                                    _1911 += _1934;
                                    _1914 += (_1934 * fast::clamp((precise::max((_1855 + dot(_1908, _1936)) - mix(mix(shadowMap.read(uint2(int3(_1951, _1948.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_1958, _1948.y, 0).xy), 0).x, _1964), mix(shadowMap.read(uint2(int3(_1951, _1950.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_1958, _1950.y, 0).xy), 0).x, _1964), _1943.y), 0.0) * _1876) - _1877, 0.0, 1.0));
                                    _1924++;
                                    continue;
                                }
                            }
                            _1987 = _1913 / _1910;
                            break;
                        } while(false);
                        _1992 = 1.0 - (_1987 * Material.shadowUse.x);
                    }
                    _1993 = _1992;
                }
                _1994 = _1993;
            }
            _1995 = _1994;
        }
        else
        {
            _1995 = 1.0;
        }
        bool _1998 = Material.base.z > 0.5;
        float _2014;
        if (_1998)
        {
            _2014 = 1.0 - (dropMask.read(uint2(int3(int2(gl_FragCoord.xy), 0).xy), 0).x * Material.shadowUse.x);
        }
        else
        {
            _2014 = 1.0;
        }
        float _2015 = _1995 * _2014;
        float _2023;
        if (Material.sdfC.y > 0.5)
        {
            _2023 = mix(_2015, _2014, _723.y);
        }
        else
        {
            _2023 = _2015;
        }
        bool _2024 = !_231;
        float _2036;
        if (_2024)
        {
            _2036 = _724 * _2014;
        }
        else
        {
            float _2035;
            if (Material.shadowUse.z < 0.5)
            {
                _2035 = _724 * _2023;
            }
            else
            {
                _2035 = _724;
            }
            _2036 = _2035;
        }
        float _2048;
        if (Material.lighting.x > 0.5)
        {
            float _2046 = (_2036 * Material.lighting.y) + (1.0 - Material.lighting.y);
            _2048 = _2046 * _2046;
        }
        else
        {
            _2048 = _2036;
        }
        float _2049 = precise::max(_2048, 0.0);
        float _2052 = dot(fast::normalize(_290 * float3(-1.0, -1.0, 1.0)), _217);
        bool _2053 = _231 ? _293 : false;
        bool _2056 = Material.fillOn.x > 0.5;
        float _2082;
        if (_2056)
        {
            float _2081;
            if (_2024)
            {
                _2081 = precise::max(_2049, _295 * Material.fills.x);
            }
            else
            {
                float _2079;
                if (_2053)
                {
                    _2079 = (((1.0 + _295) * 0.5) * Material.fills.x) * 0.100000001490116119384765625;
                }
                else
                {
                    _2079 = precise::max(0.0, _295 * Material.fills.x);
                }
                _2081 = _2049 + _2079;
            }
            _2082 = _2081;
        }
        else
        {
            _2082 = _2049;
        }
        bool _2085 = Material.fillOn.y > 0.5;
        float _2103;
        if (_2085)
        {
            float _2101;
            if (_2053)
            {
                _2101 = (((1.0 + _2052) * 0.5) * Material.fills.y) * 0.100000001490116119384765625;
            }
            else
            {
                _2101 = precise::max(0.0, _2052 * Material.fills.y);
            }
            _2103 = _2082 + _2101;
        }
        else
        {
            _2103 = _2082;
        }
        bool _2106 = Material.lighting.w > 0.5;
        float _2136;
        if (_2106)
        {
            float _2109 = 1.0 + _295;
            float _2126;
            if (_2053)
            {
                _2126 = fast::clamp(((1.0 - (0.25 * (_2109 * _2109))) * Material.fills.z) * 0.100000001490116119384765625, 0.0, 1.0);
            }
            else
            {
                _2126 = (1.0 - (_295 * _295)) * Material.fills.z;
            }
            float _2130;
            if (_231)
            {
                _2130 = fast::clamp(_2126, 0.0, 1.0);
            }
            else
            {
                _2130 = _2126;
            }
            _2136 = _2103 + powr(precise::max(_2130, 9.9999999747524270787835121154785e-07), Material.fills.w);
        }
        else
        {
            _2136 = _2103;
        }
        float4 _2191;
        float3 _2192;
        if (Material.base.x > 0.5)
        {
            float4 _2148 = baseTexture.sample(baseSampler, _289);
            bool _2156;
            if (Material.base.w > 0.5)
            {
                _2156 = _2148.w < 0.9700000286102294921875;
            }
            else
            {
                _2156 = false;
            }
            float4 _2175;
            if (_2156)
            {
                uint2 _2160 = uint2(baseTexture.get_width(), baseTexture.get_height());
)msl")
        + std::string(R"msl(                _2175 = baseTexture.read(uint2(int3(int2(fract(_289) * float2(float(_2160.x), float(_2160.y))), 0).xy), 0);
            }
            else
            {
                _2175 = _2148;
            }
            float3 _2188;
            if (Material.images.x > 0.5)
            {
                _2188 = shadowColorTexture.sample(shadowColorSampler, _289).xyz;
            }
            else
            {
                _2188 = _2175.xyz;
            }
            _2191 = Material.color * _2175;
            _2192 = Material.color.xyz * _2188;
        }
        else
        {
            _2191 = Material.color;
            _2192 = Material.color.xyz;
        }
        float3 _2220;
        if (Material.images.x < 0.5)
        {
            float4 _2201 = toonTexture.sample(toonSampler, float2(0.5, 0.980000019073486328125));
            float3 _2203 = _2192 * _2201.xyz;
            bool _2212;
            if ((isunordered(Material.selfMul.z, 0.5) || Material.selfMul.z >= 0.5))
            {
                _2212 = Material.selfMul.x < 0.5;
            }
            else
            {
                _2212 = true;
            }
            float3 _2219;
            if (_2212)
            {
                _2219 = _2203 * Material.shadowTint.xyz;
            }
            else
            {
                _2219 = _2203;
            }
            _2220 = _2219;
        }
        else
        {
            _2220 = _2192;
        }
        float4 _2309;
        if (Material.aoInfo.x > 0.0)
        {
            float _2303;
            do
            {
                int2 _2230 = int2(gl_FragCoord.xy);
                int2 _2234 = int3(_2230, 0).xy;
                float4 _2236 = depthMap.read(uint2(_2234), 0);
                float _2240 = _2236.w;
                if (_2240 <= 0.0)
                {
                    _2303 = 0.0;
                    break;
                }
                int2 _2247 = int2(Material.pane.xy);
                int2 _2251 = int2(Material.pane.xy + Material.pane.zw) - int2(1);
                float _2253;
                float _2256;
                int _2258;
                _2253 = 1.0;
                _2256 = aoMap.read(uint2(_2234), 0).x;
                _2258 = -4;
                float _2254;
                float _2257;
                for (; _2258 <= 4; _2253 = _2254, _2256 = _2257, _2258++)
                {
                    _2254 = _2253;
                    _2257 = _2256;
                    for (int _2267 = -4; _2267 <= 4; )
                    {
                        int2 _2277 = int3(clamp(_2230 + int2(_2267, _2258), _2247, _2251), 0).xy;
                        float4 _2279 = depthMap.read(uint2(_2277), 0);
                        float _2297 = (exp(float(-((_2267 * _2267) + (_2258 * _2258))) * 0.083333335816860198974609375) * step(abs(_2279.w - _2240), 0.02999999932944774627685546875 * _2240)) * step(0.4000000059604644775390625, dot(_2279.xyz, _2236.xyz));
                        _2254 += _2297;
                        _2257 += (_2297 * aoMap.read(uint2(_2277), 0).x);
                        _2267++;
                        continue;
                    }
                }
                _2303 = _2256 / _2253;
                break;
            } while(false);
            float3 _2307 = mix(_2191.xyz, _2220, float3(fast::clamp(_2303 * 0.4000000059604644775390625, 0.0, 1.0)));
            _2309 = float4(_2307.x, _2307.y, _2307.z, _2191.w);
        }
        else
        {
            _2309 = _2191;
        }
        float3 _2331;
        if (Material.selfMul.x > 0.5)
        {
            float3 _2322 = powr(precise::max(fast::clamp(_2309.xyz - float3(0.00999999977648258209228515625), float3(0.0), float3(1.0)), float3(9.9999999747524270787835121154785e-07)), float3(Material.selfMul.y));
            float3 _2330;
            if (Material.selfMul.z > 0.5)
            {
                _2330 = _2322;
            }
            else
            {
                _2330 = _2220 * _2322;
            }
            _2331 = _2330;
        }
        else
        {
            _2331 = _2220;
        }
        float4 _2581;
        float _2582;
        float3 _2583;
        if (Material.reflection.x > 0.5)
        {
            float3 _2567;
            if (Material.reflection.y > 0.5)
            {
                float3 _2349;
                if (_231)
                {
                    _2349 = Material.specular.xyz;
                }
                else
                {
                    _2349 = Material.color.xyz;
                }
                float3 _2351 = fast::normalize(_217 + _224);
                float _2352 = dot(_290, _2351);
                float _2353 = dot(_224, _2351);
                float _2354 = dot(_217, _2351);
                float _2355 = _2352 * _2352;
                float _2363 = 2.0 * _2352;
                float _2372 = sqrt((_2354 * _2354) + 399.0);
                float _2373 = _2372 - _2354;
                float _2374 = _2372 + _2354;
                float _2375 = _2373 / _2374;
                float _2380 = ((_2354 * _2374) - 1.0) / ((_2354 * _2373) + 1.0);
                float _2388 = (((((0.5 * _2375) * _2375) * (1.0 + (_2380 * _2380))) * (exp((_2355 - 1.0) / (0.122500002384185791015625 * _2355)) / ((0.4900000095367431640625 * _2355) * _2355))) * precise::min(1.0, precise::min((_2363 * _295) / _2353, (_2363 * _294) / _2353))) / _295;
                float3 _2394;
                if (_2388 > 0.0)
                {
                    _2394 = _2349 * _2388;
                }
                else
                {
                    _2394 = float3(0.0);
                }
                float3 _2443;
                if (_2056)
                {
                    float3 _2401 = fast::normalize(_224 + _224);
                    float _2402 = dot(_290, _2401);
                    float _2403 = dot(_224, _2401);
                    float _2404 = _2402 * _2402;
                    float _2414 = ((2.0 * _2402) * _295) / _2403;
                    float _2419 = sqrt((_2403 * _2403) + 399.0);
                    float _2420 = _2419 - _2403;
                    float _2421 = _2419 + _2403;
                    float _2422 = _2420 / _2421;
                    float _2427 = ((_2403 * _2421) - 1.0) / ((_2403 * _2420) + 1.0);
                    float _2435 = (((((0.5 * _2422) * _2422) * (1.0 + (_2427 * _2427))) * (exp((_2404 - 1.0) / (0.122500002384185791015625 * _2404)) / ((0.4900000095367431640625 * _2404) * _2404))) * precise::min(1.0, precise::min(_2414, _2414))) / _295;
                    float3 _2441;
                    if (_2435 > 0.0)
                    {
                        _2441 = (_2349 * Material.fills.x) * _2435;
                    }
                    else
                    {
                        _2441 = float3(0.0);
                    }
                    _2443 = _2394 + _2441;
                }
                else
                {
                    _2443 = _2394;
                }
                float3 _2498;
                if (_2085)
                {
                    float3 _2447 = fast::normalize(_217 * float3(-1.0, -1.0, 1.0));
                    float3 _2452 = fast::normalize(_2447 + _224);
                    float _2453 = dot(_290, _2452);
                    float _2454 = dot(_224, _2452);
                    float _2456 = dot(_2447, _2452);
                    float _2457 = _2453 * _2453;
                    float _2465 = 2.0 * _2453;
                    float _2474 = sqrt((_2456 * _2456) + 399.0);
                    float _2475 = _2474 - _2456;
                    float _2476 = _2474 + _2456;
                    float _2477 = _2475 / _2476;
                    float _2482 = ((_2456 * _2476) - 1.0) / ((_2456 * _2475) + 1.0);
                    float _2490 = (((((0.5 * _2477) * _2477) * (1.0 + (_2482 * _2482))) * (exp((_2457 - 1.0) / (0.122500002384185791015625 * _2457)) / ((0.4900000095367431640625 * _2457) * _2457))) * precise::min(1.0, precise::min((_2465 * _295) / _2454, (_2465 * dot(_290, _2447)) / _2454))) / _295;
                    float3 _2496;
                    if (_2490 > 0.0)
                    {
                        _2496 = (_2349 * Material.fills.y) * _2490;
                    }
                    else
                    {
                        _2496 = float3(0.0);
                    }
                    _2498 = _2443 + _2496;
                }
                else
                {
                    _2498 = _2443;
                }
                float3 _2551;
                if (_2106)
                {
                    float3 _2501 = float3(1.0) - _224;
                    float3 _2505 = fast::normalize(float3(1.0));
                    float _2506 = dot(_290, _2505);
                    float _2507 = dot(_224, _2505);
                    float _2509 = dot(_2501, _2505);
                    float _2510 = _2506 * _2506;
                    float _2518 = 2.0 * _2506;
                    float _2527 = sqrt((_2509 * _2509) + 399.0);
                    float _2528 = _2527 - _2509;
                    float _2529 = _2527 + _2509;
                    float _2530 = _2528 / _2529;
                    float _2535 = ((_2509 * _2529) - 1.0) / ((_2509 * _2528) + 1.0);
                    float _2543 = (((((0.5 * _2530) * _2530) * (1.0 + (_2535 * _2535))) * (exp((_2510 - 1.0) / (0.122500002384185791015625 * _2510)) / ((0.4900000095367431640625 * _2510) * _2510))) * precise::min(1.0, precise::min((_2518 * _295) / _2507, (_2518 * dot(_290, _2501)) / _2507))) / _295;
                    float3 _2549;
                    if (_2543 > 0.0)
                    {
                        _2549 = (_2349 * Material.fills.z) * _2543;
                    }
                    else
                    {
                        _2549 = float3(0.0);
                    }
                    _2551 = _2498 + _2549;
                }
                else
                {
                    _2551 = _2498;
                }
                _2567 = _2551 * (0.100000001490116119384765625 * Material.shadowTint.w);
            }
            else
            {
                _2567 = Material.specular.xyz * powr(precise::max(dot(fast::normalize(_224 + _217), _290), 9.9999999747524270787835121154785e-07), Material.specular.w);
            }
            float3 _2570 = _2567 * Material.reflection.z;
            float3 _2572 = _2309.xyz + _2570;
            _2581 = float4(_2572.x, _2572.y, _2572.z, _2309.w);
            _2582 = _2136 + precise::max(_2570.x, precise::max(_2570.y, _2570.z));
            _2583 = _2331 + _2570;
        }
        else
        {
            _2581 = _2309;
            _2582 = _2136;
            _2583 = _2331;
        }
        bool _2592;
        if (Material.base.y > 0.5)
        {
            _2592 = Material.reflection.w > 0.0;
        }
        else
        {
            _2592 = false;
        }
        float4 _2643;
        float3 _2644;
        float _2645;
        if (_2592)
        {
            float4 _2611 = sphereTexture.sample(sphereSampler, float2((dot(_290, Material.cameraRight.xyz) * 0.5) + 0.5, 0.5 - (0.5 * dot(_290, Material.cameraUp.xyz))));
            float3 _2615 = _2611.xyz * Material.reflection.w;
            float4 _2640;
            float3 _2641;
            float _2642;
            if (Material.base.y > 1.5)
            {
                float3 _2621 = _2581.xyz + _2615;
                _2640 = float4(_2621.x, _2621.y, _2621.z, _2581.w);
                _2641 = _2583 + _2615;
                _2642 = _2582 + precise::max(_2615.x, precise::max(_2615.y, _2615.z));
            }
            else
            {
                float3 _2631 = _2581.xyz * _2615;
                _2640 = float4(_2631.x, _2631.y, _2631.z, _2581.w);
                _2641 = _2583 * _2615;
                _2642 = _2582 * precise::max(_2615.x, precise::max(_2615.y, _2615.z));
            }
            _2643 = _2640;
)msl")
        + std::string(R"msl(            _2644 = _2641;
            _2645 = _2642;
        }
        else
        {
            _2643 = _2581;
            _2644 = _2583;
            _2645 = _2582;
        }
        float _2662;
        if (Material.images.y > 0.5)
        {
            _2662 = _2645 + (((biasTexture.sample(biasSampler, _289).x * 2.0) - 1.0) * Material.normalInfo.z);
        }
        else
        {
            _2662 = _2645;
        }
        bool _2668;
        float4 _2677;
        do
        {
            float _2665 = fast::clamp(_2662, 0.0, 1.0);
            _2668 = Material.images.w < 0.5;
            if (_2668)
            {
                _2677 = float4(_2665, _2665, _2665, 1.0);
                break;
            }
            _2677 = hintTexture.sample(hintSampler, float2(_2665, 0.0));
            break;
        } while(false);
        bool _2683;
        if (_231)
        {
            _2683 = Material.shadowUse.z > 0.5;
        }
        else
        {
            _2683 = false;
        }
        float4 _2699;
        if (_2683)
        {
            float4 _2697;
            do
            {
                float _2688 = fast::clamp(_2023, 0.0, 1.0);
                if (_2668)
                {
                    _2697 = float4(_2688, _2688, _2688, 1.0);
                    break;
                }
                _2697 = hintTexture.sample(hintSampler, float2(_2688, 0.0));
                break;
            } while(false);
            _2699 = _2677 * _2697;
        }
        else
        {
            _2699 = _2677;
        }
        float4 _2784;
        if (Material.edge.x < 0.5)
        {
            float _2704 = 1.0 - _2699.w;
            float4 _2783;
            if (Material.highlight.w > 0.5)
            {
                float4 _2714 = highlightTexture.sample(highlightSampler, _289);
                float3 _2715 = _2714.xyz;
                float3 _2717 = float3(_2699.w);
                float3 _2718 = mix(_2715, _2643.xyz, _2717);
                float4 _2736;
                if (Material.highlight.x > 0.5)
                {
                    float3 _2734 = mix(_2715 * precise::max(((1.2000000476837158203125 - (_2699.w * 0.20000000298023223876953125)) * Material.highlight.z) * 0.5, 1.10000002384185791015625), _2718.xyz, _2717);
                    _2736 = float4(_2734.x, _2734.y, _2734.z, _2643.w);
                }
                else
                {
                    _2736 = float4(_2718.x, _2718.y, _2718.z, _2643.w);
                }
                _2783 = _2736;
            }
            else
            {
                float4 _2782;
                if (Material.highlight.x > 0.5)
                {
                    float4 _2781;
                    if (Material.highlight.y < 0.5)
                    {
                        float _2759;
                        if (_2704 > 0.0)
                        {
                            _2759 = 1.0 + powr(precise::max(_2704, 9.9999999747524270787835121154785e-07), 1.0 / precise::max(Material.highlight.z, 9.9999997473787516355514526367188e-05));
                        }
                        else
                        {
                            _2759 = 1.0;
                        }
                        float3 _2763 = mix(_2643.xyz * _2759, _2643.xyz, float3(_2699.w));
                        _2781 = float4(_2763.x, _2763.y, _2763.z, _2643.w);
                    }
                    else
                    {
                        float3 _2779 = mix(powr(precise::max(_2643.xyz, float3(9.9999999747524270787835121154785e-07)), float3(1.0 / (2.0 - _2699.w))) * (1.0 + (((Material.highlight.z * Material.highlight.z) * Material.highlight.z) * 0.00999999977648258209228515625)), _2643.xyz, float3(_2699.w));
                        _2781 = float4(_2779.x, _2779.y, _2779.z, _2643.w);
                    }
                    _2782 = _2781;
                }
                else
                {
                    _2782 = _2643;
                }
                _2783 = _2782;
            }
            _2784 = _2783;
        }
        else
        {
            _2784 = _2643;
        }
        float3 _2787 = mix(_2644, _2784.xyz, _2699.xyz);
        float _2789 = _2787.x;
        float4 _2792 = float4(_2789, _2787.yz, _2784.w);
        if (Material.sdfC.z > 0.5)
        {
            _2843 = float4(mix(float3(precise::max(_2789, precise::max(_2787.y, _2787.z))) * (_1998 ? 0.699999988079071044921875 : 0.3499999940395355224609375), float3(1.0, 0.25, 0.1500000059604644775390625), float3(dropMask.read(uint2(int3(int2(gl_FragCoord.xy), 0).xy), 0).x * 0.85000002384185791015625)), _2784.w);
            break;
        }
        if (_200)
        {
            _2843 = fast::clamp(float4(powr(precise::max(_2792.xyz, float3(9.9999999747524270787835121154785e-07)), float3(Material.edge.y)) * Material.edge.z, _2784.w), float4(0.0), float4(1.0));
            break;
        }
        float4 _2842;
        if (Material.selfMul.w > 0.5)
        {
            _2842 = fast::clamp(_2792, float4(0.0), float4(1.0));
        }
        else
        {
            _2842 = _2792;
        }
        _2843 = _2842;
        break;
    } while(false);
    out.out_var_SV_Target0 = _2843;
    return out;
}

)msl");
    return text.c_str();
}

// alt_edge.vert.hlsl
inline const char* AltEdgeVertexMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Frame
{
    float4x4 viewProjection;
    float4 cameraRight;
    float4 cameraUp;
    float4 eyePosition;
    float4 toLight;
    float4 toonHorizontal;
    float4 specular;
    float4 ownEdge;
};

struct main0_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float2 out_var_TEXCOORD1 [[user(locn1)]];
    float2 out_var_TEXCOORD2 [[user(locn2)]];
    float2 out_var_TEXCOORD3 [[user(locn3)]];
    float3 out_var_TEXCOORD4 [[user(locn4)]];
    float3 out_var_TEXCOORD5 [[user(locn5)]];
    float3 out_var_TEXCOORD6 [[user(locn6)]];
    float4 gl_Position [[position]];
};

struct main0_in
{
    float3 in_var_TEXCOORD0 [[attribute(0)]];
    float3 in_var_TEXCOORD1 [[attribute(1)]];
    float2 in_var_TEXCOORD2 [[attribute(2)]];
    float4 in_var_TEXCOORD3 [[attribute(3)]];
};

vertex main0_out main0(main0_in in [[stage_in]], constant type_Frame& Frame [[buffer(0)]], texture2d<float> scaleTexture [[texture(0)]], sampler scaleSampler [[sampler(0)]])
{
    main0_out out = {};
    float _75;
    if (Frame.ownEdge.z > 0.0)
    {
        _75 = Frame.ownEdge.y * (1.0 + (scaleTexture.sample(scaleSampler, in.in_var_TEXCOORD2, level(0.0)).x * Frame.ownEdge.z));
    }
    else
    {
        _75 = Frame.ownEdge.y;
    }
    float3 _76 = fast::normalize(in.in_var_TEXCOORD1);
    float4 _90 = Frame.viewProjection * float4(in.in_var_TEXCOORD0, 1.0);
    float4 _125;
    if (Frame.ownEdge.x > 1.5)
    {
        _125 = Frame.viewProjection * float4(in.in_var_TEXCOORD0 + (_76 * (_75 * _90.w)), 1.0);
    }
    else
    {
        float2 _111 = (Frame.viewProjection * float4(mix(_76, Frame.toLight.xyz, float3(Frame.ownEdge.w)), 0.0)).xy;
        float _112 = length(_111);
        float4 _124;
        if (_112 > 9.9999999747524270787835121154785e-07)
        {
            float2 _122 = _90.xy + ((_111 / float2(_112)) * (_75 * _90.w));
            _124 = float4(_122.x, _122.y, _90.z, _90.w);
        }
        else
        {
            _124 = _90;
        }
        _125 = _124;
    }
    out.gl_Position = _125;
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD2;
    out.out_var_TEXCOORD1 = in.in_var_TEXCOORD3.xy;
    out.out_var_TEXCOORD2 = float2(0.0);
    out.out_var_TEXCOORD3 = float2(0.0);
    out.out_var_TEXCOORD4 = float3(0.0);
    out.out_var_TEXCOORD5 = _76;
    out.out_var_TEXCOORD6 = Frame.eyePosition.xyz - in.in_var_TEXCOORD0;
    return out;
}

)msl");
    return text.c_str();
}

// alt_drop.frag.hlsl
inline const char* AltDropFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Material
{
    float4 info;
};

struct main0_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment main0_out main0(main0_in in [[stage_in]], constant type_Material& Material [[buffer(0)]], texture2d<float> baseTexture [[texture(0)]], sampler baseSampler [[sampler(0)]])
{
    main0_out out = {};
    float4 _57;
    do
    {
        if (Material.info.x < 0.5)
        {
            _57 = float4(0.0, 0.0, 0.0, 1.0);
            break;
        }
        float _55;
        if (Material.info.y > 0.5)
        {
            _55 = Material.info.z * baseTexture.sample(baseSampler, in.in_var_TEXCOORD0).w;
        }
        else
        {
            _55 = Material.info.z;
        }
        _57 = float4(1.0, 1.0, 1.0, _55);
        break;
    } while(false);
    out.out_var_SV_Target0 = _57;
    return out;
}

)msl");
    return text.c_str();
}

// alt_depth.frag.hlsl
inline const char* AltDepthFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Material
{
    float4 info;
    float4 forward;
};

struct main0_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float3 in_var_TEXCOORD5 [[user(locn5)]];
    float3 in_var_TEXCOORD6 [[user(locn6)]];
};

fragment main0_out main0(main0_in in [[stage_in]], constant type_Material& Material [[buffer(0)]], texture2d<float> baseTexture [[texture(0)]], sampler baseSampler [[sampler(0)]])
{
    main0_out out = {};
    float _50;
    if (Material.info.x > 0.5)
    {
        _50 = Material.info.y * baseTexture.sample(baseSampler, in.in_var_TEXCOORD0).w;
    }
    else
    {
        _50 = Material.info.y;
    }
    if (_50 < 0.5)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = float4(fast::normalize(in.in_var_TEXCOORD5), -dot(in.in_var_TEXCOORD6, Material.forward.xyz));
    return out;
}

)msl");
    return text.c_str();
}

// alt_ao.frag.hlsl
inline const char* AltAoFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
};

struct type_View
{
    float4 aoInfo;
    float4 pane;
};

constant spvUnsafeArray<float, 10> _66 = spvUnsafeArray<float, 10>({ 0.02099999971687793731689453125, 0.3950000107288360595703125, 0.84200000762939453125, 0.693000018596649169921875, 0.23499999940395355224609375, 0.703000009059906005859375, 0.3499999940395355224609375, 0.3039999902248382568359375, 0.920000016689300537109375, 0.527000010013580322265625 });

struct main0_out
{
    float out_var_SV_Target0 [[color(0)]];
};

fragment main0_out main0(constant type_View& View [[buffer(0)]], texture2d<float> depthMap [[texture(0)]], float4 gl_FragCoord [[position]])
{
    main0_out out = {};
    float _199;
    do
    {
        float4 _81 = depthMap.read(uint2(int3(int2(gl_FragCoord.xy), 0).xy), 0);
        float _82 = _81.w;
        if (_82 <= 0.0)
        {
            _199 = 0.0;
            break;
        }
        float _87 = powr(precise::max(0.5, _82), 0.4000000059604644775390625);
        float _90 = 0.0500000007450580596923828125 * ((5.0 / _87) + 0.300000011920928955078125);
        float _96 = ((_82 * 0.004999999888241291046142578125) + (_87 * 0.0500000007450580596923828125)) * View.aoInfo.z;
        float _102 = ((_82 * 0.0500000007450580596923828125) + (_87 * 2.0)) * View.aoInfo.y;
        float _108 = fract(52.98291778564453125 * fract(dot(floor(gl_FragCoord.xy), float2(0.067110560834407806396484375, 0.005837149918079376220703125)))) * 6.283185482025146484375;
        float _110;
        _110 = 0.0;
        float _111;
        for (int _113 = 0; _113 < 60; _110 = _111, _113++)
        {
            float _118 = float(_113);
            float _121 = 1.0 - ((_118 + 0.5) * 0.0333333350718021392822265625);
            float _123 = (_118 * 2.399960041046142578125) + _108;
            float3 _141 = float3(float2(cos(_123), sin(_123)) * sqrt(fast::clamp(1.0 - (_121 * _121), 0.0, 1.0)), _121) * (_66[uint(_113 * 7) % 10u] * _90);
            float3 _143 = _81.xyz;
            float4 _165 = depthMap.read(uint2(int3(int2(fast::clamp(gl_FragCoord.xy + (((_141.xy * float(int(sign(dot(_141, _143))))) * float2(1.0, -1.0)) * View.pane.zw), View.pane.xy, (View.pane.xy + View.pane.zw) - float2(1.0))), 0).xy), 0);
            float _166 = _165.w;
            if (_166 <= 0.0)
            {
                _111 = _110;
                continue;
            }
            float _170 = _82 - _166;
            _111 = _110 + ((smoothstep(0.0, _96, _170) * (1.0 - sqrt(smoothstep(_96, _102, _170)))) * (1.0 - dot(_165.xyz, _143)));
        }
        float _188 = ((_110 * 0.0333333350718021392822265625) * View.aoInfo.x) * (1.0 + precise::min(_82 * 0.008333333767950534820556640625, 2.0));
        float _198;
        if (_188 > 0.0)
        {
            _198 = powr(_188 * 1.5, precise::max(0.5, 1.5 - _188)) * 0.666666686534881591796875;
        }
        else
        {
            _198 = 0.0;
        }
        _199 = _198;
        break;
    } while(false);
    out.out_var_SV_Target0 = _199;
    return out;
}

)msl");
    return text.c_str();
}

// alt_cast.vert.hlsl
inline const char* AltCastVertexMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Frame
{
    float4x4 lightMatrix;
};

struct main0_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float2 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct main0_in
{
    float3 in_var_TEXCOORD0 [[attribute(0)]];
    float2 in_var_TEXCOORD2 [[attribute(2)]];
};

vertex main0_out main0(main0_in in [[stage_in]], constant type_Frame& Frame [[buffer(0)]])
{
    main0_out out = {};
    float4 _37 = Frame.lightMatrix * float4(in.in_var_TEXCOORD0, 1.0);
    float2 _42 = _37.xy + (float2(0.00048828125, -0.00048828125) * _37.w);
    out.gl_Position = float4(_42.x, _42.y, _37.z, _37.w);
    out.out_var_TEXCOORD0 = _37.zw;
    out.out_var_TEXCOORD1 = in.in_var_TEXCOORD2;
    return out;
}

)msl");
    return text.c_str();
}

// alt_cast.frag.hlsl
inline const char* AltCastFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct main0_out
{
    float out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float2 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment main0_out main0(main0_in in [[stage_in]], texture2d<float> baseTexture [[texture(0)]], sampler baseSampler [[sampler(0)]])
{
    main0_out out = {};
    if (baseTexture.sample(baseSampler, in.in_var_TEXCOORD1).w < 0.00999999977648258209228515625)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = in.in_var_TEXCOORD0.x / in.in_var_TEXCOORD0.y;
    return out;
}

)msl");
    return text.c_str();
}

// wire.frag.hlsl
inline const char* WireFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Wire
{
    float4 wireColor;
};

struct main0_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment main0_out main0(constant type_Wire& Wire [[buffer(0)]])
{
    main0_out out = {};
    out.out_var_SV_Target0 = Wire.wireColor;
    return out;
}

)msl");
    return text.c_str();
}

// weight.vert.hlsl
inline const char* WeightVertexMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Frame
{
    float4x4 viewProjection;
    float4 eyePosition;
};

struct main0_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct main0_in
{
    float3 in_var_TEXCOORD0 [[attribute(0)]];
    float3 in_var_TEXCOORD1 [[attribute(1)]];
    float4 in_var_TEXCOORD2 [[attribute(2)]];
};

vertex main0_out main0(main0_in in [[stage_in]], constant type_Frame& Frame [[buffer(0)]])
{
    main0_out out = {};
    out.gl_Position = Frame.viewProjection * float4(in.in_var_TEXCOORD0, 1.0);
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD2.xyz * (0.550000011920928955078125 + (0.449999988079071044921875 * abs(dot(fast::normalize(in.in_var_TEXCOORD1), fast::normalize(Frame.eyePosition.xyz - in.in_var_TEXCOORD0))))), 1.0);
    return out;
}

)msl");
    return text.c_str();
}

// weight.frag.hlsl
inline const char* WeightFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct main0_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment main0_out main0(main0_in in [[stage_in]])
{
    main0_out out = {};
    out.out_var_SV_Target0 = in.in_var_TEXCOORD0;
    return out;
}

)msl");
    return text.c_str();
}

} // namespace mdsviewer

// 自動で作ったファイル。手で直さない（port/tools/gen_msl.py が、viewer/shaders の HLSL から作る）。
// Mac（Metal）用のシェーダー。Mac ではまだ一度も動かしていない。
// source ddd49ade2cf551ec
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
    float4 lookData[73];
    float4 fakeU;
    float4 fakeV;
    float4 fakeD;
    float4 fakeFront;
};

constant spvUnsafeArray<float2, 12> _428 = spvUnsafeArray<float2, 12>({ float2(0.0, 0.3499999940395355224609375), float2(0.3030000030994415283203125, -0.17499999701976776123046875), float2(-0.3030000030994415283203125, -0.17499999701976776123046875), float2(0.60000002384185791015625, 0.0), float2(0.185000002384185791015625, 0.57099997997283935546875), float2(-0.48500001430511474609375, 0.352999985218048095703125), float2(-0.48500001430511474609375, -0.352999985218048095703125), float2(0.185000002384185791015625, -0.57099997997283935546875), float2(0.7070000171661376953125), float2(-0.966000020503997802734375, 0.259000003337860107421875), float2(-0.259000003337860107421875, -0.966000020503997802734375), float2(0.966000020503997802734375, -0.259000003337860107421875) });
constant spvUnsafeArray<float2, 24> _429 = spvUnsafeArray<float2, 24>({ float2(0.143999993801116943359375, 0.0), float2(-0.18400000035762786865234375, 0.1689999997615814208984375), float2(0.0280000008642673492431640625, -0.3219999969005584716796875), float2(0.23199999332427978515625, 0.3030000030994415283203125), float2(-0.42599999904632568359375, -0.07500000298023223876953125), float2(0.4040000140666961669921875, -0.2569999992847442626953125), float2(-0.13500000536441802978515625, 0.5030000209808349609375), float2(-0.2579999864101409912109375, -0.495999991893768310546875), float2(0.5590000152587890625, 0.203999996185302734375), float2(-0.5820000171661376953125, 0.23999999463558197021484375), float2(0.2800000011920928955078125, -0.59899997711181640625), float2(0.20700000226497650146484375, 0.660000026226043701171875), float2(-0.624000012874603271484375, -0.361999988555908203125), float2(0.732999980449676513671875, -0.16099999845027923583984375), float2(-0.4469999969005584716796875, 0.635999977588653564453125), float2(-0.10300000011920928955078125, -0.796999990940093994140625), float2(0.634000003337860107421875, 0.533999979496002197265625), float2(-0.852999985218048095703125, 0.0350000001490116119384765625), float2(0.6219999790191650390625, -0.619000017642974853515625), float2(-0.0419999994337558746337890625, 0.89999997615814208984375), float2(-0.59200000762939453125, -0.709999978542327880859375), float2(0.938000023365020751953125, 0.12600000202655792236328125), float2(-0.795000016689300537109375, 0.552999973297119140625), float2(0.21699999272823333740234375, -0.964999973773956298828125) });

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
    float4 _6985;
    do
    {
        float4 _465 = baseTexture.sample(baseSampler, in.in_var_TEXCOORD0);
        float4 _469 = toonTexture.sample(toonSampler, in.in_var_TEXCOORD2);
        bool _474 = Material.switches.y > 2.5;
        float4 _478 = sphereTexture.sample(sphereSampler, select(in.in_var_TEXCOORD3, in.in_var_TEXCOORD1, bool2(_474)));
        float4 _482 = toonTexture.sample(toonSampler, float2(0.5, 0.980000019073486328125));
        float3 _483 = _482.xyz;
        bool _490;
        if (Material.switches.w > 1.5)
        {
            _490 = Material.switches.w < 2.5;
        }
        else
        {
            _490 = false;
        }
        if (_490)
        {
            float _502;
            if (Material.switches.x > 0.5)
            {
                _502 = Material.color.w * _465.w;
            }
            else
            {
                _502 = Material.color.w;
            }
            if (_502 < 0.300000011920928955078125)
            {
                discard_fragment();
            }
            _6985 = float4(0.0);
            break;
        }
        bool _510;
        if (Material.switches.w > 0.5)
        {
            _510 = Material.switches.w < 1.5;
        }
        else
        {
            _510 = false;
        }
        if (_510)
        {
            float3 _516 = Material.color.xyz * 0.5;
            float3 _528;
            float _529;
            if (Material.switches.x > 0.5)
            {
                _528 = _516 * _465.xyz;
                _529 = Material.color.w * _465.w;
            }
            else
            {
                _528 = _516;
                _529 = Material.color.w;
            }
            if (_529 < 0.0039215688593685626983642578125)
            {
                discard_fragment();
            }
            _6985 = float4(mix(Material.edgeColor.xyz, _528, float3(Material.extra.w)), _529);
            break;
        }
        if (Material.switches.z > 0.5)
        {
            if (Material.lookData[14].z > 0.5)
            {
                discard_fragment();
            }
            if (Material.lookData[15].y > 0.5)
            {
                float _568;
                if (Material.switches.x > 0.5)
                {
                    _568 = _465.w;
                }
                else
                {
                    _568 = 1.0;
                }
                _6985 = float4(mix(float3(1.0), Material.shadowColor.xyz, float3(Material.shade.z * _568)), 1.0);
                break;
            }
            float3 _582 = fast::normalize(Material.toLight.xyz);
            float3 _583 = fast::normalize(in.in_var_TEXCOORD5);
            float3 _584 = fast::normalize(in.in_var_TEXCOORD6);
            float3 _588 = Material.eyeTime.xyz - in.in_var_TEXCOORD6;
            float2 _693;
            if (Material.lookData[60].y > 0.0)
            {
                float2 _609 = in.in_var_TEXCOORD0 - float2(Material.lookData[65].x, Material.lookData[65].y);
                float2 _617;
                if (Material.lookData[65].w > 1.5)
                {
                    _617 = float2(Material.lookData[66].x, Material.lookData[66].y);
                }
                else
                {
                    _617 = float2(1.0 - Material.lookData[65].x, Material.lookData[65].y);
                }
                float2 _618 = in.in_var_TEXCOORD0 - _617;
                bool _625;
                if (Material.lookData[65].w > 0.5)
                {
                    _625 = dot(_618, _618) < dot(_609, _609);
                }
                else
                {
                    _625 = false;
                }
                float2 _629 = select(_609, _618, bool2(_625)) / float2(Material.lookData[65].z);
                float3 _636 = _584 - Material.headFront.xyz;
                float3 _637 = dfdx(_588);
                float3 _638 = dfdy(_588);
                float3 _651 = (cross(_638, _583) * dfdx(in.in_var_TEXCOORD0).x) + (cross(_583, _637) * dfdy(in.in_var_TEXCOORD0).x);
                float3 _658 = dfdx(_588);
                float3 _659 = dfdy(_588);
                float3 _672 = (cross(_659, _583) * dfdx(in.in_var_TEXCOORD0).y) + (cross(_583, _658) * dfdy(in.in_var_TEXCOORD0).y);
                float2 _684 = float2(dot(_636, _651 * (((dot(_583, cross(_637, _638)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_651, _651) + 9.9999999600419720025001879548654e-13))), dot(_636, _672 * (((dot(_583, cross(_658, _659)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_672, _672) + 9.9999999600419720025001879548654e-13)))) * ((Material.lookData[60].y * 4.0) / precise::max(dot(_583, _584), 0.3499999940395355224609375));
                _693 = in.in_var_TEXCOORD0 - ((_684 * precise::min(1.0, 0.5 / precise::max(length(_684), 9.9999997473787516355514526367188e-05))) * (Material.lookData[65].z * fast::clamp(1.0 - dot(_629, _629), 0.0, 1.0)));
            }
            else
            {
                _693 = in.in_var_TEXCOORD0;
            }
            float2 _719;
            if (Material.lookData[60].z > 0.0)
            {
                float _702 = (Material.eyeTime.w * 6.283185482025146484375) * Material.lookData[60].w;
                _719 = _693 + (float2(sin(_702 + (_693.y * 9.0)), cos((_702 * 1.37000000476837158203125) + (_693.x * 7.0))) * ((0.0199999995529651641845703125 * Material.lookData[60].z) * Material.lookData[65].z));
            }
            else
            {
                _719 = _693;
            }
            bool _722 = Material.lookData[71].x > 0.5;
            float4 _730;
)msl")
        + std::string(R"msl(            if (_722)
            {
                _730 = lookImage_mask_texture.sample(lookSampler_mask_texture, _719);
            }
            else
            {
                _730 = float4(1.0);
            }
            float4 _741;
            if (Material.lookData[71].y > 0.5)
            {
                _741 = lookImage_mask2_texture.sample(lookSampler_mask2_texture, _719);
            }
            else
            {
                _741 = float4(1.0);
            }
            bool _750;
            if (Material.lookData[70].x > 0.5)
            {
                _750 = Material.lookData[25].x > 0.0;
            }
            else
            {
                _750 = false;
            }
            float3 _823;
            if (_750)
            {
                float4 _756 = lookImage_normal_texture.sample(lookSampler_normal_texture, _719);
                float3 _763 = ((_756.xyz * 2.0) - float3(1.0)) * float3(Material.lookData[25].x, Material.lookData[25].x, 1.0);
                float3 _772;
                if (Material.lookData[25].y > 0.5)
                {
                    float3 _771 = _763;
                    _771.y = -_763.y;
                    _772 = _771;
                }
                else
                {
                    _772 = _763;
                }
                float3 _777 = dfdx(_588);
                float3 _778 = dfdy(_588);
                float3 _791 = (cross(_778, _583) * dfdx(_719).x) + (cross(_583, _777) * dfdy(_719).x);
                float3 _797 = dfdx(_588);
                float3 _798 = dfdy(_588);
                float3 _811 = (cross(_798, _583) * dfdx(_719).y) + (cross(_583, _797) * dfdy(_719).y);
                _823 = fast::normalize((((_791 * (((dot(_583, cross(_777, _778)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_791, _791) + 9.9999999600419720025001879548654e-13))) * _772.x) - ((_811 * (((dot(_583, cross(_797, _798)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_811, _811) + 9.9999999600419720025001879548654e-13))) * _772.y)) + (_583 * precise::max(_772.z, 0.0500000007450580596923828125)));
            }
            else
            {
                _823 = _583;
            }
            bool _832;
            if (Material.lookData[70].y > 0.5)
            {
                _832 = Material.lookData[25].z > 0.0;
            }
            else
            {
                _832 = false;
            }
            float3 _908;
            if (_832)
            {
                float4 _841 = lookImage_detail_texture.sample(lookSampler_detail_texture, (_719 * Material.lookData[25].w));
                float3 _848 = ((_841.xyz * 2.0) - float3(1.0)) * float3(Material.lookData[25].z, Material.lookData[25].z, 1.0);
                float3 _857;
                if (Material.lookData[25].y > 0.5)
                {
                    float3 _856 = _848;
                    _856.y = -_848.y;
                    _857 = _856;
                }
                else
                {
                    _857 = _848;
                }
                float3 _862 = dfdx(_588);
                float3 _863 = dfdy(_588);
                float3 _876 = (cross(_863, _823) * dfdx(_719).x) + (cross(_823, _862) * dfdy(_719).x);
                float3 _882 = dfdx(_588);
                float3 _883 = dfdy(_588);
                float3 _896 = (cross(_883, _823) * dfdx(_719).y) + (cross(_823, _882) * dfdy(_719).y);
                _908 = fast::normalize((((_876 * (((dot(_823, cross(_862, _863)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_876, _876) + 9.9999999600419720025001879548654e-13))) * _857.x) - ((_896 * (((dot(_823, cross(_882, _883)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_896, _896) + 9.9999999600419720025001879548654e-13))) * _857.y)) + (_823 * precise::max(_857.z, 0.0500000007450580596923828125)));
            }
            else
            {
                _908 = _823;
            }
            float3 _913 = fast::normalize(mix(_908, _582, float3(Material.extra.z)));
            float _915 = fast::clamp(dot(_913, _584), 0.0, 1.0);
            float _923 = dot(_913, Material.cameraUp.xyz);
            float2 _924 = float2(dot(_913, Material.cameraRight.xyz), _923);
            float4 _928 = baseTexture.sample(baseSampler, _719);
            float4 _937;
            if (Material.switches.x > 0.5)
            {
                _937 = Material.color * _928;
            }
            else
            {
                _937 = Material.color;
            }
            float4 _967;
            if (_474)
            {
                _967 = _937 * _478;
            }
            else
            {
                float4 _965;
                if (Material.switches.y > 1.5)
                {
                    float3 _963 = _937.xyz + (_478.xyz * Material.shine.w);
                    _965 = float4(_963.x, _963.y, _963.z, _937.w);
                }
                else
                {
                    float4 _957;
                    if (Material.switches.y > 0.5)
                    {
                        float3 _955 = _937.xyz * mix(float3(1.0), _478.xyz, float3(fast::clamp(Material.shine.w, 0.0, 1.0)));
                        _957 = float4(_955.x, _955.y, _955.z, _937.w);
                    }
                    else
                    {
                        _957 = _937;
                    }
                    _965 = _957;
                }
                _967 = _965;
            }
            float4 _1010;
            if (Material.lookData[40].y > 0.0)
            {
                float _981;
                if (Material.lookData[40].z > 0.5)
                {
                    _981 = _588.y;
                }
                else
                {
                    _981 = _719.y;
                }
                float _987 = Material.lookData[41].x - Material.lookData[40].w;
                float _992 = fast::clamp((_981 - Material.lookData[40].w) / ((abs(_987) < 0.001000000047497451305389404296875) ? 0.001000000047497451305389404296875 : _987), 0.0, 1.0);
                float3 _1008 = _967.xyz * mix(float3(1.0), mix(Material.lookData[42].xyz, Material.lookData[43].xyz, float3((_992 * _992) * (3.0 - (2.0 * _992)))), float3(Material.lookData[40].y));
                _1010 = float4(_1008.x, _1008.y, _1008.z, _967.w);
            }
            else
            {
                _1010 = _967;
            }
            float4 _1115;
            if (Material.lookData[26].x > 0.0)
            {
                float2 _1018 = _719 * Material.lookData[26].y;
                float _1019 = _1018.x;
                float _1021 = _1018.y;
                float2 _1028 = fract(_1018) - float2(0.5);
                float _1038 = cos(_1028.x * 3.141590118408203125);
                float _1041 = cos(_1028.y * 3.141590118408203125);
                float2 _1049 = floor(_1018);
                float _1053 = floor((_1049.x * 10.0) + 0.5);
                float _1058 = _1053 - (floor((_1053 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1062 = floor((_1049.y * 10.0) + 0.5);
                float _1070 = ((34.0 * _1058) + 1.0) * _1058;
                float _1076 = (_1070 - (floor((_1070 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1062 - (floor((_1062 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1081 = _1076 - (floor((_1076 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1084 = ((34.0 * _1081) + 1.0) * _1081;
                float _1090 = (_1084 - (floor((_1084 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1058;
                float _1095 = _1090 - (floor((_1090 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1098 = ((34.0 * _1095) + 1.0) * _1095;
                float3 _1113 = _1010.xyz * (1.0 - (((((0.550000011920928955078125 - (0.449999988079071044921875 * mix(_1038 * (0.699999988079071044921875 + (0.300000011920928955078125 * _1041)), _1041 * (0.699999988079071044921875 + (0.300000011920928955078125 * _1038)), float(fract((floor(_1019) + floor(_1021)) * 0.5) < 0.25)))) + ((_1098 - (floor((_1098 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00034602076630108058452606201171875)) * 0.5) * Material.lookData[26].x) * fast::clamp(1.60000002384185791015625 - (2.0 * precise::max(fwidth(_1019), fwidth(_1021))), 0.0, 1.0)));
                _1115 = float4(_1113.x, _1113.y, _1113.z, _1010.w);
            }
            else
            {
                _1115 = _1010;
            }
            bool _1118 = Material.lookData[48].z > 0.0;
            bool _1124;
            if (_1118)
            {
                _1124 = Material.lookData[72].x < 0.5;
            }
            else
            {
                _1124 = false;
            }
            float4 _1137;
            if (_1124)
            {
                float3 _1135 = _1115.xyz * mix(float3(1.0), Material.lookData[49].xyz, float3(Material.lookData[48].z * _741.z));
                _1137 = float4(_1135.x, _1135.y, _1135.z, _1115.w);
            }
            else
            {
                _1137 = _1115;
            }
            bool _1143;
            if (_1118)
            {
                _1143 = Material.lookData[72].x > 0.5;
            }
            else
            {
                _1143 = false;
            }
            float4 _1156;
            if (_1143)
            {
                float3 _1154 = _1137.xyz * mix(float3(1.0), Material.lookData[49].xyz, float3(Material.lookData[48].z * _741.z));
                _1156 = float4(_1154.x, _1154.y, _1154.z, _1137.w);
            }
            else
            {
                _1156 = _1137;
            }
            float4 _1179;
            if (Material.lookData[53].x > 0.0)
            {
                float3 _1177 = mix(_1156.xyz, mix(Material.lookData[54].xyz, _1156.xyz * ((Material.lookData[54].xyz * 0.449999988079071044921875) + float3(0.550000011920928955078125)), float3(powr(_915 + 9.9999997473787516355514526367188e-05, Material.lookData[55].x) * 0.800000011920928955078125)), float3(Material.lookData[53].x));
                _1179 = float4(_1177.x, _1177.y, _1177.z, _1156.w);
            }
            else
            {
                _1179 = _1156;
            }
            bool _1182 = Material.lookData[48].x > 0.0;
            float4 _1192;
            if (_1182)
            {
                float3 _1190 = _1179.xyz * mix(float3(1.0), float3(0.86000001430511474609375, 0.829999983310699462890625, 0.819999992847442626953125), float3(Material.lookData[48].x * _730.x));
                _1192 = float4(_1190.x, _1190.y, _1190.z, _1179.w);
            }
            else
            {
                _1192 = _1179;
            }
            float _1193 = dot(_913, _582);
            float _1195 = (_1193 * 0.5) + 0.5;
            bool _1198 = Material.lookData[72].y > 0.5;
            bool _1204;
            if (_1198)
            {
                _1204 = Material.lookData[66].z > 0.0;
            }
            else
            {
                _1204 = false;
            }
            float _1262;
            if (_1204)
            {
                float4 _1210 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, _719);
                float4 _1218 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, float2(1.0 - _719.x, _719.y));
                float _1219 = _1210.x;
                float _1221 = precise::max(_1219, _1210.y);
                float _1250;
                if (Material.lookData[66].w > 4.5)
                {
                    _1250 = precise::max(_1221, precise::max(_1218.x, _1218.y));
                }
                else
                {
                    float _1245;
                    if (Material.lookData[66].w > 3.5)
                    {
                        _1245 = precise::max(_1210.w, _1218.w);
                    }
                    else
                    {
                        bool _1236;
)msl")
        + std::string(R"msl(                        if (Material.lookData[66].w > 0.5)
                        {
                            _1236 = Material.lookData[66].w < 1.5;
                        }
                        else
                        {
                            _1236 = false;
                        }
                        float _1241;
                        if (_1236)
                        {
                            _1241 = precise::max(_1219, _1218.x);
                        }
                        else
                        {
                            _1241 = _1221;
                        }
                        _1245 = _1241;
                    }
                    _1250 = _1245;
                }
                float _1261;
                if (Material.lookData[68].y > 0.5)
                {
                    _1261 = Material.lookData[66].z * fast::clamp(_1250 * 40.0, 0.0, 1.0);
                }
                else
                {
                    _1261 = Material.lookData[66].z;
                }
                _1262 = _1261;
            }
            else
            {
                _1262 = 0.0;
            }
            float _1288;
            if (Material.lookData[23].z > 0.0)
            {
                _1288 = mix(Material.shade.y, Material.lookData[22].y, (fast::clamp(1.10000002384185791015625 - ((length(fwidth(_913)) / precise::max(length(fwidth(_588)), 9.9999997473787516355514526367188e-06)) * 0.300000011920928955078125), 0.0, 1.0) * Material.lookData[23].z) * (1.0 - (_1262 * Material.lookData[68].z)));
            }
            else
            {
                _1288 = Material.shade.y;
            }
            float _1780;
            if (Material.lookData[23].x > 0.0)
            {
                float2 _1296 = _719 * Material.lookData[23].y;
                float2 _1297 = _1296 + float2(3.099999904632568359375, 7.69999980926513671875);
                float2 _1298 = floor(_1297);
                float2 _1299 = _1297 - _1298;
                float2 _1303 = (_1299 * _1299) * (float2(3.0) - (_1299 * 2.0));
                float _1307 = floor((_1298.x * 10.0) + 0.5);
                float _1312 = _1307 - (floor((_1307 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1316 = floor((_1298.y * 10.0) + 0.5);
                float _1324 = ((34.0 * _1312) + 1.0) * _1312;
                float _1330 = (_1324 - (floor((_1324 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1316 - (floor((_1316 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1335 = _1330 - (floor((_1330 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1338 = ((34.0 * _1335) + 1.0) * _1335;
                float _1344 = (_1338 - (floor((_1338 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1312;
                float _1349 = _1344 - (floor((_1344 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1352 = ((34.0 * _1349) + 1.0) * _1349;
                float2 _1359 = _1298 + float2(1.0, 0.0);
                float _1363 = floor((_1359.x * 10.0) + 0.5);
                float _1368 = _1363 - (floor((_1363 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1372 = floor((_1359.y * 10.0) + 0.5);
                float _1380 = ((34.0 * _1368) + 1.0) * _1368;
                float _1386 = (_1380 - (floor((_1380 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1372 - (floor((_1372 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1391 = _1386 - (floor((_1386 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1394 = ((34.0 * _1391) + 1.0) * _1391;
                float _1400 = (_1394 - (floor((_1394 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1368;
                float _1405 = _1400 - (floor((_1400 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1408 = ((34.0 * _1405) + 1.0) * _1405;
                float _1415 = _1303.x;
                float2 _1417 = _1298 + float2(0.0, 1.0);
                float _1421 = floor((_1417.x * 10.0) + 0.5);
                float _1426 = _1421 - (floor((_1421 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1430 = floor((_1417.y * 10.0) + 0.5);
                float _1438 = ((34.0 * _1426) + 1.0) * _1426;
                float _1444 = (_1438 - (floor((_1438 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1430 - (floor((_1430 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1449 = _1444 - (floor((_1444 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1452 = ((34.0 * _1449) + 1.0) * _1449;
                float _1458 = (_1452 - (floor((_1452 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1426;
                float _1463 = _1458 - (floor((_1458 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1466 = ((34.0 * _1463) + 1.0) * _1463;
                float2 _1473 = _1298 + float2(1.0);
                float _1477 = floor((_1473.x * 10.0) + 0.5);
                float _1482 = _1477 - (floor((_1477 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1486 = floor((_1473.y * 10.0) + 0.5);
                float _1494 = ((34.0 * _1482) + 1.0) * _1482;
                float _1500 = (_1494 - (floor((_1494 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1486 - (floor((_1486 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1505 = _1500 - (floor((_1500 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1508 = ((34.0 * _1505) + 1.0) * _1505;
                float _1514 = (_1508 - (floor((_1508 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1482;
                float _1519 = _1514 - (floor((_1514 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1522 = ((34.0 * _1519) + 1.0) * _1519;
                float2 _1534 = (_1296 * 2.7000000476837158203125) + float2(5.30000019073486328125, 2.900000095367431640625);
                float2 _1535 = floor(_1534);
                float2 _1536 = _1534 - _1535;
                float2 _1540 = (_1536 * _1536) * (float2(3.0) - (_1536 * 2.0));
                float _1544 = floor((_1535.x * 10.0) + 0.5);
                float _1549 = _1544 - (floor((_1544 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1553 = floor((_1535.y * 10.0) + 0.5);
                float _1561 = ((34.0 * _1549) + 1.0) * _1549;
                float _1567 = (_1561 - (floor((_1561 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1553 - (floor((_1553 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1572 = _1567 - (floor((_1567 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1575 = ((34.0 * _1572) + 1.0) * _1572;
                float _1581 = (_1575 - (floor((_1575 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1549;
                float _1586 = _1581 - (floor((_1581 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1589 = ((34.0 * _1586) + 1.0) * _1586;
                float2 _1596 = _1535 + float2(1.0, 0.0);
                float _1600 = floor((_1596.x * 10.0) + 0.5);
                float _1605 = _1600 - (floor((_1600 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1609 = floor((_1596.y * 10.0) + 0.5);
                float _1617 = ((34.0 * _1605) + 1.0) * _1605;
                float _1623 = (_1617 - (floor((_1617 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1609 - (floor((_1609 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1628 = _1623 - (floor((_1623 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1631 = ((34.0 * _1628) + 1.0) * _1628;
                float _1637 = (_1631 - (floor((_1631 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1605;
                float _1642 = _1637 - (floor((_1637 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1645 = ((34.0 * _1642) + 1.0) * _1642;
                float _1652 = _1540.x;
                float2 _1654 = _1535 + float2(0.0, 1.0);
                float _1658 = floor((_1654.x * 10.0) + 0.5);
                float _1663 = _1658 - (floor((_1658 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1667 = floor((_1654.y * 10.0) + 0.5);
                float _1675 = ((34.0 * _1663) + 1.0) * _1663;
                float _1681 = (_1675 - (floor((_1675 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1667 - (floor((_1667 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1686 = _1681 - (floor((_1681 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1689 = ((34.0 * _1686) + 1.0) * _1686;
                float _1695 = (_1689 - (floor((_1689 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1663;
                float _1700 = _1695 - (floor((_1695 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1703 = ((34.0 * _1700) + 1.0) * _1700;
                float2 _1710 = _1535 + float2(1.0);
                float _1714 = floor((_1710.x * 10.0) + 0.5);
                float _1719 = _1714 - (floor((_1714 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1723 = floor((_1710.y * 10.0) + 0.5);
                float _1731 = ((34.0 * _1719) + 1.0) * _1719;
                float _1737 = (_1731 - (floor((_1731 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1723 - (floor((_1723 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1742 = _1737 - (floor((_1737 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1745 = ((34.0 * _1742) + 1.0) * _1742;
                float _1751 = (_1745 - (floor((_1745 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1719;
                float _1756 = _1751 - (floor((_1751 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1759 = ((34.0 * _1756) + 1.0) * _1756;
                float _1772 = ((mix(mix((_1352 - (floor((_1352 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_1408 - (floor((_1408 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1415), mix((_1466 - (floor((_1466 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_1522 - (floor((_1522 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1415), _1303.y) * 0.64999997615814208984375) + (mix(mix((_1589 - (floor((_1589 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_1645 - (floor((_1645 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1652), mix((_1703 - (floor((_1703 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_1759 - (floor((_1759 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1652), _1540.y) * 0.3499999940395355224609375)) - (Material.lookData[23].x * 0.579999983310699462890625);
                _1780 = mix(1.0, smoothstep(0.0, 1.0, fast::clamp((_1772 * 4.0) + 0.5, 0.0, 1.0)), fast::clamp(Material.lookData[23].x * 4.0, 0.0, 1.0));
            }
            else
            {
                _1780 = 1.0;
            }
            float _2269;
            if (Material.lookData[22].z > 0.0)
            {
                float2 _1788 = _719 * Material.lookData[22].w;
                float2 _1789 = floor(_1788);
                float2 _1790 = _1788 - _1789;
                float2 _1794 = (_1790 * _1790) * (float2(3.0) - (_1790 * 2.0));
)msl")
        + std::string(R"msl(                float _1798 = floor((_1789.x * 10.0) + 0.5);
                float _1803 = _1798 - (floor((_1798 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1807 = floor((_1789.y * 10.0) + 0.5);
                float _1815 = ((34.0 * _1803) + 1.0) * _1803;
                float _1821 = (_1815 - (floor((_1815 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1807 - (floor((_1807 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1826 = _1821 - (floor((_1821 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1829 = ((34.0 * _1826) + 1.0) * _1826;
                float _1835 = (_1829 - (floor((_1829 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1803;
                float _1840 = _1835 - (floor((_1835 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1843 = ((34.0 * _1840) + 1.0) * _1840;
                float2 _1850 = _1789 + float2(1.0, 0.0);
                float _1854 = floor((_1850.x * 10.0) + 0.5);
                float _1859 = _1854 - (floor((_1854 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1863 = floor((_1850.y * 10.0) + 0.5);
                float _1871 = ((34.0 * _1859) + 1.0) * _1859;
                float _1877 = (_1871 - (floor((_1871 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1863 - (floor((_1863 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1882 = _1877 - (floor((_1877 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1885 = ((34.0 * _1882) + 1.0) * _1882;
                float _1891 = (_1885 - (floor((_1885 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1859;
                float _1896 = _1891 - (floor((_1891 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1899 = ((34.0 * _1896) + 1.0) * _1896;
                float _1906 = _1794.x;
                float2 _1908 = _1789 + float2(0.0, 1.0);
                float _1912 = floor((_1908.x * 10.0) + 0.5);
                float _1917 = _1912 - (floor((_1912 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1921 = floor((_1908.y * 10.0) + 0.5);
                float _1929 = ((34.0 * _1917) + 1.0) * _1917;
                float _1935 = (_1929 - (floor((_1929 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1921 - (floor((_1921 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1940 = _1935 - (floor((_1935 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1943 = ((34.0 * _1940) + 1.0) * _1940;
                float _1949 = (_1943 - (floor((_1943 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1917;
                float _1954 = _1949 - (floor((_1949 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1957 = ((34.0 * _1954) + 1.0) * _1954;
                float2 _1964 = _1789 + float2(1.0);
                float _1968 = floor((_1964.x * 10.0) + 0.5);
                float _1973 = _1968 - (floor((_1968 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1977 = floor((_1964.y * 10.0) + 0.5);
                float _1985 = ((34.0 * _1973) + 1.0) * _1973;
                float _1991 = (_1985 - (floor((_1985 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1977 - (floor((_1977 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1996 = _1991 - (floor((_1991 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1999 = ((34.0 * _1996) + 1.0) * _1996;
                float _2005 = (_1999 - (floor((_1999 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1973;
                float _2010 = _2005 - (floor((_2005 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2013 = ((34.0 * _2010) + 1.0) * _2010;
                float2 _2025 = (_1788 * 2.2999999523162841796875) + float2(5.19999980926513671875, 1.2999999523162841796875);
                float2 _2026 = floor(_2025);
                float2 _2027 = _2025 - _2026;
                float2 _2031 = (_2027 * _2027) * (float2(3.0) - (_2027 * 2.0));
                float _2035 = floor((_2026.x * 10.0) + 0.5);
                float _2040 = _2035 - (floor((_2035 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2044 = floor((_2026.y * 10.0) + 0.5);
                float _2052 = ((34.0 * _2040) + 1.0) * _2040;
                float _2058 = (_2052 - (floor((_2052 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2044 - (floor((_2044 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2063 = _2058 - (floor((_2058 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2066 = ((34.0 * _2063) + 1.0) * _2063;
                float _2072 = (_2066 - (floor((_2066 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2040;
                float _2077 = _2072 - (floor((_2072 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2080 = ((34.0 * _2077) + 1.0) * _2077;
                float2 _2087 = _2026 + float2(1.0, 0.0);
                float _2091 = floor((_2087.x * 10.0) + 0.5);
                float _2096 = _2091 - (floor((_2091 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2100 = floor((_2087.y * 10.0) + 0.5);
                float _2108 = ((34.0 * _2096) + 1.0) * _2096;
                float _2114 = (_2108 - (floor((_2108 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2100 - (floor((_2100 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2119 = _2114 - (floor((_2114 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2122 = ((34.0 * _2119) + 1.0) * _2119;
                float _2128 = (_2122 - (floor((_2122 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2096;
                float _2133 = _2128 - (floor((_2128 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2136 = ((34.0 * _2133) + 1.0) * _2133;
                float _2143 = _2031.x;
                float2 _2145 = _2026 + float2(0.0, 1.0);
                float _2149 = floor((_2145.x * 10.0) + 0.5);
                float _2154 = _2149 - (floor((_2149 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2158 = floor((_2145.y * 10.0) + 0.5);
                float _2166 = ((34.0 * _2154) + 1.0) * _2154;
                float _2172 = (_2166 - (floor((_2166 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2158 - (floor((_2158 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2177 = _2172 - (floor((_2172 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2180 = ((34.0 * _2177) + 1.0) * _2177;
                float _2186 = (_2180 - (floor((_2180 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2154;
                float _2191 = _2186 - (floor((_2186 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2194 = ((34.0 * _2191) + 1.0) * _2191;
                float2 _2201 = _2026 + float2(1.0);
                float _2205 = floor((_2201.x * 10.0) + 0.5);
                float _2210 = _2205 - (floor((_2205 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2214 = floor((_2201.y * 10.0) + 0.5);
                float _2222 = ((34.0 * _2210) + 1.0) * _2210;
                float _2228 = (_2222 - (floor((_2222 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2214 - (floor((_2214 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2233 = _2228 - (floor((_2228 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2236 = ((34.0 * _2233) + 1.0) * _2233;
                float _2242 = (_2236 - (floor((_2236 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2210;
                float _2247 = _2242 - (floor((_2242 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2250 = ((34.0 * _2247) + 1.0) * _2247;
                float _2264 = ((mix(mix((_1843 - (floor((_1843 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_1899 - (floor((_1899 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1906), mix((_1957 - (floor((_1957 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_2013 - (floor((_2013 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1906), _1794.y) * 0.699999988079071044921875) + (mix(mix((_2080 - (floor((_2080 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_2136 - (floor((_2136 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _2143), mix((_2194 - (floor((_2194 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_2250 - (floor((_2250 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _2143), _2031.y) * 0.300000011920928955078125)) - 0.36000001430511474609375;
                _2269 = mix(_1288, Material.lookData[22].y, fast::clamp(_2264 * 3.599999904632568359375, 0.0, 1.0) * Material.lookData[22].z);
            }
            else
            {
                _2269 = _1288;
            }
            float _2283;
            if (Material.lookData[69].z > 0.5)
            {
                _2283 = mix(_2269, Material.lookData[22].y, lookImage_soft_texture.sample(lookSampler_soft_texture, _719).x);
            }
            else
            {
                _2283 = _2269;
            }
            bool _2289;
            if (_1198)
            {
                _2289 = Material.lookData[66].z > 0.0;
            }
            else
            {
                _2289 = false;
            }
            float _2721;
            if (_2289)
            {
                float4 _2304 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, _719);
                float2 _2310 = float2(1.0 - _719.x, _719.y);
                float4 _2312 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, _2310);
                float _2313 = _2304.x;
                float _2315 = precise::max(_2313, _2304.y);
                float _2318 = precise::min(0.02999999932944774627685546875 + (_2283 * 0.17499999701976776123046875), 0.100000001490116119384765625);
                float _2321 = _2283 * _2283;
                float _2324 = 1.0 / ((0.01200000010430812835693359375 + (_2283 * 0.1500000059604644775390625)) + (10.0 * _2321));
                float4 _2328;
                float4 _2331;
                _2328 = float4(0.001000000047497451305389404296875);
                _2331 = _2304 * 0.001000000047497451305389404296875;
                float4 _2329;
                float4 _2332;
                for (int _2333 = 0; _2333 < 40; _2328 = _2329, _2331 = _2332, _2333++)
                {
                    float _2338 = float(_2333);
                    float _2339 = _2338 + 0.5;
                    float _2341 = _2338 * 2.399960041046142578125;
                    float _2351 = _2318 * 0.0949999988079071044921875;
                    float4 _2355 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, (_719 + (float2(cos(_2341), sin(_2341)) * (sqrt(_2339 * 0.02500000037252902984619140625) * _2318))), gradient2d(float2(_2351, 0.0), float2(0.0, _2351)));
                    float4 _2357 = (_2355 - _2304) * _2324;
                    float4 _2361 = fast::clamp(float4(1.0) - ((_2357 * _2357) * 0.25), float4(0.0), float4(1.0));
                    bool _2368;
                    if (Material.lookData[66].w > 3.5)
                    {
                        _2368 = Material.lookData[66].w < 4.5;
                    }
)msl")
        + std::string(R"msl(                    else
                    {
                        _2368 = false;
                    }
                    float _2378;
                    if (_2368)
                    {
                        _2378 = _2355.w;
                    }
                    else
                    {
                        _2378 = precise::max(precise::max(_2355.x, _2355.y), _2355.z);
                    }
                    float4 _2385 = _2361 * (_2361 * (exp(_2339 * (-0.0500000007450580596923828125)) * fast::clamp(_2378 * 40.0, 0.0, 1.0)));
                    _2332 = _2331 + (_2355 * _2385);
                    _2329 = _2328 + _2385;
                }
                float4 _2388;
                float4 _2391;
                _2388 = float4(0.001000000047497451305389404296875);
                _2391 = _2312 * 0.001000000047497451305389404296875;
                float4 _2389;
                float4 _2392;
                for (int _2393 = 0; _2393 < 40; _2388 = _2389, _2391 = _2392, _2393++)
                {
                    float _2398 = float(_2393);
                    float _2399 = _2398 + 0.5;
                    float _2401 = _2398 * 2.399960041046142578125;
                    float _2411 = _2318 * 0.0949999988079071044921875;
                    float4 _2415 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, (_2310 + (float2(cos(_2401), sin(_2401)) * (sqrt(_2399 * 0.02500000037252902984619140625) * _2318))), gradient2d(float2(_2411, 0.0), float2(0.0, _2411)));
                    float4 _2417 = (_2415 - _2312) * _2324;
                    float4 _2421 = fast::clamp(float4(1.0) - ((_2417 * _2417) * 0.25), float4(0.0), float4(1.0));
                    bool _2428;
                    if (Material.lookData[66].w > 3.5)
                    {
                        _2428 = Material.lookData[66].w < 4.5;
                    }
                    else
                    {
                        _2428 = false;
                    }
                    float _2438;
                    if (_2428)
                    {
                        _2438 = _2415.w;
                    }
                    else
                    {
                        _2438 = precise::max(precise::max(_2415.x, _2415.y), _2415.z);
                    }
                    float4 _2445 = _2421 * (_2421 * (exp(_2399 * (-0.0500000007450580596923828125)) * fast::clamp(_2438 * 40.0, 0.0, 1.0)));
                    _2392 = _2391 + (_2415 * _2445);
                    _2389 = _2388 + _2445;
                }
                float4 _2450 = float4(0.006000000052154064178466796875 + (50.0 * (_2321 * _2283)));
                float4 _2453 = -_2450;
                float4 _2455 = _2304 + fast::clamp((_2331 / _2328) - _2304, _2453, _2450);
                float4 _2459 = _2312 + fast::clamp((_2391 / _2388) - _2312, _2453, _2450);
                float _2460 = dot(_582, Material.headUp.xyz);
                float _2461 = dot(_582, Material.headRight.xyz);
                float _2467 = fast::clamp(((_2461 / Material.lookData[67].w) * 0.5) + 0.5, 0.0, 1.0);
                float _2474;
                if (Material.lookData[67].y > 0.5)
                {
                    _2474 = 1.0 - _2467;
                }
                else
                {
                    _2474 = _2467;
                }
                float _2475 = _2455.x;
                float _2476 = _2455.y;
                float _2534;
                float _2535;
                float _2536;
                if (Material.lookData[66].w > 4.5)
                {
                    _2534 = precise::max(_2315, precise::max(_2312.x, _2312.y));
                    _2535 = (_2459.x + _2459.y) * 0.5;
                    _2536 = (_2475 + _2476) * 0.5;
                }
                else
                {
                    float _2521;
                    float _2522;
                    float _2523;
                    if (Material.lookData[66].w > 3.5)
                    {
                        _2521 = precise::max(_2304.w, _2312.w);
                        _2522 = _2459.w;
                        _2523 = _2455.w;
                    }
                    else
                    {
                        float _2513;
                        float _2514;
                        float _2515;
                        if (Material.lookData[66].w > 2.5)
                        {
                            float _2510 = fast::clamp((dot(_588 - Material.headCenter.xyz, Material.headRight.xyz) * 20.0) + 0.5, 0.0, 1.0);
                            _2513 = _2315;
                            _2514 = mix(_2476, _2475, _2510);
                            _2515 = mix(_2475, _2476, _2510);
                        }
                        else
                        {
                            bool _2495;
                            if (Material.lookData[66].w > 0.5)
                            {
                                _2495 = Material.lookData[66].w < 1.5;
                            }
                            else
                            {
                                _2495 = false;
                            }
                            float _2501;
                            float _2502;
                            if (_2495)
                            {
                                _2501 = precise::max(_2313, _2312.x);
                                _2502 = _2459.x;
                            }
                            else
                            {
                                _2501 = _2315;
                                _2502 = _2476;
                            }
                            _2513 = _2501;
                            _2514 = _2502;
                            _2515 = _2475;
                        }
                        _2521 = _2513;
                        _2522 = _2514;
                        _2523 = _2515;
                    }
                    _2534 = _2521;
                    _2535 = _2522;
                    _2536 = _2523;
                }
                bool _2539 = Material.lookData[67].x > 1.5;
                float _2557;
                if (_2539)
                {
                    _2557 = acos(fast::clamp((2.0 * _2536) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                }
                else
                {
                    float _2551;
                    if (Material.lookData[67].x > 0.5)
                    {
                        _2551 = acos(fast::clamp(1.0 - (2.0 * _2536), -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        _2551 = _2536;
                    }
                    _2557 = _2551;
                }
                float _2558 = _2557 * 40.0;
                float _2584;
                if (_2539)
                {
                    _2584 = acos(fast::clamp((2.0 * _2535) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                }
                else
                {
                    float _2578;
                    if (Material.lookData[67].x > 0.5)
                    {
                        _2578 = acos(fast::clamp(1.0 - (2.0 * _2535), -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        _2578 = _2535;
                    }
                    _2584 = _2578;
                }
                float _2585 = _2584 * 40.0;
                float3 _2596 = _582 - (Material.headUp.xyz * _2460);
                float _2597 = length(_2596);
                float _2610 = (mix((_2557 + (0.5 * fast::clamp(_2558 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _2558, 0.0, 1.0)), (_2584 + (0.5 * fast::clamp(_2585 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _2585, 0.0, 1.0)), _2474) - ((acos(fast::clamp(dot(_2596, Material.headFront.xyz) / precise::max(_2597, 9.9999997473787516355514526367188e-05), -1.0, 1.0)) * 0.3183098733425140380859375) * fast::clamp(_2597 * 20.0, 0.0, 1.0))) - Material.lookData[67].z;
                float _2707;
                if (Material.lookData[68].x > 0.0)
                {
                    bool _2620;
                    if (Material.lookData[66].w > 1.5)
                    {
                        _2620 = Material.lookData[66].w < 2.5;
                    }
                    else
                    {
                        _2620 = false;
                    }
                    float _2621 = float(_2620);
                    float _2627 = _2455.w;
                    float _2645;
                    if (_2539)
                    {
                        _2645 = acos(fast::clamp((2.0 * _2627) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        float _2639;
                        if (Material.lookData[67].x > 0.5)
                        {
                            _2639 = acos(fast::clamp(1.0 - (2.0 * _2627), -1.0, 1.0)) * 0.3183098733425140380859375;
                        }
                        else
                        {
                            _2639 = _2627;
                        }
                        _2645 = _2639;
                    }
                    float _2646 = _2645 * 40.0;
                    float _2655 = _2455.z;
                    float _2673;
                    if (_2539)
                    {
                        _2673 = acos(fast::clamp((2.0 * _2655) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        float _2667;
                        if (Material.lookData[67].x > 0.5)
                        {
                            _2667 = acos(fast::clamp(1.0 - (2.0 * _2655), -1.0, 1.0)) * 0.3183098733425140380859375;
                        }
                        else
                        {
                            _2667 = _2655;
                        }
                        _2673 = _2667;
                    }
                    float _2674 = _2673 * 40.0;
                    float3 _2685 = _582 - (Material.headRight.xyz * _2461);
                    float _2686 = length(_2685);
                    _2707 = mix(_2610, precise::min(_2610, (mix((_2645 + (0.5 * fast::clamp(_2646 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _2646, 0.0, 1.0)), (_2673 + (0.5 * fast::clamp(_2674 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _2674, 0.0, 1.0)), mix(1.0, fast::clamp(((_2460 / Material.lookData[67].w) * 0.5) + 0.5, 0.0, 1.0), _2621)) - ((acos(fast::clamp(dot(_2685, Material.headFront.xyz) / precise::max(_2686, 9.9999997473787516355514526367188e-05), -1.0, 1.0)) * 0.3183098733425140380859375) * fast::clamp(_2686 * 20.0, 0.0, 1.0))) - Material.lookData[67].z), (mix(fast::clamp(_2460, 0.0, 1.0), 1.0, _2621) * fast::clamp(1.0 - abs(_2461), 0.0, 1.0)) * Material.lookData[68].x);
                }
                else
                {
                    _2707 = _2610;
                }
                float _2718;
                if (Material.lookData[68].y > 0.5)
                {
                    _2718 = Material.lookData[66].z * fast::clamp(_2534 * 40.0, 0.0, 1.0);
                }
                else
                {
                    _2718 = Material.lookData[66].z;
                }
                _2721 = mix(_1195, 0.5 + _2707, _2718);
            }
            else
            {
                _2721 = _1195;
            }
            bool _2727;
            if (_722)
            {
                _2727 = Material.lookData[26].z > 0.0;
            }
            else
            {
                _2727 = false;
            }
            float4 _2746;
            float _2747;
            if (_2727)
            {
                float3 _2744 = _1192.xyz * mix(1.0, 0.5 + (0.5 * _730.z), Material.lookData[26].z * Material.lookData[26].w);
)msl")
        + std::string(R"msl(                _2746 = float4(_2744.x, _2744.y, _2744.z, _1192.w);
                _2747 = _2721 - (((1.0 - _730.z) * 0.60000002384185791015625) * Material.lookData[26].z);
            }
            else
            {
                _2746 = _1192;
                _2747 = _2721;
            }
            float _2754 = fast::clamp(((_2747 - Material.shade.x) / (_2283 + 0.001000000047497451305389404296875)) + 0.5, 0.0, 1.0);
            bool _2761 = Material.lookData[68].w > 0.5;
            float _2814;
            if (_2761)
            {
                uint2 _2766 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                uint _2767 = _2766.x;
                uint _2768 = _2766.y;
                float2 _2774 = float2(fast::clamp(_2747, 0.0, 1.0) * float(_2767), 0.5 * float(_2768)) - float2(0.5);
                float2 _2775 = floor(_2774);
                float2 _2776 = _2774 - _2775;
                int2 _2780 = int2(int(_2767), int(_2768)) - int2(1);
                int2 _2781 = int2(_2775);
                int2 _2782 = clamp(_2781, int2(0), _2780);
                int2 _2784 = clamp(_2781 + int2(1), int2(0), _2780);
                int _2785 = _2782.x;
                int _2792 = _2784.x;
                float _2798 = _2776.x;
                _2814 = mix(mix(lookImage_hint_texture.read(uint2(int3(_2785, _2782.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_2792, _2782.y, 0).xy), 0).x, _2798), mix(lookImage_hint_texture.read(uint2(int3(_2785, _2784.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_2792, _2784.y, 0).xy), 0).x, _2798), _2776.y);
            }
            else
            {
                _2814 = (_2754 * _2754) * (3.0 - (2.0 * _2754));
            }
            float _2852;
            if (Material.lookData[23].w > 0.0)
            {
                bool _2822 = Material.lookData[24].x > 0.5;
                float _2838;
                if (_2822)
                {
                    _2838 = (_2747 - Material.lookData[0].x) / Material.lookData[24].y;
                }
                else
                {
                    _2838 = (Material.lookData[0].x - _2747) / Material.lookData[24].y;
                }
                float _2839 = fast::clamp(_2838, 0.0, 1.0);
                float _2843 = (_2839 * _2839) * (3.0 - (2.0 * _2839));
                float _2851;
                if (_2822)
                {
                    _2851 = _2814 * mix(1.0, _2843, Material.lookData[23].w);
                }
                else
                {
                    _2851 = precise::max(_2814, _2843 * Material.lookData[23].w);
                }
                _2852 = _2851;
            }
            else
            {
                _2852 = _2814;
            }
            bool _2861;
            if (Material.lookData[69].y > 0.5)
            {
                _2861 = Material.lookData[24].z > 0.0;
            }
            else
            {
                _2861 = false;
            }
            float _2876;
            float _2877;
            if (_2861)
            {
                float _2871 = lookImage_paint_texture.sample(lookSampler_paint_texture, _719).x * Material.lookData[24].z;
                float _2872 = 1.0 - _2871;
                _2876 = (1.60000002384185791015625 * _2871) * _2872;
                _2877 = precise::min(_2852, _2872);
            }
            else
            {
                _2876 = 0.0;
                _2877 = _2852;
            }
            float4 _2884 = Material.lightMatrix * float4(_588, 1.0);
            float _2885 = _2884.w;
            float4 _2890 = _2884 / float4((abs(_2885) > 9.9999999747524270787835121154785e-07) ? _2885 : 1.0);
            float2 _2896 = float2(1.0 + _2890.x, 1.0 - _2890.y) * 0.5;
            float _2897 = _2890.z;
            float2 _2898 = dfdx(_2896);
            float2 _2899 = dfdy(_2896);
            float _2900 = dfdx(_2897);
            float _2901 = dfdy(_2897);
            float _2902 = _2898.x;
            float _2903 = _2899.y;
            float _2905 = _2898.y;
            float _2906 = _2899.x;
            float _2908 = (_2902 * _2903) - (_2905 * _2906);
            float2 _2923;
            if (abs(_2908) > 9.9999998245167004418121337039338e-15)
            {
                _2923 = float2((_2900 * _2903) - (_2905 * _2901), (_2902 * _2901) - (_2906 * _2900)) / float2(_2908);
            }
            else
            {
                _2923 = float2(0.0);
            }
            float2 _2938 = float2(dot(_588, Material.fakeU.xyz) + Material.fakeU.w, dot(_588, Material.fakeV.xyz) + Material.fakeV.w);
            float _2951 = (dot(_588, Material.fakeD.xyz) + Material.fakeD.w) - (Material.lookData[14].y * Material.fakeFront.w);
            float2 _2952 = dfdx(_2938);
            float2 _2953 = dfdy(_2938);
            float _2954 = dfdx(_2951);
            float _2955 = dfdy(_2951);
            float _2956 = _2952.x;
            float _2957 = _2953.y;
            float _2959 = _2952.y;
            float _2960 = _2953.x;
            float _2962 = (_2956 * _2957) - (_2959 * _2960);
            float2 _2977;
            if (abs(_2962) > 9.9999998245167004418121337039338e-15)
            {
                _2977 = float2((_2954 * _2957) - (_2959 * _2955), (_2956 * _2955) - (_2960 * _2954)) / float2(_2962);
            }
            else
            {
                _2977 = float2(0.0);
            }
            float2 _2979 = fast::clamp(_2977, float2(-4.0), float2(4.0)) * float2(0.000244140625);
            bool _2988;
            if (Material.shadowInfo.x > 0.5)
            {
                _2988 = Material.shadowInfo.y > 0.5;
            }
            else
            {
                _2988 = false;
            }
            bool _2994;
            if (_2988)
            {
                _2994 = Material.lookData[4].w > 0.0;
            }
            else
            {
                _2994 = false;
            }
            float _3303;
            float _3304;
            if (_2994)
            {
                float4 _3000 = _2884 / float4(_2885);
                float2 _3006 = float2(1.0 + _3000.x, 1.0 - _3000.y) * 0.5;
                bool _3009 = any(fast::clamp(_3006, float2(0.0), float2(1.0)) != _3006);
                bool _3011 = Material.shadowInfo.x > 1.5;
                float _3017;
                if (_3011)
                {
                    _3017 = 8000.0 * _3006.y;
                }
                else
                {
                    _3017 = 1500.0;
                }
                float _3203;
                if (Material.lookData[24].w > 0.0)
                {
                    float _3072;
                    float _3075;
                    _3072 = 0.0;
                    _3075 = 0.0;
                    for (int _3077 = 0; _3077 < 12; )
                    {
                        float2 _3090 = ((_3006 + (_428[_3077] * (0.006000000052154064178466796875 * Material.lookData[24].w))) * Material.shadowInfo.z) - float2(0.5);
                        float2 _3091 = floor(_3090);
                        float2 _3092 = _3090 - _3091;
                        int2 _3095 = int2(_3091);
                        int2 _3096 = int2(int(Material.shadowInfo.z) - 1);
                        int2 _3097 = clamp(_3095, int2(0), _3096);
                        int2 _3099 = clamp(_3095 + int2(1), int2(0), _3096);
                        int _3100 = _3097.x;
                        int _3107 = _3099.x;
                        float _3113 = _3092.x;
                        float _3129 = _3000.z - mix(mix(shadowMap.read(uint2(int3(_3100, _3097.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3107, _3097.y, 0).xy), 0).x, _3113), mix(shadowMap.read(uint2(int3(_3100, _3099.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3107, _3099.y, 0).xy), 0).x, _3113), _3092.y);
                        float _3132 = float((_3129 * _3017) > 0.300000011920928955078125);
                        _3072 += _3132;
                        _3075 += (_3129 * _3132);
                        _3077++;
                        continue;
                    }
                    float _3140 = ((fast::clamp((_3075 / precise::max(_3072, 1.0)) * 120.0, 0.0, 1.0) * 0.006000000052154064178466796875) * Material.lookData[24].w) + 0.00025000001187436282634735107421875;
                    float _3142;
                    _3142 = 0.0;
                    for (int _3145 = 0; _3145 < 12; )
                    {
                        float2 _3157 = ((_3006 + (_428[_3145] * _3140)) * Material.shadowInfo.z) - float2(0.5);
                        float2 _3158 = floor(_3157);
                        float2 _3159 = _3157 - _3158;
                        int2 _3162 = int2(_3158);
                        int2 _3163 = int2(int(Material.shadowInfo.z) - 1);
                        int2 _3164 = clamp(_3162, int2(0), _3163);
                        int2 _3166 = clamp(_3162 + int2(1), int2(0), _3163);
                        int _3167 = _3164.x;
                        int _3174 = _3166.x;
                        float _3180 = _3159.x;
                        _3142 += ((1.0 - fast::clamp((precise::max(_3000.z - mix(mix(shadowMap.read(uint2(int3(_3167, _3164.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3174, _3164.y, 0).xy), 0).x, _3180), mix(shadowMap.read(uint2(int3(_3167, _3166.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3174, _3166.y, 0).xy), 0).x, _3180), _3159.y), 0.0) * _3017) - 0.300000011920928955078125, 0.0, 1.0)) * 0.083333335816860198974609375);
                        _3145++;
                        continue;
                    }
                    _3203 = _3142;
                }
                else
                {
                    float2 _3026 = (_3006 * Material.shadowInfo.z) - float2(0.5);
                    float2 _3027 = floor(_3026);
                    float2 _3028 = _3026 - _3027;
                    int2 _3031 = int2(_3027);
                    int2 _3032 = int2(int(Material.shadowInfo.z) - 1);
                    int2 _3033 = clamp(_3031, int2(0), _3032);
                    int2 _3035 = clamp(_3031 + int2(1), int2(0), _3032);
                    int _3036 = _3033.x;
                    int _3043 = _3035.x;
                    float _3049 = _3028.x;
                    _3203 = 1.0 - fast::clamp((precise::max(_3000.z - mix(mix(shadowMap.read(uint2(int3(_3036, _3033.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3043, _3033.y, 0).xy), 0).x, _3049), mix(shadowMap.read(uint2(int3(_3036, _3035.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3043, _3035.y, 0).xy), 0).x, _3049), _3028.y), 0.0) * _3017) - 0.300000011920928955078125, 0.0, 1.0);
                }
                bool _3204 = false;
                bool _3205 = true;
                float _3302;
                if (Material.sss.x > 0.0)
                {
                    float _3225 = ((0.0199999995529651641845703125 * Material.sss.y) * (1.0 + (14.0 * Material.sss.w))) + (0.0030000000260770320892333984375 * Material.lookData[24].w);
                    float _3301;
                    do
                    {
                        if (_3009)
                        {
                            _3301 = 1.0;
                            break;
                        }
                        float _3235;
                        if (_3011)
                        {
                            _3235 = 8000.0 * _3006.y;
                        }
                        else
                        {
                            _3235 = 1500.0;
                        }
                        float _3237;
                        _3237 = 0.0;
                        for (int _3240 = 0; _3240 < 24; )
                        {
                            float2 _3246 = _429[_3240] * _3225;
                            float2 _3255 = ((_3006 + _3246) * Material.shadowInfo.z) - float2(0.5);
                            float2 _3256 = floor(_3255);
)msl")
        + std::string(R"msl(                            float2 _3257 = _3255 - _3256;
                            int2 _3260 = int2(_3256);
                            int2 _3261 = int2(int(Material.shadowInfo.z) - 1);
                            int2 _3262 = clamp(_3260, int2(0), _3261);
                            int2 _3264 = clamp(_3260 + int2(1), int2(0), _3261);
                            int _3265 = _3262.x;
                            int _3272 = _3264.x;
                            float _3278 = _3257.x;
                            _3237 += (1.0 - fast::clamp((precise::max((_3000.z + fast::clamp(dot(_3246, _2923), -0.0040000001899898052215576171875, 0.0040000001899898052215576171875)) - mix(mix(shadowMap.read(uint2(int3(_3265, _3262.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3272, _3262.y, 0).xy), 0).x, _3278), mix(shadowMap.read(uint2(int3(_3265, _3264.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3272, _3264.y, 0).xy), 0).x, _3278), _3257.y), 0.0) * _3235) - 0.300000011920928955078125, 0.0, 1.0));
                            _3240++;
                            continue;
                        }
                        _3301 = _3237 * 0.0416666679084300994873046875;
                        break;
                    } while(false);
                    _3302 = _3301;
                }
                else
                {
                    _3302 = 1.0;
                }
                _3303 = _3302;
                _3304 = mix(1.0, (!_3009) ? _3203 : 1.0, Material.lookData[4].w);
            }
            else
            {
                _3303 = 1.0;
                _3304 = 1.0;
            }
            float _3305 = precise::min(_2877, _3304);
            bool _3314;
            if (Material.through.w > 0.5)
            {
                _3314 = Material.lookData[13].y > 0.0;
            }
            else
            {
                _3314 = false;
            }
            float _3548;
            float _3549;
            float _3550;
            float _3551;
            if (_3314)
            {
                float2 _3330 = _2938 * 4096.0;
                float _3333 = Material.lookData[14].x * 48.0;
                uint2 _3335 = uint2(fakeMap.get_width(), fakeMap.get_height());
                int2 _3342 = int2(int(_3335.x) - 1, int(_3335.y) - 1);
                float2 _3343 = _3330 - float2(0.5);
                float2 _3344 = floor(_3343);
                float2 _3345 = _3343 - _3344;
                int2 _3346 = int2(_3344);
                int2 _3347 = clamp(_3346, int2(0), _3342);
                int2 _3349 = clamp(_3346 + int2(1), int2(0), _3342);
                int _3350 = _3347.x;
                int _3359 = _3349.x;
                float _3382 = _3345.x;
                float _3388;
                _3388 = mix(mix(float(fakeMap.read(uint2(int3(_3350, _3347.y, 0).xy), 0).x < _2951), float(fakeMap.read(uint2(int3(_3359, _3347.y, 0).xy), 0).x < _2951), _3382), mix(float(fakeMap.read(uint2(int3(_3350, _3349.y, 0).xy), 0).x < _2951), float(fakeMap.read(uint2(int3(_3359, _3349.y, 0).xy), 0).x < _2951), _3382), _3345.y);
                for (int _3391 = 0; _3391 < 12; )
                {
                    float2 _3397 = _428[_3391] * _3333;
                    float _3400 = _2951 + dot(_3397, _2979);
                    uint2 _3402 = uint2(fakeMap.get_width(), fakeMap.get_height());
                    int2 _3409 = int2(int(_3402.x) - 1, int(_3402.y) - 1);
                    float2 _3410 = (_3330 + _3397) - float2(0.5);
                    float2 _3411 = floor(_3410);
                    float2 _3412 = _3410 - _3411;
                    int2 _3413 = int2(_3411);
                    int2 _3414 = clamp(_3413, int2(0), _3409);
                    int2 _3416 = clamp(_3413 + int2(1), int2(0), _3409);
                    int _3417 = _3414.x;
                    int _3426 = _3416.x;
                    float _3449 = _3412.x;
                    _3388 += mix(mix(float(fakeMap.read(uint2(int3(_3417, _3414.y, 0).xy), 0).x < _3400), float(fakeMap.read(uint2(int3(_3426, _3414.y, 0).xy), 0).x < _3400), _3449), mix(float(fakeMap.read(uint2(int3(_3417, _3416.y, 0).xy), 0).x < _3400), float(fakeMap.read(uint2(int3(_3426, _3416.y, 0).xy), 0).x < _3400), _3449), _3412.y);
                    _3391++;
                    continue;
                }
                float _3454 = _3388 * 0.076923079788684844970703125;
                float _3458 = Material.lookData[13].y * (any(fast::clamp(_2938, float2(0.0), float2(1.0)) != _2938) ? 0.0 : smoothstep(mix(-0.100000001490116119384765625, 0.449999988079071044921875, Material.lookData[15].x), mix(0.20000000298023223876953125, 0.800000011920928955078125, Material.lookData[15].x), dot(_583, Material.fakeFront.xyz)));
                float _3544;
                if (Material.sss.x > 0.0)
                {
                    float _3474 = ((Material.lookData[14].x * 24.0) + ((Material.sss.y * 120.0) * (1.0 + (14.0 * Material.sss.w)))) * 2.0;
                    float _3476;
                    _3476 = 0.0;
                    for (int _3479 = 0; _3479 < 24; )
                    {
                        float2 _3485 = _429[_3479] * _3474;
                        float _3488 = _2951 + dot(_3485, _2979);
                        uint2 _3490 = uint2(fakeMap.get_width(), fakeMap.get_height());
                        int2 _3497 = int2(int(_3490.x) - 1, int(_3490.y) - 1);
                        float2 _3498 = (_3330 + _3485) - float2(0.5);
                        float2 _3499 = floor(_3498);
                        float2 _3500 = _3498 - _3499;
                        int2 _3501 = int2(_3499);
                        int2 _3502 = clamp(_3501, int2(0), _3497);
                        int2 _3504 = clamp(_3501 + int2(1), int2(0), _3497);
                        int _3505 = _3502.x;
                        int _3514 = _3504.x;
                        float _3537 = _3500.x;
                        _3476 += mix(mix(float(fakeMap.read(uint2(int3(_3505, _3502.y, 0).xy), 0).x < _3488), float(fakeMap.read(uint2(int3(_3514, _3502.y, 0).xy), 0).x < _3488), _3537), mix(float(fakeMap.read(uint2(int3(_3505, _3504.y, 0).xy), 0).x < _3488), float(fakeMap.read(uint2(int3(_3514, _3504.y, 0).xy), 0).x < _3488), _3537), _3500.y);
                        _3479++;
                        continue;
                    }
                    _3544 = 1.0 - (_3476 * 0.0416666679084300994873046875);
                }
                else
                {
                    _3544 = 1.0;
                }
                _3548 = 1.0 - _3454;
                _3549 = _3458;
                _3550 = _3544;
                _3551 = precise::min(_3305, 1.0 - (_3454 * _3458));
            }
            else
            {
                _3548 = 1.0;
                _3549 = 0.0;
                _3550 = 1.0;
                _3551 = _3305;
            }
            float3 _3565 = mix(Material.shadowColor.xyz, Material.shadowColor.xyz * _2746.xyz, float3(Material.shade.w)) * mix(float3(1.0), _483, float3(Material.shadowColor.w));
            float3 _3568 = float3(Material.shade.z);
            float3 _3585;
            if (Material.lookData[69].x > 0.5)
            {
                _3585 = mix(_2746.xyz, (lookImage_shadow_texture.sample(lookSampler_shadow_texture, _719).xyz * Material.color.xyz) * _3565, _3568);
            }
            else
            {
                _3585 = _2746.xyz * mix(float3(1.0), _3565, _3568);
            }
            float3 _3609;
            if (Material.lookData[15].z > 0.0)
            {
                float _3595 = Material.lookData[16].x * 0.5;
                _3609 = _3585 * mix(float3(1.0), mix(Material.lookData[17].xyz, float3(1.0), float3(smoothstep((Material.lookData[15].w - _3595) - 0.0005000000237487256526947021484375, (Material.lookData[15].w + _3595) + 0.0005000000237487256526947021484375, _2747))), float3(Material.lookData[15].z));
            }
            else
            {
                _3609 = _3585;
            }
            bool _3618;
            if ((isunordered(Material.lookData[18].x, 0.0) || Material.lookData[18].x == 0.0))
            {
                _3618 = Material.lookData[18].y != 1.0;
            }
            else
            {
                _3618 = true;
            }
            float3 _3640;
            if (_3618)
            {
                float _3623 = Material.lookData[18].x * 6.283185482025146484375;
                float _3624 = cos(_3623);
                float3 _3634 = ((_3609 * _3624) + (cross(float3(0.57735002040863037109375), _3609) * sin(_3623))) + (float3(0.57735002040863037109375) * (dot(float3(0.57735002040863037109375), _3609) * (1.0 - _3624)));
                _3640 = fast::clamp(mix(float3(dot(_3634, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625))), _3634, float3(Material.lookData[18].y)), float3(0.0), float3(1.0));
            }
            else
            {
                _3640 = _3609;
            }
            float3 _3665;
            if (Material.lookData[18].z > 0.0)
            {
                _3665 = mix(_3640, _2746.xyz, (Material.lookData[19].xyz * fast::clamp(((_2747 * _3304) - ((Material.lookData[0].x - (_2283 * 0.5)) - Material.lookData[20].x)) / ((_2283 + Material.lookData[20].x) + 0.001000000047497451305389404296875), 0.0, 1.0)) * Material.lookData[18].z);
            }
            else
            {
                _3665 = _3640;
            }
            float3 _3667 = mix(_3665, _2746.xyz, float3(_3551));
            bool _3676;
            if (Material.lookData[69].w > 0.5)
            {
                _3676 = Material.lookData[22].x > 0.0;
            }
            else
            {
                _3676 = false;
            }
            float3 _3696;
            if (_3676)
            {
                float _3679 = fast::clamp(_2747, 0.0, 1.0);
                _3696 = mix(_3667, _2746.xyz * lookImage_ramp_texture.sample(lookSampler_ramp_texture, float2(precise::min(_3679, 0.0199999995529651641845703125 + (0.959999978542327880859375 * precise::max(_3304, _3679 * 0.4000000059604644775390625))), 0.5)).xyz, float3(Material.lookData[22].x));
            }
            else
            {
                _3696 = _3667;
            }
            float3 _3718;
            if (Material.lookData[20].y > 0.0)
            {
                _3718 = _3696 + ((_2746.xyz * Material.lookData[21].xyz) * ((((0.3499999940395355224609375 + (0.64999997615814208984375 * fast::clamp(0.5 - (0.5 * _913.y), 0.0, 1.0))) * (1.0 - _3551)) * Material.lookData[20].y) * 0.60000002384185791015625));
            }
            else
            {
                _3718 = _3696;
            }
            float3 _3735;
            if (Material.lookData[46].y > 0.0)
            {
                _3735 = mix(_3718, _2746.xyz * Material.lookData[47].xyz, float3((fast::clamp(-_1193, 0.0, 1.0) * Material.lookData[46].y) * _730.w));
            }
            else
            {
                _3735 = _3718;
            }
            float3 _4192;
            if (Material.sss.x > 0.0)
            {
                float _3746 = 1.0 + (14.0 * Material.sss.w);
                float _3747 = Material.sss.y * _3746;
                float _4068;
                float _4069;
                float _4070;
                float _4071;
                if (_2761)
                {
                    uint2 _3751 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3753 = _3751.y;
                    float2 _3757 = float2(0.0, 0.5 * float(_3753)) - float2(0.5);
                    float2 _3758 = floor(_3757);
                    float2 _3759 = _3757 - _3758;
                    int2 _3763 = int2(int(_3751.x), int(_3753)) - int2(1);
                    int2 _3764 = int2(_3758);
                    int2 _3765 = clamp(_3764, int2(0), _3763);
                    int2 _3767 = clamp(_3764 + int2(1), int2(0), _3763);
)msl")
        + std::string(R"msl(                    int _3768 = _3765.x;
                    int _3775 = _3767.x;
                    float _3781 = _3759.x;
                    float _3796 = mix(mix(lookImage_hint_texture.read(uint2(int3(_3768, _3765.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3775, _3765.y, 0).xy), 0).x, _3781), mix(lookImage_hint_texture.read(uint2(int3(_3768, _3767.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3775, _3767.y, 0).xy), 0).x, _3781), _3759.y);
                    uint2 _3798 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3799 = _3798.x;
                    uint _3800 = _3798.y;
                    float2 _3805 = float2(float(_3799), 0.5 * float(_3800)) - float2(0.5);
                    float2 _3806 = floor(_3805);
                    float2 _3807 = _3805 - _3806;
                    int2 _3811 = int2(int(_3799), int(_3800)) - int2(1);
                    int2 _3812 = int2(_3806);
                    int2 _3813 = clamp(_3812, int2(0), _3811);
                    int2 _3815 = clamp(_3812 + int2(1), int2(0), _3811);
                    int _3816 = _3813.x;
                    int _3823 = _3815.x;
                    float _3829 = _3807.x;
                    float _3844 = mix(mix(lookImage_hint_texture.read(uint2(int3(_3816, _3813.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3823, _3813.y, 0).xy), 0).x, _3829), mix(lookImage_hint_texture.read(uint2(int3(_3816, _3815.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3823, _3815.y, 0).xy), 0).x, _3829), _3807.y);
                    float _3845 = _3844 - _3796;
                    float _3850;
                    _3850 = 0.0;
                    float _3847 = 0.5;
                    int _3852 = 0;
                    for (; _3852 < 9; )
                    {
                        uint2 _3858 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                        uint _3859 = _3858.x;
                        uint _3860 = _3858.y;
                        float2 _3866 = float2((_3850 + _3847) * float(_3859), 0.5 * float(_3860)) - float2(0.5);
                        float2 _3867 = floor(_3866);
                        float2 _3868 = _3866 - _3867;
                        int2 _3872 = int2(int(_3859), int(_3860)) - int2(1);
                        int2 _3873 = int2(_3867);
                        int2 _3874 = clamp(_3873, int2(0), _3872);
                        int2 _3876 = clamp(_3873 + int2(1), int2(0), _3872);
                        int _3877 = _3874.x;
                        int _3884 = _3876.x;
                        float _3890 = _3868.x;
                        float _3909 = (mix(mix(lookImage_hint_texture.read(uint2(int3(_3877, _3874.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3884, _3874.y, 0).xy), 0).x, _3890), mix(lookImage_hint_texture.read(uint2(int3(_3877, _3876.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3884, _3876.y, 0).xy), 0).x, _3890), _3868.y) < (_3796 + (_3845 * 0.550000011920928955078125))) ? _3847 : 0.0;
                        _3847 *= 0.5;
                        _3850 += _3909;
                        _3852++;
                        continue;
                    }
                    uint2 _3912 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3913 = _3912.x;
                    uint _3914 = _3912.y;
                    float2 _3920 = float2((_3850 + 0.02999999932944774627685546875) * float(_3913), 0.5 * float(_3914)) - float2(0.5);
                    float2 _3921 = floor(_3920);
                    float2 _3922 = _3920 - _3921;
                    int2 _3926 = int2(int(_3913), int(_3914)) - int2(1);
                    int2 _3927 = int2(_3921);
                    int2 _3928 = clamp(_3927, int2(0), _3926);
                    int2 _3930 = clamp(_3927 + int2(1), int2(0), _3926);
                    int _3931 = _3928.x;
                    int _3938 = _3930.x;
                    float _3944 = _3922.x;
                    uint2 _3962 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3963 = _3962.x;
                    uint _3964 = _3962.y;
                    float2 _3970 = float2((_3850 - 0.02999999932944774627685546875) * float(_3963), 0.5 * float(_3964)) - float2(0.5);
                    float2 _3971 = floor(_3970);
                    float2 _3972 = _3970 - _3971;
                    int2 _3976 = int2(int(_3963), int(_3964)) - int2(1);
                    int2 _3977 = int2(_3971);
                    int2 _3978 = clamp(_3977, int2(0), _3976);
                    int2 _3980 = clamp(_3977 + int2(1), int2(0), _3976);
                    int _3981 = _3978.x;
                    int _3988 = _3980.x;
                    float _3994 = _3972.x;
                    float _4015 = fast::clamp(((0.0900000035762786865234375 * _3845) / precise::max(mix(mix(lookImage_hint_texture.read(uint2(int3(_3931, _3928.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3938, _3928.y, 0).xy), 0).x, _3944), mix(lookImage_hint_texture.read(uint2(int3(_3931, _3930.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3938, _3930.y, 0).xy), 0).x, _3944), _3922.y) - mix(mix(lookImage_hint_texture.read(uint2(int3(_3981, _3978.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3988, _3978.y, 0).xy), 0).x, _3994), mix(lookImage_hint_texture.read(uint2(int3(_3981, _3980.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3988, _3980.y, 0).xy), 0).x, _3994), _3972.y), 0.001000000047497451305389404296875)) - 0.070000000298023223876953125, 0.0199999995529651641845703125, 1.0);
                    uint2 _4020 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _4021 = _4020.x;
                    uint _4022 = _4020.y;
                    float2 _4028 = float2(precise::max(_3850 - (_4015 * 0.5), 0.0) * float(_4021), 0.5 * float(_4022)) - float2(0.5);
                    float2 _4029 = floor(_4028);
                    float2 _4030 = _4028 - _4029;
                    int2 _4034 = int2(int(_4021), int(_4022)) - int2(1);
                    int2 _4035 = int2(_4029);
                    int2 _4036 = clamp(_4035, int2(0), _4034);
                    int2 _4038 = clamp(_4035 + int2(1), int2(0), _4034);
                    int _4039 = _4036.x;
                    int _4046 = _4038.x;
                    float _4052 = _4030.x;
                    _4068 = _3844;
                    _4069 = mix(mix(lookImage_hint_texture.read(uint2(int3(_4039, _4036.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_4046, _4036.y, 0).xy), 0).x, _4052), mix(lookImage_hint_texture.read(uint2(int3(_4039, _4038.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_4046, _4038.y, 0).xy), 0).x, _4052), _4030.y);
                    _4070 = _3850;
                    _4071 = _4015;
                }
                else
                {
                    _4068 = 1.0;
                    _4069 = 0.0;
                    _4070 = Material.shade.x;
                    _4071 = _2283;
                }
                float _4073 = precise::max(_4071 - 0.02999999932944774627685546875, 0.0);
                float _4074 = _3747 + _4073;
                float _4076 = fast::clamp(0.07999999821186065673828125 / _4074, 0.0, 1.0);
                float _4078 = mix(1.0, _1780, _4076 * _4076);
                float _4108 = ((0.89999997615814208984375 * powr(1.0 - Material.sss.w, 4.0)) / _3746) * (_3747 / _4074);
                float _4109 = precise::max(_2814, _2877);
                float _4114 = fast::clamp((_4109 - _4069) / precise::max(_4068 - _4069, 0.0500000007450580596923828125), 0.0, 1.0);
                float _4117 = fast::clamp(1.5 - (1.5 * _4114), 0.0, 1.0);
                float _4121 = _4117 * (_4117 * (3.0 - (2.0 * _4117)));
                float3 _4141 = float3(1.0) - fast::clamp((float3(fast::clamp(((_4070 - _2747) + ((_4071 - _4073) * 0.5)) / ((precise::min(_3747, precise::max(_4070, 0.0500000007450580596923828125)) * mix(0.3499999940395355224609375, 1.0, _4078)) + (_4073 * 0.5)), 0.0, 1.0), fast::clamp(1.0 - (2.0 * _3303), 0.0, 1.0) * step(0.001000000047497451305389404296875, Material.lookData[4].w), fast::clamp(1.0 - (2.0 * _3550), 0.0, 1.0) * step(0.001000000047497451305389404296875, _3549)) - float3(_4108)) / float3(1.0 - _4108), float3(0.0), float3(1.0));
                float3 _4150 = mix(_4141 * sqrt(_4141), (_4141 * _4141) * (float3(3.0) - (_4141 * 2.0)), float3(_4073 / _4074));
                float3 _4174 = float3(dot(_2746.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)));
                _4192 = mix(_3735, mix(precise::max(_3735 - ((_2746.xyz - _3665) * (precise::max(precise::min(_3551, _4109) - _4069, 0.0) * _4121)), precise::min(_3735, _3665)), mix(_2746.xyz * Material.sssColor.xyz, fast::clamp(_4174 + ((_2746.xyz - _4174) * 2.2000000476837158203125), float3(0.0), float3(1.0)), float3(Material.sss.z)), float3(precise::max(precise::min(precise::max(_4150.x, smoothstep(0.0, 1.0, fast::clamp(3.0 * _4114, 0.0, 1.0))), precise::min(_4150.y, _4150.z)) * precise::max(precise::max(_4121, precise::min(Material.lookData[4].w, (1.0 + Material.lookData[24].w) * (1.0 - _3304))), _3549 * fast::clamp(2.0 - (2.0 * _3548), 0.0, 1.0)), _2876 * (1.0 - _3551)))), float3(Material.sss.x * _4078));
            }
            else
            {
                _4192 = _3735;
            }
            float3 _4202 = fast::normalize(_582 + _584);
            float _4203 = dot(_913, _4202);
            float _4211 = powr(precise::max(_4203, 0.0), precise::max(Material.specular.w * Material.shine.y, 0.00999999977648258209228515625));
            float3 _4223 = (_4192 + (_2746.xyz * (((Material.extra.y * _915) * _915) * (1.0 - _3551)))) + (Material.specular.xyz * (mix(_4211, smoothstep(0.449999988079071044921875, 0.550000011920928955078125, _4211), Material.shine.z) * Material.shine.x));
            float3 _4253;
            if (Material.lookData[44].x > 0.0)
            {
                _4253 = _4223 + ((((_2746.xyz * 0.60000002384185791015625) + float3(0.4000000059604644775390625)) * Material.lookData[45].xyz) * (((powr(fast::clamp(dot(_584, fast::normalize((_913 * 0.3499999940395355224609375) - _582)), 0.0, 1.0) + 9.9999997473787516355514526367188e-05, Material.lookData[46].x) * Material.lookData[44].x) * _730.w) * (0.119999997317790985107421875 + (0.87999999523162841796875 * (1.0 - _915)))));
            }
            else
            {
                _4253 = _4223;
            }
            bool _4256 = Material.lookData[27].x > 0.0;
            bool _4262;
            if (_4256)
            {
                _4262 = Material.lookData[71].w < 0.5;
            }
            else
            {
                _4262 = false;
            }
            bool _4268;
            if (_4262)
            {
                _4268 = Material.lookData[71].z < 0.5;
            }
            else
            {
                _4268 = false;
            }
            float3 _4318;
            if (_4268)
            {
                float _4274 = Material.lookData[27].y * _730.y;
                float _4277 = fast::clamp(_4203, 0.0, 1.0);
                float _4279 = fast::clamp(dot(_582, _4202), 0.0, 1.0);
                float _4280 = Material.lookData[27].z * Material.lookData[27].z;
                float _4282 = _4280 * _4280;
                float _4285 = ((_4277 * _4277) * (_4282 - 1.0)) + 1.00010001659393310546875;
                float _4300 = (precise::min(_4282 / (((_4285 * _4285) * precise::max(0.100000001490116119384765625, _4279 * _4279)) * ((_4280 * 4.0) + 2.0)), 24.0) * fast::clamp(_1193 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3304));
)msl")
        + std::string(R"msl(                _4318 = (_4253 * (1.0 - ((_4274 * 0.550000011920928955078125) * fast::clamp(Material.lookData[27].x, 0.0, 1.0)))) + (mix(float3(0.2199999988079071044921875), _2746.xyz, float3(_4274)) * ((mix(_4300, smoothstep(0.699999988079071044921875, 0.949999988079071044921875, _4300) * 1.60000002384185791015625, Material.lookData[28].z) * Material.lookData[27].x) * _730.x));
            }
            else
            {
                _4318 = _4253;
            }
            bool _4324;
            if (_4256)
            {
                _4324 = Material.lookData[71].w < 0.5;
            }
            else
            {
                _4324 = false;
            }
            bool _4330;
            if (_4324)
            {
                _4330 = Material.lookData[71].z > 0.5;
            }
            else
            {
                _4330 = false;
            }
            float3 _4414;
            if (_4330)
            {
                float _4336 = Material.lookData[27].y * _730.y;
                float4 _4340 = lookImage_rough_texture.sample(lookSampler_rough_texture, _719);
                float _4365;
                if (Material.lookData[28].x > 2.5)
                {
                    _4365 = _4340.w;
                }
                else
                {
                    float _4363;
                    if (Material.lookData[28].x > 1.5)
                    {
                        _4363 = _4340.z;
                    }
                    else
                    {
                        float _4361;
                        if (Material.lookData[28].x > 0.5)
                        {
                            _4361 = _4340.y;
                        }
                        else
                        {
                            _4361 = _4340.x;
                        }
                        _4363 = _4361;
                    }
                    _4365 = _4363;
                }
                float _4370;
                if (Material.lookData[28].y > 0.5)
                {
                    _4370 = 1.0 - _4365;
                }
                else
                {
                    _4370 = _4365;
                }
                float _4372 = fast::clamp(_4370 * Material.lookData[27].z, 0.0500000007450580596923828125, 1.0);
                float _4373 = fast::clamp(_4203, 0.0, 1.0);
                float _4375 = fast::clamp(dot(_582, _4202), 0.0, 1.0);
                float _4376 = _4372 * _4372;
                float _4378 = _4376 * _4376;
                float _4381 = ((_4373 * _4373) * (_4378 - 1.0)) + 1.00010001659393310546875;
                float _4396 = (precise::min(_4378 / (((_4381 * _4381) * precise::max(0.100000001490116119384765625, _4375 * _4375)) * ((_4376 * 4.0) + 2.0)), 24.0) * fast::clamp(_1193 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3304));
                _4414 = (_4318 * (1.0 - ((_4336 * 0.550000011920928955078125) * fast::clamp(Material.lookData[27].x, 0.0, 1.0)))) + (mix(float3(0.2199999988079071044921875), _2746.xyz, float3(_4336)) * ((mix(_4396, smoothstep(0.699999988079071044921875, 0.949999988079071044921875, _4396) * 1.60000002384185791015625, Material.lookData[28].z) * Material.lookData[27].x) * _730.x));
            }
            else
            {
                _4414 = _4318;
            }
            bool _4420;
            if (_4256)
            {
                _4420 = Material.lookData[71].w > 0.5;
            }
            else
            {
                _4420 = false;
            }
            bool _4426;
            if (_4420)
            {
                _4426 = Material.lookData[71].z < 0.5;
            }
            else
            {
                _4426 = false;
            }
            float3 _4502;
            if (_4426)
            {
                float4 _4436 = lookImage_metal_texture.sample(lookSampler_metal_texture, _719);
                float _4457;
                if (Material.lookData[27].w > 2.5)
                {
                    _4457 = _4436.w;
                }
                else
                {
                    float _4455;
                    if (Material.lookData[27].w > 1.5)
                    {
                        _4455 = _4436.z;
                    }
                    else
                    {
                        float _4453;
                        if (Material.lookData[27].w > 0.5)
                        {
                            _4453 = _4436.y;
                        }
                        else
                        {
                            _4453 = _4436.x;
                        }
                        _4455 = _4453;
                    }
                    _4457 = _4455;
                }
                float _4458 = (Material.lookData[27].y * _730.y) * _4457;
                float _4461 = fast::clamp(_4203, 0.0, 1.0);
                float _4463 = fast::clamp(dot(_582, _4202), 0.0, 1.0);
                float _4464 = Material.lookData[27].z * Material.lookData[27].z;
                float _4466 = _4464 * _4464;
                float _4469 = ((_4461 * _4461) * (_4466 - 1.0)) + 1.00010001659393310546875;
                float _4484 = (precise::min(_4466 / (((_4469 * _4469) * precise::max(0.100000001490116119384765625, _4463 * _4463)) * ((_4464 * 4.0) + 2.0)), 24.0) * fast::clamp(_1193 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3304));
                _4502 = (_4414 * (1.0 - ((_4458 * 0.550000011920928955078125) * fast::clamp(Material.lookData[27].x, 0.0, 1.0)))) + (mix(float3(0.2199999988079071044921875), _2746.xyz, float3(_4458)) * ((mix(_4484, smoothstep(0.699999988079071044921875, 0.949999988079071044921875, _4484) * 1.60000002384185791015625, Material.lookData[28].z) * Material.lookData[27].x) * _730.x));
            }
            else
            {
                _4502 = _4414;
            }
            bool _4508;
            if (_4256)
            {
                _4508 = Material.lookData[71].w > 0.5;
            }
            else
            {
                _4508 = false;
            }
            bool _4514;
            if (_4508)
            {
                _4514 = Material.lookData[71].z > 0.5;
            }
            else
            {
                _4514 = false;
            }
            float3 _4624;
            if (_4514)
            {
                float4 _4524 = lookImage_metal_texture.sample(lookSampler_metal_texture, _719);
                float _4545;
                if (Material.lookData[27].w > 2.5)
                {
                    _4545 = _4524.w;
                }
                else
                {
                    float _4543;
                    if (Material.lookData[27].w > 1.5)
                    {
                        _4543 = _4524.z;
                    }
                    else
                    {
                        float _4541;
                        if (Material.lookData[27].w > 0.5)
                        {
                            _4541 = _4524.y;
                        }
                        else
                        {
                            _4541 = _4524.x;
                        }
                        _4543 = _4541;
                    }
                    _4545 = _4543;
                }
                float _4546 = (Material.lookData[27].y * _730.y) * _4545;
                float4 _4550 = lookImage_rough_texture.sample(lookSampler_rough_texture, _719);
                float _4575;
                if (Material.lookData[28].x > 2.5)
                {
                    _4575 = _4550.w;
                }
                else
                {
                    float _4573;
                    if (Material.lookData[28].x > 1.5)
                    {
                        _4573 = _4550.z;
                    }
                    else
                    {
                        float _4571;
                        if (Material.lookData[28].x > 0.5)
                        {
                            _4571 = _4550.y;
                        }
                        else
                        {
                            _4571 = _4550.x;
                        }
                        _4573 = _4571;
                    }
                    _4575 = _4573;
                }
                float _4580;
                if (Material.lookData[28].y > 0.5)
                {
                    _4580 = 1.0 - _4575;
                }
                else
                {
                    _4580 = _4575;
                }
                float _4582 = fast::clamp(_4580 * Material.lookData[27].z, 0.0500000007450580596923828125, 1.0);
                float _4583 = fast::clamp(_4203, 0.0, 1.0);
                float _4585 = fast::clamp(dot(_582, _4202), 0.0, 1.0);
                float _4586 = _4582 * _4582;
                float _4588 = _4586 * _4586;
                float _4591 = ((_4583 * _4583) * (_4588 - 1.0)) + 1.00010001659393310546875;
                float _4606 = (precise::min(_4588 / (((_4591 * _4591) * precise::max(0.100000001490116119384765625, _4585 * _4585)) * ((_4586 * 4.0) + 2.0)), 24.0) * fast::clamp(_1193 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3304));
                _4624 = (_4502 * (1.0 - ((_4546 * 0.550000011920928955078125) * fast::clamp(Material.lookData[27].x, 0.0, 1.0)))) + (mix(float3(0.2199999988079071044921875), _2746.xyz, float3(_4546)) * ((mix(_4606, smoothstep(0.699999988079071044921875, 0.949999988079071044921875, _4606) * 1.60000002384185791015625, Material.lookData[28].z) * Material.lookData[27].x) * _730.x));
            }
            else
            {
                _4624 = _4502;
            }
            bool _4627 = Material.lookData[28].w > 0.0;
            bool _4633;
            if (_4627)
            {
                _4633 = Material.lookData[71].w < 0.5;
            }
            else
            {
                _4633 = false;
            }
            bool _4639;
            if (_4633)
            {
                _4639 = Material.lookData[71].z < 0.5;
            }
            else
            {
                _4639 = false;
            }
            float3 _4692;
            if (_4639)
            {
                float3 _4649 = mix(float3(0.039999999105930328369140625), _2746.xyz, float3(Material.lookData[27].y * _730.y));
                float3 _4651 = reflect(-_584, _913);
                float _4662 = _4651.y;
                float _4672 = (_4662 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (Material.lookData[27].z * 0.5));
                _4692 = _4624 + (((mix(Material.lookData[30].xyz, Material.lookData[29].xyz, float3(fast::clamp((_4662 / ((0.0599999986588954925537109375 + (Material.lookData[27].z * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[29].xyz * ((exp((-_4672) * _4672) * 0.60000002384185791015625) * (1.0 - (Material.lookData[27].z * 0.699999988079071044921875))))) * (_4649 + ((float3(1.0) - _4649) * (powr(1.00010001659393310546875 - _915, 5.0) * (1.0 - Material.lookData[27].z))))) * (Material.lookData[28].w * _730.x));
            }
            else
            {
                _4692 = _4624;
            }
            bool _4698;
            if (_4627)
            {
                _4698 = Material.lookData[71].w < 0.5;
            }
            else
            {
                _4698 = false;
            }
            bool _4704;
            if (_4698)
            {
                _4704 = Material.lookData[71].z > 0.5;
            }
            else
            {
                _4704 = false;
            }
            float3 _4791;
            if (_4704)
            {
                float4 _4714 = lookImage_rough_texture.sample(lookSampler_rough_texture, _719);
                float _4739;
                if (Material.lookData[28].x > 2.5)
)msl")
        + std::string(R"msl(                {
                    _4739 = _4714.w;
                }
                else
                {
                    float _4737;
                    if (Material.lookData[28].x > 1.5)
                    {
                        _4737 = _4714.z;
                    }
                    else
                    {
                        float _4735;
                        if (Material.lookData[28].x > 0.5)
                        {
                            _4735 = _4714.y;
                        }
                        else
                        {
                            _4735 = _4714.x;
                        }
                        _4737 = _4735;
                    }
                    _4739 = _4737;
                }
                float _4744;
                if (Material.lookData[28].y > 0.5)
                {
                    _4744 = 1.0 - _4739;
                }
                else
                {
                    _4744 = _4739;
                }
                float _4746 = fast::clamp(_4744 * Material.lookData[27].z, 0.0500000007450580596923828125, 1.0);
                float3 _4750 = mix(float3(0.039999999105930328369140625), _2746.xyz, float3(Material.lookData[27].y * _730.y));
                float3 _4752 = reflect(-_584, _913);
                float _4761 = _4752.y;
                float _4771 = (_4761 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (_4746 * 0.5));
                _4791 = _4692 + (((mix(Material.lookData[30].xyz, Material.lookData[29].xyz, float3(fast::clamp((_4761 / ((0.0599999986588954925537109375 + (_4746 * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[29].xyz * ((exp((-_4771) * _4771) * 0.60000002384185791015625) * (1.0 - (_4746 * 0.699999988079071044921875))))) * (_4750 + ((float3(1.0) - _4750) * (powr(1.00010001659393310546875 - _915, 5.0) * (1.0 - _4746))))) * (Material.lookData[28].w * _730.x));
            }
            else
            {
                _4791 = _4692;
            }
            bool _4797;
            if (_4627)
            {
                _4797 = Material.lookData[71].w > 0.5;
            }
            else
            {
                _4797 = false;
            }
            bool _4803;
            if (_4797)
            {
                _4803 = Material.lookData[71].z < 0.5;
            }
            else
            {
                _4803 = false;
            }
            float3 _4882;
            if (_4803)
            {
                float4 _4813 = lookImage_metal_texture.sample(lookSampler_metal_texture, _719);
                float _4834;
                if (Material.lookData[27].w > 2.5)
                {
                    _4834 = _4813.w;
                }
                else
                {
                    float _4832;
                    if (Material.lookData[27].w > 1.5)
                    {
                        _4832 = _4813.z;
                    }
                    else
                    {
                        float _4830;
                        if (Material.lookData[27].w > 0.5)
                        {
                            _4830 = _4813.y;
                        }
                        else
                        {
                            _4830 = _4813.x;
                        }
                        _4832 = _4830;
                    }
                    _4834 = _4832;
                }
                float3 _4839 = mix(float3(0.039999999105930328369140625), _2746.xyz, float3((Material.lookData[27].y * _730.y) * _4834));
                float3 _4841 = reflect(-_584, _913);
                float _4852 = _4841.y;
                float _4862 = (_4852 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (Material.lookData[27].z * 0.5));
                _4882 = _4791 + (((mix(Material.lookData[30].xyz, Material.lookData[29].xyz, float3(fast::clamp((_4852 / ((0.0599999986588954925537109375 + (Material.lookData[27].z * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[29].xyz * ((exp((-_4862) * _4862) * 0.60000002384185791015625) * (1.0 - (Material.lookData[27].z * 0.699999988079071044921875))))) * (_4839 + ((float3(1.0) - _4839) * (powr(1.00010001659393310546875 - _915, 5.0) * (1.0 - Material.lookData[27].z))))) * (Material.lookData[28].w * _730.x));
            }
            else
            {
                _4882 = _4791;
            }
            bool _4888;
            if (_4627)
            {
                _4888 = Material.lookData[71].w > 0.5;
            }
            else
            {
                _4888 = false;
            }
            bool _4894;
            if (_4888)
            {
                _4894 = Material.lookData[71].z > 0.5;
            }
            else
            {
                _4894 = false;
            }
            float3 _5007;
            if (_4894)
            {
                float4 _4904 = lookImage_metal_texture.sample(lookSampler_metal_texture, _719);
                float _4925;
                if (Material.lookData[27].w > 2.5)
                {
                    _4925 = _4904.w;
                }
                else
                {
                    float _4923;
                    if (Material.lookData[27].w > 1.5)
                    {
                        _4923 = _4904.z;
                    }
                    else
                    {
                        float _4921;
                        if (Material.lookData[27].w > 0.5)
                        {
                            _4921 = _4904.y;
                        }
                        else
                        {
                            _4921 = _4904.x;
                        }
                        _4923 = _4921;
                    }
                    _4925 = _4923;
                }
                float4 _4930 = lookImage_rough_texture.sample(lookSampler_rough_texture, _719);
                float _4955;
                if (Material.lookData[28].x > 2.5)
                {
                    _4955 = _4930.w;
                }
                else
                {
                    float _4953;
                    if (Material.lookData[28].x > 1.5)
                    {
                        _4953 = _4930.z;
                    }
                    else
                    {
                        float _4951;
                        if (Material.lookData[28].x > 0.5)
                        {
                            _4951 = _4930.y;
                        }
                        else
                        {
                            _4951 = _4930.x;
                        }
                        _4953 = _4951;
                    }
                    _4955 = _4953;
                }
                float _4960;
                if (Material.lookData[28].y > 0.5)
                {
                    _4960 = 1.0 - _4955;
                }
                else
                {
                    _4960 = _4955;
                }
                float _4962 = fast::clamp(_4960 * Material.lookData[27].z, 0.0500000007450580596923828125, 1.0);
                float3 _4966 = mix(float3(0.039999999105930328369140625), _2746.xyz, float3((Material.lookData[27].y * _730.y) * _4925));
                float3 _4968 = reflect(-_584, _913);
                float _4977 = _4968.y;
                float _4987 = (_4977 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (_4962 * 0.5));
                _5007 = _4882 + (((mix(Material.lookData[30].xyz, Material.lookData[29].xyz, float3(fast::clamp((_4977 / ((0.0599999986588954925537109375 + (_4962 * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[29].xyz * ((exp((-_4987) * _4987) * 0.60000002384185791015625) * (1.0 - (_4962 * 0.699999988079071044921875))))) * (_4966 + ((float3(1.0) - _4966) * (powr(1.00010001659393310546875 - _915, 5.0) * (1.0 - _4962))))) * (Material.lookData[28].w * _730.x));
            }
            else
            {
                _5007 = _4882;
            }
            float3 _5198;
            if (Material.lookData[35].x > 0.0)
            {
                float3 _5015 = float3(0.0, 1.0, 0.0) - (_913 * _913.y);
                float3 _5047;
                if (Material.lookData[38].y > 0.5)
                {
                    float3 _5027 = dfdx(_588);
                    float3 _5028 = dfdy(_588);
                    float3 _5041 = (cross(_5028, _913) * dfdx(_719).y) + (cross(_913, _5027) * dfdy(_719).y);
                    _5047 = _5041 * (((dot(_913, cross(_5027, _5028)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_5041, _5041) + 9.9999999600419720025001879548654e-13));
                }
                else
                {
                    _5047 = _5015 / float3(sqrt(dot(_5015, _5015) + 9.9999997473787516355514526367188e-05));
                }
                float _5051 = _719.x * Material.lookData[38].x;
                float _5052 = floor(_5051);
                float _5053 = _5051 - _5052;
                float _5056 = floor((_5052 * 10.0) + 0.5);
                float _5061 = _5056 - (floor((_5056 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5062 = floor(73.5);
                float _5067 = _5062 - (floor((_5062 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5070 = ((34.0 * _5061) + 1.0) * _5061;
                float _5076 = (_5070 - (floor((_5070 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5067;
                float _5081 = _5076 - (floor((_5076 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5084 = ((34.0 * _5081) + 1.0) * _5081;
                float _5090 = (_5084 - (floor((_5084 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5061;
                float _5095 = _5090 - (floor((_5090 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5098 = ((34.0 * _5095) + 1.0) * _5095;
                float _5108 = floor(((_5052 + 1.0) * 10.0) + 0.5);
                float _5113 = _5108 - (floor((_5108 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5116 = ((34.0 * _5113) + 1.0) * _5113;
                float _5122 = (_5116 - (floor((_5116 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5067;
                float _5127 = _5122 - (floor((_5122 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5130 = ((34.0 * _5127) + 1.0) * _5127;
                float _5136 = (_5130 - (floor((_5130 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5113;
                float _5141 = _5136 - (floor((_5136 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5144 = ((34.0 * _5141) + 1.0) * _5141;
                float _5178 = dot(fast::normalize(_5047 + (_913 * ((((mix((_5098 - (floor((_5098 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_5144 - (floor((_5144 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_5053 * _5053) * (3.0 - (2.0 * _5053))) - 0.5) * Material.lookData[37].w) * 0.5) - Material.lookData[37].x))), fast::normalize(_584 + mix(_582, float3(0.0, 0.3499999940395355224609375, 0.0), float3(Material.lookData[37].z))));
                _5198 = _5007 + (Material.lookData[36].xyz * ((((powr(sqrt(fast::clamp(1.0 - (_5178 * _5178), 0.0, 1.0)), 6.0 / (((Material.lookData[37].y * Material.lookData[37].y) * 0.89999997615814208984375) + 0.0040000001899898052215576171875)) * smoothstep(-1.0, 0.0, _5178)) * Material.lookData[35].x) * _730.x) * (0.3499999940395355224609375 + (0.64999997615814208984375 * _3551))));
            }
            else
            {
                _5198 = _5007;
            }
            float3 _5393;
            if (Material.lookData[38].z > 0.0)
            {
)msl")
        + std::string(R"msl(                float3 _5206 = float3(0.0, 1.0, 0.0) - (_913 * _913.y);
                float3 _5238;
                if (Material.lookData[38].y > 0.5)
                {
                    float3 _5218 = dfdx(_588);
                    float3 _5219 = dfdy(_588);
                    float3 _5232 = (cross(_5219, _913) * dfdx(_719).y) + (cross(_913, _5218) * dfdy(_719).y);
                    _5238 = _5232 * (((dot(_913, cross(_5218, _5219)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_5232, _5232) + 9.9999999600419720025001879548654e-13));
                }
                else
                {
                    _5238 = _5206 / float3(sqrt(dot(_5206, _5206) + 9.9999997473787516355514526367188e-05));
                }
                float _5243 = (_719.x * Material.lookData[38].x) + 17.0;
                float _5244 = floor(_5243);
                float _5245 = _5243 - _5244;
                float _5248 = floor((_5244 * 10.0) + 0.5);
                float _5253 = _5248 - (floor((_5248 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5254 = floor(73.5);
                float _5259 = _5254 - (floor((_5254 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5262 = ((34.0 * _5253) + 1.0) * _5253;
                float _5268 = (_5262 - (floor((_5262 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5259;
                float _5273 = _5268 - (floor((_5268 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5276 = ((34.0 * _5273) + 1.0) * _5273;
                float _5282 = (_5276 - (floor((_5276 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5253;
                float _5287 = _5282 - (floor((_5282 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5290 = ((34.0 * _5287) + 1.0) * _5287;
                float _5300 = floor(((_5244 + 1.0) * 10.0) + 0.5);
                float _5305 = _5300 - (floor((_5300 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5308 = ((34.0 * _5305) + 1.0) * _5305;
                float _5314 = (_5308 - (floor((_5308 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5259;
                float _5319 = _5314 - (floor((_5314 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5322 = ((34.0 * _5319) + 1.0) * _5319;
                float _5328 = (_5322 - (floor((_5322 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5305;
                float _5333 = _5328 - (floor((_5328 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5336 = ((34.0 * _5333) + 1.0) * _5333;
                float _5367 = fast::clamp(Material.lookData[37].y * 1.60000002384185791015625, 0.0, 1.0);
                float _5373 = dot(fast::normalize(_5238 + (_913 * ((((mix((_5290 - (floor((_5290 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_5336 - (floor((_5336 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_5245 * _5245) * (3.0 - (2.0 * _5245))) - 0.5) * Material.lookData[37].w) * 0.5) - Material.lookData[40].x))), fast::normalize(_584 + mix(_582, float3(0.0, 0.3499999940395355224609375, 0.0), float3(Material.lookData[37].z))));
                _5393 = _5198 + ((_2746.xyz * Material.lookData[39].xyz) * ((((powr(sqrt(fast::clamp(1.0 - (_5373 * _5373), 0.0, 1.0)), 6.0 / (((_5367 * _5367) * 0.89999997615814208984375) + 0.0040000001899898052215576171875)) * smoothstep(-1.0, 0.0, _5373)) * Material.lookData[38].z) * _730.x) * (0.3499999940395355224609375 + (0.64999997615814208984375 * _3551))));
            }
            else
            {
                _5393 = _5198;
            }
            float3 _5414;
            if (Material.lookData[50].x > 0.0)
            {
                _5414 = _5393 + (Material.lookData[51].xyz * (((powr(1.00010001659393310546875 - _915, Material.lookData[52].x) * Material.lookData[50].x) * _730.x) * (0.3499999940395355224609375 + (0.64999997615814208984375 * _3551))));
            }
            else
            {
                _5414 = _5393;
            }
            float3 _5481;
            if (Material.lookData[52].y > 0.0)
            {
                float3 _5424 = dfdx(_588);
                float3 _5425 = dfdy(_588);
                float2 _5426 = dfdx(_719);
                float2 _5427 = dfdy(_719);
                float3 _5432 = cross(_5425, _913);
                float3 _5433 = cross(_913, _5424);
                bool _5434 = false;
                bool _5435 = true;
                float3 _5450;
                if ((isunordered(Material.lookData[52].w, 0.5) || Material.lookData[52].w <= 0.5))
                {
                    _5450 = (_5432 * _5426.y) + (_5433 * _5427.y);
                }
                else
                {
                    _5450 = (_5432 * _5426.x) + (_5433 * _5427.x);
                }
                float _5461 = dot(fast::normalize(_5450 * (((dot(_913, cross(_5424, _5425)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_5450, _5450) + 9.9999999600419720025001879548654e-13))), _4202);
                _5481 = _5414 + (((_2746.xyz * 0.699999988079071044921875) + float3(0.1500000059604644775390625)) * ((((powr(sqrt(fast::clamp(1.0 - (_5461 * _5461), 0.0, 1.0)), 6.0 / (((Material.lookData[52].z * Material.lookData[52].z) * 0.89999997615814208984375) + 0.0040000001899898052215576171875)) * smoothstep(-1.0, 0.0, _5461)) * Material.lookData[52].y) * _730.x) * (0.25 + (0.75 * _3551))));
            }
            else
            {
                _5481 = _5414;
            }
            bool _5484 = Material.lookData[31].z > 0.0;
            bool _5490;
            if (_5484)
            {
                _5490 = Material.lookData[70].z > 0.5;
            }
            else
            {
                _5490 = false;
            }
            float3 _5528;
            if (_5490)
            {
                float4 _5498 = lookImage_matcap1_texture.sample(lookSampler_matcap1_texture, ((_924 * float2(0.4900000095367431640625, -0.4900000095367431640625)) + float2(0.5)));
                float3 _5503 = _5498.xyz * Material.lookData[32].xyz;
                float3 _5508 = _5481 + _5503;
                float3 _5525;
                if (Material.lookData[31].w > 2.5)
                {
                    _5525 = _5503;
                }
                else
                {
                    float3 _5524;
                    if (Material.lookData[31].w > 1.5)
                    {
                        _5524 = _5508 - (_5481 * _5503);
                    }
                    else
                    {
                        float3 _5521;
                        if (Material.lookData[31].w > 0.5)
                        {
                            _5521 = _5481 * _5503;
                        }
                        else
                        {
                            _5521 = _5508;
                        }
                        _5524 = _5521;
                    }
                    _5525 = _5524;
                }
                _5528 = mix(_5481, _5525, float3(Material.lookData[31].z * _741.x));
            }
            else
            {
                _5528 = _5481;
            }
            bool _5534;
            if (_5484)
            {
                _5534 = Material.lookData[70].z < 0.5;
            }
            else
            {
                _5534 = false;
            }
            float3 _5578;
            if (_5534)
            {
                float2 _5537 = _924 - float2(-0.3499999940395355224609375, 0.449999988079071044921875);
                float _5541 = fast::clamp(1.0 - (dot(_5537, _5537) * 2.599999904632568359375), 0.0, 1.0);
                float3 _5553 = float3(((_5541 * _5541) * 0.89999997615814208984375) + (fast::clamp((_923 * 0.5) + 0.20000000298023223876953125, 0.0, 1.0) * 0.1500000059604644775390625)) * Material.lookData[32].xyz;
                float3 _5558 = _5528 + _5553;
                float3 _5575;
                if (Material.lookData[31].w > 2.5)
                {
                    _5575 = _5553;
                }
                else
                {
                    float3 _5574;
                    if (Material.lookData[31].w > 1.5)
                    {
                        _5574 = _5558 - (_5528 * _5553);
                    }
                    else
                    {
                        float3 _5571;
                        if (Material.lookData[31].w > 0.5)
                        {
                            _5571 = _5528 * _5553;
                        }
                        else
                        {
                            _5571 = _5558;
                        }
                        _5574 = _5571;
                    }
                    _5575 = _5574;
                }
                _5578 = mix(_5528, _5575, float3(Material.lookData[31].z * _741.x));
            }
            else
            {
                _5578 = _5528;
            }
            bool _5581 = Material.lookData[33].x > 0.0;
            bool _5587;
            if (_5581)
            {
                _5587 = Material.lookData[70].w > 0.5;
            }
            else
            {
                _5587 = false;
            }
            float3 _5625;
            if (_5587)
            {
                float4 _5595 = lookImage_matcap2_texture.sample(lookSampler_matcap2_texture, ((_924 * float2(0.4900000095367431640625, -0.4900000095367431640625)) + float2(0.5)));
                float3 _5600 = _5595.xyz * Material.lookData[34].xyz;
                float3 _5605 = _5578 + _5600;
                float3 _5622;
                if (Material.lookData[33].y > 2.5)
                {
                    _5622 = _5600;
                }
                else
                {
                    float3 _5621;
                    if (Material.lookData[33].y > 1.5)
                    {
                        _5621 = _5605 - (_5578 * _5600);
                    }
                    else
                    {
                        float3 _5618;
                        if (Material.lookData[33].y > 0.5)
                        {
                            _5618 = _5578 * _5600;
                        }
                        else
                        {
                            _5618 = _5605;
                        }
                        _5621 = _5618;
                    }
                    _5622 = _5621;
                }
                _5625 = mix(_5578, _5622, float3(Material.lookData[33].x * _741.y));
            }
            else
            {
                _5625 = _5578;
            }
            bool _5631;
            if (_5581)
            {
                _5631 = Material.lookData[70].w < 0.5;
            }
            else
            {
                _5631 = false;
            }
            float3 _5675;
            if (_5631)
            {
                float2 _5634 = _924 - float2(-0.3499999940395355224609375, 0.449999988079071044921875);
                float _5638 = fast::clamp(1.0 - (dot(_5634, _5634) * 2.599999904632568359375), 0.0, 1.0);
                float3 _5650 = float3(((_5638 * _5638) * 0.89999997615814208984375) + (fast::clamp((_923 * 0.5) + 0.20000000298023223876953125, 0.0, 1.0) * 0.1500000059604644775390625)) * Material.lookData[34].xyz;
                float3 _5655 = _5625 + _5650;
                float3 _5672;
                if (Material.lookData[33].y > 2.5)
                {
                    _5672 = _5650;
                }
                else
                {
                    float3 _5671;
                    if (Material.lookData[33].y > 1.5)
                    {
                        _5671 = _5655 - (_5625 * _5650);
                    }
                    else
                    {
                        float3 _5668;
                        if (Material.lookData[33].y > 0.5)
)msl")
        + std::string(R"msl(                        {
                            _5668 = _5625 * _5650;
                        }
                        else
                        {
                            _5668 = _5655;
                        }
                        _5671 = _5668;
                    }
                    _5672 = _5671;
                }
                _5675 = mix(_5625, _5672, float3(Material.lookData[33].x * _741.y));
            }
            else
            {
                _5675 = _5625;
            }
            float3 _5702;
            if (Material.lookData[57].z > 0.0)
            {
                float _5683 = 1.0 - _915;
                float _5685 = (Material.lookData[57].w * _5683) * 6.283185482025146484375;
                _5702 = _5675 + ((float3(0.5) + (cos(float3(_5685, _5685 + 2.094399929046630859375, _5685 + 4.188789844512939453125)) * 0.5)) * (((Material.lookData[57].z * _741.w) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _5683))) * (0.4000000059604644775390625 + (0.60000002384185791015625 * _3551))));
            }
            else
            {
                _5702 = _5675;
            }
            float3 _5780;
            if (Material.lookData[31].x > 0.0)
            {
                float _5711 = 0.039999999105930328369140625 + (0.959999978542327880859375 * powr(1.00010001659393310546875 - _915, 5.0));
                float _5714 = fast::clamp(_4203, 0.0, 1.0);
                float _5716 = fast::clamp(dot(_582, _4202), 0.0, 1.0);
                float _5717 = Material.lookData[31].y * Material.lookData[31].y;
                float _5719 = _5717 * _5717;
                float _5722 = ((_5714 * _5714) * (_5719 - 1.0)) + 1.00010001659393310546875;
                float3 _5745 = reflect(-_584, _913);
                float _5754 = _5745.y;
                float _5764 = (_5754 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (Material.lookData[31].y * 0.5));
                _5780 = (_5702 * (1.0 - ((_5711 * 0.5) * Material.lookData[31].x))) + ((float3(((precise::min(_5719 / (((_5722 * _5722) * precise::max(0.100000001490116119384765625, _5716 * _5716)) * ((_5717 * 4.0) + 2.0)), 24.0) * fast::clamp(_1193 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3304))) * 0.300000011920928955078125) + ((mix(Material.lookData[30].xyz, Material.lookData[29].xyz, float3(fast::clamp((_5754 / ((0.0599999986588954925537109375 + (Material.lookData[31].y * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[29].xyz * ((exp((-_5764) * _5764) * 0.60000002384185791015625) * (1.0 - (Material.lookData[31].y * 0.699999988079071044921875))))) * _5711)) * (Material.lookData[31].x * _730.x));
            }
            else
            {
                _5780 = _5702;
            }
            float3 _6073;
            if (_1182)
            {
                float _5783 = fast::clamp(_4203, 0.0, 1.0);
                float _5785 = fast::clamp(dot(_582, _4202), 0.0, 1.0);
                float _5788 = ((_5783 * _5783) * (-0.99385344982147216796875)) + 1.00010001659393310546875;
                float2 _5811 = float2((_719.x * 34.0) + (_719.y * 11.0), (_719.y * 34.0) - (_719.x * 11.0));
                float2 _5812 = floor(_5811);
                float2 _5813 = _5812 + float2(8.80000019073486328125, 3.400000095367431640625);
                float _5817 = floor((_5813.x * 10.0) + 0.5);
                float _5822 = _5817 - (floor((_5817 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5826 = floor((_5813.y * 10.0) + 0.5);
                float _5834 = ((34.0 * _5822) + 1.0) * _5822;
                float _5840 = (_5834 - (floor((_5834 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_5826 - (floor((_5826 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _5845 = _5840 - (floor((_5840 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5848 = ((34.0 * _5845) + 1.0) * _5845;
                float _5854 = (_5848 - (floor((_5848 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5822;
                float _5859 = _5854 - (floor((_5854 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5862 = ((34.0 * _5859) + 1.0) * _5859;
                float _5869 = 0.0599999986588954925537109375 + ((_5862 - (floor((_5862 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.000553633202798664569854736328125);
                float _5874 = floor((_5812.x * 10.0) + 0.5);
                float _5879 = _5874 - (floor((_5874 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5883 = floor((_5812.y * 10.0) + 0.5);
                float _5891 = ((34.0 * _5879) + 1.0) * _5879;
                float _5897 = (_5891 - (floor((_5891 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_5883 - (floor((_5883 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _5902 = _5897 - (floor((_5897 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5905 = ((34.0 * _5902) + 1.0) * _5902;
                float _5911 = (_5905 - (floor((_5905 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5879;
                float _5916 = _5911 - (floor((_5911 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5919 = ((34.0 * _5916) + 1.0) * _5916;
                float2 _5927 = _5812 + float2(5.099999904632568359375, 9.19999980926513671875);
                float _5931 = floor((_5927.x * 10.0) + 0.5);
                float _5936 = _5931 - (floor((_5931 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5940 = floor((_5927.y * 10.0) + 0.5);
                float _5948 = ((34.0 * _5936) + 1.0) * _5936;
                float _5954 = (_5948 - (floor((_5948 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_5940 - (floor((_5940 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _5959 = _5954 - (floor((_5954 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5962 = ((34.0 * _5959) + 1.0) * _5959;
                float _5968 = (_5962 - (floor((_5962 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5936;
                float _5973 = _5968 - (floor((_5968 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5976 = ((34.0 * _5973) + 1.0) * _5973;
                float2 _5985 = fract(_5811) - float2(0.25 + ((_5919 - (floor((_5919 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.001730103860609233379364013671875), 0.25 + ((_5976 - (floor((_5976 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.001730103860609233379364013671875));
                float2 _5986 = _5812 + float2(2.7000000476837158203125, 1.2999999523162841796875);
                float _5990 = floor((_5986.x * 10.0) + 0.5);
                float _5995 = _5990 - (floor((_5990 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5999 = floor((_5986.y * 10.0) + 0.5);
                float _6007 = ((34.0 * _5995) + 1.0) * _5995;
                float _6013 = (_6007 - (floor((_6007 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_5999 - (floor((_5999 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6018 = _6013 - (floor((_6013 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6021 = ((34.0 * _6018) + 1.0) * _6018;
                float _6027 = (_6021 - (floor((_6021 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5995;
                float _6032 = _6027 - (floor((_6027 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6035 = ((34.0 * _6032) + 1.0) * _6032;
                float _6053;
                if (((_6035 - (floor((_6035 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375) < (Material.lookData[48].y * 0.449999988079071044921875))
                {
                    _6053 = fast::clamp(1.0 - (length(_5985) / _5869), 0.0, 1.0);
                }
                else
                {
                    _6053 = 0.0;
                }
                _6073 = _5780 + (float3(1.0) * ((((((precise::min(0.0026567080058157444000244140625 / ((_5788 * _5788) * precise::max(0.100000001490116119384765625, _5785 * _5785)), 24.0) * fast::clamp(_1193 * 2.0, 0.0, 1.0)) * 0.25) + (powr(1.00010001659393310546875 - _915, 4.0) * 0.3499999940395355224609375)) + (((_6053 * 0.3499999940395355224609375) + (smoothstep(0.3499999940395355224609375, 0.60000002384185791015625, _6053) * fast::clamp(1.0 - (length(_5985 - float2(-0.02999999932944774627685546875, -0.039999999105930328369140625)) / (_5869 * 0.5)), 0.0, 1.0))) * (0.3499999940395355224609375 + (0.64999997615814208984375 * _3551)))) * Material.lookData[48].x) * _730.x));
            }
            else
            {
                _6073 = _5780;
            }
            float3 _6468;
            if (Material.lookData[55].y > 0.0)
            {
                float2 _6081 = _719 * Material.lookData[57].x;
                float2 _6082 = floor(_6081);
                float _6086 = floor((_6082.x * 10.0) + 0.5);
                float _6091 = _6086 - (floor((_6086 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6095 = floor((_6082.y * 10.0) + 0.5);
                float _6103 = ((34.0 * _6091) + 1.0) * _6091;
                float _6109 = (_6103 - (floor((_6103 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6095 - (floor((_6095 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6114 = _6109 - (floor((_6109 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6117 = ((34.0 * _6114) + 1.0) * _6114;
                float _6123 = (_6117 - (floor((_6117 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6091;
                float _6128 = _6123 - (floor((_6123 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6131 = ((34.0 * _6128) + 1.0) * _6128;
                float2 _6138 = _6082 + float2(3.099999904632568359375, 8.69999980926513671875);
                float _6142 = floor((_6138.x * 10.0) + 0.5);
                float _6147 = _6142 - (floor((_6142 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6151 = floor((_6138.y * 10.0) + 0.5);
                float _6159 = ((34.0 * _6147) + 1.0) * _6147;
                float _6165 = (_6159 - (floor((_6159 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6151 - (floor((_6151 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6170 = _6165 - (floor((_6165 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6173 = ((34.0 * _6170) + 1.0) * _6170;
                float _6179 = (_6173 - (floor((_6173 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6147;
                float _6184 = _6179 - (floor((_6179 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6187 = ((34.0 * _6184) + 1.0) * _6184;
                float2 _6194 = _6082 + float2(7.69999980926513671875, 1.89999997615814208984375);
                float _6198 = floor((_6194.x * 10.0) + 0.5);
                float _6203 = _6198 - (floor((_6198 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6207 = floor((_6194.y * 10.0) + 0.5);
                float _6215 = ((34.0 * _6203) + 1.0) * _6203;
                float _6221 = (_6215 - (floor((_6215 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6207 - (floor((_6207 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6226 = _6221 - (floor((_6221 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6229 = ((34.0 * _6226) + 1.0) * _6226;
)msl")
        + std::string(R"msl(                float _6235 = (_6229 - (floor((_6229 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6203;
                float _6240 = _6235 - (floor((_6235 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6243 = ((34.0 * _6240) + 1.0) * _6240;
                float3 _6252 = (float3((_6131 - (floor((_6131 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_6187 - (floor((_6187 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_6243 - (floor((_6243 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375) * 2.0) - float3(1.0);
                float2 _6254 = _6082 + float2(1.7000000476837158203125, 6.099999904632568359375);
                float _6258 = floor((_6254.x * 10.0) + 0.5);
                float _6263 = _6258 - (floor((_6258 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6267 = floor((_6254.y * 10.0) + 0.5);
                float _6275 = ((34.0 * _6263) + 1.0) * _6263;
                float _6281 = (_6275 - (floor((_6275 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6267 - (floor((_6267 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6286 = _6281 - (floor((_6281 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6289 = ((34.0 * _6286) + 1.0) * _6286;
                float _6295 = (_6289 - (floor((_6289 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6263;
                float _6300 = _6295 - (floor((_6295 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6303 = ((34.0 * _6300) + 1.0) * _6300;
                float2 _6311 = _6082 + float2(9.19999980926513671875, 2.2999999523162841796875);
                float _6315 = floor((_6311.x * 10.0) + 0.5);
                float _6320 = _6315 - (floor((_6315 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6324 = floor((_6311.y * 10.0) + 0.5);
                float _6332 = ((34.0 * _6320) + 1.0) * _6320;
                float _6338 = (_6332 - (floor((_6332 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6324 - (floor((_6324 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6343 = _6338 - (floor((_6338 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6346 = ((34.0 * _6343) + 1.0) * _6343;
                float _6352 = (_6346 - (floor((_6346 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6320;
                float _6357 = _6352 - (floor((_6352 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6360 = ((34.0 * _6357) + 1.0) * _6357;
                float2 _6369 = fract(_6081) - float2(0.3499999940395355224609375 + ((_6303 - (floor((_6303 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.001038062386214733123779296875), 0.3499999940395355224609375 + ((_6360 - (floor((_6360 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.001038062386214733123779296875));
                float2 _6370 = _6082 + float2(11.30000019073486328125, 4.19999980926513671875);
                float _6374 = floor((_6370.x * 10.0) + 0.5);
                float _6379 = _6374 - (floor((_6374 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6383 = floor((_6370.y * 10.0) + 0.5);
                float _6391 = ((34.0 * _6379) + 1.0) * _6379;
                float _6397 = (_6391 - (floor((_6391 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6383 - (floor((_6383 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6402 = _6397 - (floor((_6397 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6405 = ((34.0 * _6402) + 1.0) * _6402;
                float _6411 = (_6405 - (floor((_6405 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6379;
                float _6416 = _6411 - (floor((_6411 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6419 = ((34.0 * _6416) + 1.0) * _6416;
                _6468 = _6073 + (Material.lookData[56].xyz * ((((((powr(fast::clamp(dot(fast::normalize(_913 + (_6252 * 0.449999988079071044921875)), _4202), 0.0, 1.0) + 9.9999997473787516355514526367188e-05, 60.0) + (0.07999999821186065673828125 * powr(fast::clamp(dot(fast::normalize(_6252 + (_584 * 0.4000000059604644775390625)), _584), 0.0, 1.0) + 9.9999997473787516355514526367188e-05, 24.0))) * float(((_6419 - (floor((_6419 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375) < Material.lookData[57].y)) * fast::clamp(1.0 - (dot(_6369, _6369) * 9.0), 0.0, 1.0)) * fast::clamp(1.5 - precise::max(fwidth(_6081.x), fwidth(_6081.y)), 0.0, 1.0)) * Material.lookData[55].y) * _741.w));
            }
            else
            {
                _6468 = _6073;
            }
            float3 _6580;
            if (Material.lookData[58].x > 0.0)
            {
                float3 _6480 = floor((reflect(-_584, _913) * Material.lookData[60].x) + float3(0.5));
                float _6482 = _6480.z;
                float2 _6486 = _6480.xy + float2(_6482 * 3.7000000476837158203125, _6482 * 1.89999997615814208984375);
                float _6490 = floor((_6486.x * 10.0) + 0.5);
                float _6495 = _6490 - (floor((_6490 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6499 = floor((_6486.y * 10.0) + 0.5);
                float _6507 = ((34.0 * _6495) + 1.0) * _6495;
                float _6513 = (_6507 - (floor((_6507 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6499 - (floor((_6499 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6518 = _6513 - (floor((_6513 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6521 = ((34.0 * _6518) + 1.0) * _6518;
                float _6527 = (_6521 - (floor((_6521 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6495;
                float _6532 = _6527 - (floor((_6527 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6535 = ((34.0 * _6532) + 1.0) * _6532;
                float _6548 = fast::clamp(_4203, 0.0, 1.0);
                float _6550 = fast::clamp(dot(_582, _4202), 0.0, 1.0);
                float _6553 = ((_6548 * _6548) * (-0.999792635440826416015625)) + 1.00010001659393310546875;
                _6580 = _6468 + ((((Material.lookData[59].xyz * ((_2746.xyz * 0.699999988079071044921875) + float3(0.300000011920928955078125))) * ((powr((_6535 - (floor((_6535 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, 5.0) * 1.39999997615814208984375) + (powr(1.00010001659393310546875 - _915, 3.0) * 0.60000002384185791015625))) + float3((precise::min(0.000100777600891888141632080078125 / ((_6553 * _6553) * precise::max(0.100000001490116119384765625, _6550 * _6550)), 24.0) * fast::clamp(_1193 * 2.0, 0.0, 1.0)) * 0.119999997317790985107421875)) * ((Material.lookData[58].x * _741.w) * (0.449999988079071044921875 + (0.550000011920928955078125 * _3551))));
            }
            else
            {
                _6580 = _6468;
            }
            float3 _6685;
            if (Material.lookData[61].x > 0.0)
            {
                float2 _6599 = _719 - float2(Material.lookData[65].x, Material.lookData[65].y);
                float2 _6607;
                if (Material.lookData[65].w > 1.5)
                {
                    _6607 = float2(Material.lookData[66].x, Material.lookData[66].y);
                }
                else
                {
                    _6607 = float2(1.0 - Material.lookData[65].x, Material.lookData[65].y);
                }
                float2 _6608 = _719 - _6607;
                bool _6615;
                if (Material.lookData[65].w > 0.5)
                {
                    _6615 = dot(_6608, _6608) < dot(_6599, _6599);
                }
                else
                {
                    _6615 = false;
                }
                float2 _6619 = select(_6599, _6608, bool2(_6615)) / float2(Material.lookData[65].z);
                float3 _6620 = dfdx(_588);
                float3 _6621 = dfdy(_588);
                float3 _6634 = (cross(_6621, _913) * dfdx(_719).x) + (cross(_913, _6620) * dfdy(_719).x);
                float3 _6641 = dfdx(_588);
                float3 _6642 = dfdy(_588);
                float3 _6655 = (cross(_6642, _913) * dfdx(_719).y) + (cross(_913, _6641) * dfdy(_719).y);
                float2 _6662 = float2(dot(_582, _6634 * (((dot(_913, cross(_6620, _6621)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_6634, _6634) + 9.9999999600419720025001879548654e-13))), dot(_582, _6655 * (((dot(_913, cross(_6641, _6642)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_6655, _6655) + 9.9999999600419720025001879548654e-13))));
                float _6663 = length(_6619);
                float _6670 = fast::clamp((-dot(_6619, _6662)) / ((_6663 * length(_6662)) + 0.001000000047497451305389404296875), 0.0, 1.0);
                _6685 = _6580 + ((_2746.xyz * Material.lookData[62].xyz) * (((((_6670 * _6670) * smoothstep(0.1500000059604644775390625, 0.60000002384185791015625, _6663)) * (1.0 - smoothstep(0.800000011920928955078125, 1.0499999523162841796875, _6663))) * Material.lookData[61].x) * 1.5));
            }
            else
            {
                _6685 = _6580;
            }
            float3 _6738;
            if (Material.lookData[63].x > 0.0)
            {
                float2 _6704 = _719 - float2(Material.lookData[65].x, Material.lookData[65].y);
                float2 _6712;
                if (Material.lookData[65].w > 1.5)
                {
                    _6712 = float2(Material.lookData[66].x, Material.lookData[66].y);
                }
                else
                {
                    _6712 = float2(1.0 - Material.lookData[65].x, Material.lookData[65].y);
                }
                float2 _6713 = _719 - _6712;
                bool _6720;
                if (Material.lookData[65].w > 0.5)
                {
                    _6720 = dot(_6713, _6713) < dot(_6704, _6704);
                }
                else
                {
                    _6720 = false;
                }
                float2 _6724 = select(_6704, _6713, bool2(_6720)) / float2(Material.lookData[65].z);
                float _6729 = _6724.x;
                _6738 = _6685 * mix(float3(1.0), Material.lookData[64].xyz, float3(smoothstep(0.0500000007450580596923828125, 0.75, ((0.100000001490116119384765625 * _6729) * _6729) - _6724.y) * Material.lookData[63].x));
            }
            else
            {
                _6738 = _6685;
            }
            float3 _6754 = _6738 + (Material.rim.xyz * ((smoothstep(1.0 - Material.extra.x, 1.0, 1.0 - _915) * Material.rim.w) * (0.5 + (0.5 * _3551))));
            if (Material.switches.w > 2.5)
            {
                if (_2746.w < 0.0199999995529651641845703125)
                {
                    discard_fragment();
                }
                float _6762 = fast::clamp(_2746.w, 0.0, 1.0);
                _6985 = float4(fast::clamp(_6754, float3(0.0), float3(1.0)) * _6762, _6762);
                break;
            }
            float3 _6799;
            if (Material.through.x > 0.0)
            {
                uint2 _6775 = uint2(throughTexture.get_width(), throughTexture.get_height());
                float4 _6790 = throughTexture.read(uint2(int3(min(int2(gl_FragCoord.xy), (int2(int(_6775.x), int(_6775.y)) - int2(1))), 0).xy), 0);
                _6799 = (fast::clamp(_6754, float3(0.0), float3(1.0)) * (1.0 - (_6790.w * Material.through.x))) + (_6790.xyz * Material.through.x);
            }
            else
            {
                _6799 = _6754;
            }
            if (_2746.w < 0.0039215688593685626983642578125)
            {
)msl")
        + std::string(R"msl(                discard_fragment();
            }
            _6985 = float4(_6799, _2746.w);
            break;
        }
        bool _6810 = Material.shadowInfo.x > 0.5;
        float4 _6819;
        if (_6810)
        {
            _6819 = Material.color;
        }
        else
        {
            _6819 = Material.color * _469;
        }
        float4 _6826;
        if (Material.switches.x > 0.5)
        {
            _6826 = _6819 * _465;
        }
        else
        {
            _6826 = _6819;
        }
        float4 _6851;
        if (_474)
        {
            _6851 = _6826 * _478;
        }
        else
        {
            float4 _6849;
            if (Material.switches.y > 1.5)
            {
                _6849 = float4(_6826.xyz + _478.xyz, _6826.w * _478.w);
            }
            else
            {
                float4 _6838;
                if (Material.switches.y > 0.5)
                {
                    _6838 = _6826 * _478;
                }
                else
                {
                    _6838 = _6826;
                }
                _6849 = _6838;
            }
            _6851 = _6849;
        }
        float4 _6980;
        if (_6810)
        {
            float3 _6858 = fast::normalize(in.in_var_TEXCOORD5);
            float3 _6862 = fast::normalize(Material.toLight.xyz);
            float4 _6873 = Material.lightMatrix * float4(Material.eyeTime.xyz - in.in_var_TEXCOORD6, 1.0);
            float4 _6876 = _6873 / float4(_6873.w);
            float2 _6882 = float2(1.0 + _6876.x, 1.0 - _6876.y) * 0.5;
            bool _6885 = any(fast::clamp(_6882, float2(0.0), float2(1.0)) != _6882);
            float _6893;
            if (Material.shadowInfo.x > 1.5)
            {
                _6893 = 8000.0 * _6882.y;
            }
            else
            {
                _6893 = 1500.0;
            }
            float2 _6898 = (_6882 * Material.shadowInfo.z) - float2(0.5);
            float2 _6899 = floor(_6898);
            float2 _6900 = _6898 - _6899;
            int2 _6903 = int2(_6899);
            int2 _6904 = int2(int(Material.shadowInfo.z) - 1);
            int2 _6905 = clamp(_6903, int2(0), _6904);
            int2 _6907 = clamp(_6903 + int2(1), int2(0), _6904);
            int _6908 = _6905.x;
            int _6915 = _6907.x;
            float _6921 = _6900.x;
            bool _6943 = false;
            bool _6944 = true;
            bool _6945 = !_6885;
            float _6958;
            if (_6945)
            {
                _6958 = precise::min(fast::clamp(dot(_6858, _6862) * 3.0, 0.0, 1.0), (Material.shadowInfo.y < 0.5) ? 1.0 : (_6945 ? (1.0 - fast::clamp((precise::max(_6876.z - mix(mix(shadowMap.read(uint2(int3(_6908, _6905.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_6915, _6905.y, 0).xy), 0).x, _6921), mix(shadowMap.read(uint2(int3(_6908, _6907.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_6915, _6907.y, 0).xy), 0).x, _6921), _6900.y), 0.0) * _6893) - 0.300000011920928955078125, 0.0, 1.0)) : 1.0));
            }
            else
            {
                _6958 = 1.0;
            }
            float3 _6978 = (_6851.xyz * mix(_483, float3(1.0), float3(_6958))) + (fast::clamp(Material.specular.xyz * powr(precise::max(dot(_6858, fast::normalize(_6862 + fast::normalize(in.in_var_TEXCOORD6))), 0.0), precise::max(Material.specular.w, 0.100000001490116119384765625)), float3(0.0), float3(1.0)) * _6958);
            _6980 = float4(_6978.x, _6978.y, _6978.z, _6851.w);
        }
        else
        {
            float3 _6856 = _6851.xyz + in.in_var_TEXCOORD4;
            _6980 = float4(_6856.x, _6856.y, _6856.z, _6851.w);
        }
        if (_6980.w < 0.0039215688593685626983642578125)
        {
            discard_fragment();
        }
        _6985 = _6980;
        break;
    } while(false);
    out.out_var_SV_Target0 = _6985;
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
    float2 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct main0_in
{
    float3 in_var_TEXCOORD0 [[attribute(0)]];
    float3 in_var_TEXCOORD1 [[attribute(1)]];
    float2 in_var_TEXCOORD2 [[attribute(2)]];
};

vertex main0_out main0(main0_in in [[stage_in]], constant type_Frame& Frame [[buffer(0)]])
{
    main0_out out = {};
    float4 _43 = Frame.toScreen * float4(in.in_var_TEXCOORD0, 1.0);
    float _57;
    if (Frame.shiftWorld.w < 0.0)
    {
        _57 = float(dot(in.in_var_TEXCOORD1, Frame.shiftWorld.xyz) > 0.0);
    }
    else
    {
        _57 = Frame.shiftWorld.w;
    }
    float2 _63 = _43.xy + (Frame.shiftClip.xy * _57);
    out.gl_Position = float4(_63.x, _63.y, _43.z, _43.w);
    out.out_var_TEXCOORD0 = _43.zw;
    out.out_var_TEXCOORD1 = in.in_var_TEXCOORD2;
    return out;
}

)msl");
    return text.c_str();
}

// fake.frag.hlsl
inline const char* FakeFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_Material
{
    float4 cut;
};

struct main0_out
{
    float out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float2 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment main0_out main0(main0_in in [[stage_in]], constant type_Material& Material [[buffer(0)]], texture2d<float> baseTexture [[texture(0)]], sampler baseSampler [[sampler(0)]])
{
    main0_out out = {};
    float _51;
    if (Material.cut.y > 0.5)
    {
        float4 _43 = baseTexture.sample(baseSampler, in.in_var_TEXCOORD1);
        float _44 = _43.w;
        if (_44 < Material.cut.w)
        {
            discard_fragment();
        }
        _51 = Material.cut.x * _44;
    }
    else
    {
        _51 = Material.cut.x;
    }
    if (_51 < Material.cut.z)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = in.in_var_TEXCOORD0.x / in.in_var_TEXCOORD0.y;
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

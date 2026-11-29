// 自動で作ったファイル。手で直さない（port/tools/gen_msl.py が、viewer/shaders の HLSL から作る）。
// Mac（Metal）用のシェーダー。Mac ではまだ一度も動かしていない。
// source a3c15d351a565a69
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
    float4 lookData[75];
    float4 fakeU;
    float4 fakeV;
    float4 fakeD;
    float4 fakeFront;
};

constant spvUnsafeArray<float2, 12> _431 = spvUnsafeArray<float2, 12>({ float2(0.0, 0.3499999940395355224609375), float2(0.3030000030994415283203125, -0.17499999701976776123046875), float2(-0.3030000030994415283203125, -0.17499999701976776123046875), float2(0.60000002384185791015625, 0.0), float2(0.185000002384185791015625, 0.57099997997283935546875), float2(-0.48500001430511474609375, 0.352999985218048095703125), float2(-0.48500001430511474609375, -0.352999985218048095703125), float2(0.185000002384185791015625, -0.57099997997283935546875), float2(0.7070000171661376953125), float2(-0.966000020503997802734375, 0.259000003337860107421875), float2(-0.259000003337860107421875, -0.966000020503997802734375), float2(0.966000020503997802734375, -0.259000003337860107421875) });
constant spvUnsafeArray<float2, 24> _432 = spvUnsafeArray<float2, 24>({ float2(0.143999993801116943359375, 0.0), float2(-0.18400000035762786865234375, 0.1689999997615814208984375), float2(0.0280000008642673492431640625, -0.3219999969005584716796875), float2(0.23199999332427978515625, 0.3030000030994415283203125), float2(-0.42599999904632568359375, -0.07500000298023223876953125), float2(0.4040000140666961669921875, -0.2569999992847442626953125), float2(-0.13500000536441802978515625, 0.5030000209808349609375), float2(-0.2579999864101409912109375, -0.495999991893768310546875), float2(0.5590000152587890625, 0.203999996185302734375), float2(-0.5820000171661376953125, 0.23999999463558197021484375), float2(0.2800000011920928955078125, -0.59899997711181640625), float2(0.20700000226497650146484375, 0.660000026226043701171875), float2(-0.624000012874603271484375, -0.361999988555908203125), float2(0.732999980449676513671875, -0.16099999845027923583984375), float2(-0.4469999969005584716796875, 0.635999977588653564453125), float2(-0.10300000011920928955078125, -0.796999990940093994140625), float2(0.634000003337860107421875, 0.533999979496002197265625), float2(-0.852999985218048095703125, 0.0350000001490116119384765625), float2(0.6219999790191650390625, -0.619000017642974853515625), float2(-0.0419999994337558746337890625, 0.89999997615814208984375), float2(-0.59200000762939453125, -0.709999978542327880859375), float2(0.938000023365020751953125, 0.12600000202655792236328125), float2(-0.795000016689300537109375, 0.552999973297119140625), float2(0.21699999272823333740234375, -0.964999973773956298828125) });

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
    float4 _7006;
    do
    {
        float4 _468 = baseTexture.sample(baseSampler, in.in_var_TEXCOORD0);
        float4 _472 = toonTexture.sample(toonSampler, in.in_var_TEXCOORD2);
        bool _477 = Material.switches.y > 2.5;
        float4 _481 = sphereTexture.sample(sphereSampler, select(in.in_var_TEXCOORD3, in.in_var_TEXCOORD1, bool2(_477)));
        float4 _485 = toonTexture.sample(toonSampler, float2(0.5, 0.980000019073486328125));
        float3 _486 = _485.xyz;
        bool _493;
        if (Material.switches.w > 1.5)
        {
            _493 = Material.switches.w < 2.5;
        }
        else
        {
            _493 = false;
        }
        if (_493)
        {
            float _505;
            if (Material.switches.x > 0.5)
            {
                _505 = Material.color.w * _468.w;
            }
            else
            {
                _505 = Material.color.w;
            }
            if (_505 < 0.300000011920928955078125)
            {
                discard_fragment();
            }
            _7006 = float4(0.0);
            break;
        }
        bool _513;
        if (Material.switches.w > 0.5)
        {
            _513 = Material.switches.w < 1.5;
        }
        else
        {
            _513 = false;
        }
        if (_513)
        {
            float3 _519 = Material.color.xyz * 0.5;
            float3 _531;
            float _532;
            if (Material.switches.x > 0.5)
            {
                _531 = _519 * _468.xyz;
                _532 = Material.color.w * _468.w;
            }
            else
            {
                _531 = _519;
                _532 = Material.color.w;
            }
            if (_532 < 0.0039215688593685626983642578125)
            {
                discard_fragment();
            }
            _7006 = float4(mix(Material.edgeColor.xyz, _531, float3(Material.extra.w)), _532);
            break;
        }
        if (Material.switches.z > 0.5)
        {
            if (Material.lookData[14].z > 0.5)
            {
                discard_fragment();
            }
            if (Material.lookData[16].y > 0.5)
            {
                float _571;
                if (Material.switches.x > 0.5)
                {
                    _571 = _468.w;
                }
                else
                {
                    _571 = 1.0;
                }
                _7006 = float4(mix(float3(1.0), Material.shadowColor.xyz, float3(Material.shade.z * _571)), 1.0);
                break;
            }
            float3 _585 = fast::normalize(Material.toLight.xyz);
            float3 _586 = fast::normalize(in.in_var_TEXCOORD5);
            float3 _587 = fast::normalize(in.in_var_TEXCOORD6);
            float3 _591 = Material.eyeTime.xyz - in.in_var_TEXCOORD6;
            float2 _696;
            if (Material.lookData[62].y > 0.0)
            {
                float2 _612 = in.in_var_TEXCOORD0 - float2(Material.lookData[67].x, Material.lookData[67].y);
                float2 _620;
                if (Material.lookData[67].w > 1.5)
                {
                    _620 = float2(Material.lookData[68].x, Material.lookData[68].y);
                }
                else
                {
                    _620 = float2(1.0 - Material.lookData[67].x, Material.lookData[67].y);
                }
                float2 _621 = in.in_var_TEXCOORD0 - _620;
                bool _628;
                if (Material.lookData[67].w > 0.5)
                {
                    _628 = dot(_621, _621) < dot(_612, _612);
                }
                else
                {
                    _628 = false;
                }
                float2 _632 = select(_612, _621, bool2(_628)) / float2(Material.lookData[67].z);
                float3 _639 = _587 - Material.headFront.xyz;
                float3 _640 = dfdx(_591);
                float3 _641 = dfdy(_591);
                float3 _654 = (cross(_641, _586) * dfdx(in.in_var_TEXCOORD0).x) + (cross(_586, _640) * dfdy(in.in_var_TEXCOORD0).x);
                float3 _661 = dfdx(_591);
                float3 _662 = dfdy(_591);
                float3 _675 = (cross(_662, _586) * dfdx(in.in_var_TEXCOORD0).y) + (cross(_586, _661) * dfdy(in.in_var_TEXCOORD0).y);
                float2 _687 = float2(dot(_639, _654 * (((dot(_586, cross(_640, _641)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_654, _654) + 9.9999999600419720025001879548654e-13))), dot(_639, _675 * (((dot(_586, cross(_661, _662)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_675, _675) + 9.9999999600419720025001879548654e-13)))) * ((Material.lookData[62].y * 4.0) / precise::max(dot(_586, _587), 0.3499999940395355224609375));
                _696 = in.in_var_TEXCOORD0 - ((_687 * precise::min(1.0, 0.5 / precise::max(length(_687), 9.9999997473787516355514526367188e-05))) * (Material.lookData[67].z * fast::clamp(1.0 - dot(_632, _632), 0.0, 1.0)));
            }
            else
            {
                _696 = in.in_var_TEXCOORD0;
            }
            float2 _722;
            if (Material.lookData[62].z > 0.0)
            {
                float _705 = (Material.eyeTime.w * 6.283185482025146484375) * Material.lookData[62].w;
                _722 = _696 + (float2(sin(_705 + (_696.y * 9.0)), cos((_705 * 1.37000000476837158203125) + (_696.x * 7.0))) * ((0.0199999995529651641845703125 * Material.lookData[62].z) * Material.lookData[67].z));
            }
            else
            {
                _722 = _696;
            }
            bool _725 = Material.lookData[73].y > 0.5;
            float4 _733;
)msl")
        + std::string(R"msl(            if (_725)
            {
                _733 = lookImage_mask_texture.sample(lookSampler_mask_texture, _722);
            }
            else
            {
                _733 = float4(1.0);
            }
            float4 _744;
            if (Material.lookData[73].z > 0.5)
            {
                _744 = lookImage_mask2_texture.sample(lookSampler_mask2_texture, _722);
            }
            else
            {
                _744 = float4(1.0);
            }
            bool _753;
            if (Material.lookData[72].y > 0.5)
            {
                _753 = Material.lookData[26].y > 0.0;
            }
            else
            {
                _753 = false;
            }
            float3 _826;
            if (_753)
            {
                float4 _759 = lookImage_normal_texture.sample(lookSampler_normal_texture, _722);
                float3 _766 = ((_759.xyz * 2.0) - float3(1.0)) * float3(Material.lookData[26].y, Material.lookData[26].y, 1.0);
                float3 _775;
                if (Material.lookData[26].z > 0.5)
                {
                    float3 _774 = _766;
                    _774.y = -_766.y;
                    _775 = _774;
                }
                else
                {
                    _775 = _766;
                }
                float3 _780 = dfdx(_591);
                float3 _781 = dfdy(_591);
                float3 _794 = (cross(_781, _586) * dfdx(_722).x) + (cross(_586, _780) * dfdy(_722).x);
                float3 _800 = dfdx(_591);
                float3 _801 = dfdy(_591);
                float3 _814 = (cross(_801, _586) * dfdx(_722).y) + (cross(_586, _800) * dfdy(_722).y);
                _826 = fast::normalize((((_794 * (((dot(_586, cross(_780, _781)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_794, _794) + 9.9999999600419720025001879548654e-13))) * _775.x) - ((_814 * (((dot(_586, cross(_800, _801)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_814, _814) + 9.9999999600419720025001879548654e-13))) * _775.y)) + (_586 * precise::max(_775.z, 0.0500000007450580596923828125)));
            }
            else
            {
                _826 = _586;
            }
            bool _835;
            if (Material.lookData[72].z > 0.5)
            {
                _835 = Material.lookData[26].w > 0.0;
            }
            else
            {
                _835 = false;
            }
            float3 _911;
            if (_835)
            {
                float4 _844 = lookImage_detail_texture.sample(lookSampler_detail_texture, (_722 * Material.lookData[27].x));
                float3 _851 = ((_844.xyz * 2.0) - float3(1.0)) * float3(Material.lookData[26].w, Material.lookData[26].w, 1.0);
                float3 _860;
                if (Material.lookData[26].z > 0.5)
                {
                    float3 _859 = _851;
                    _859.y = -_851.y;
                    _860 = _859;
                }
                else
                {
                    _860 = _851;
                }
                float3 _865 = dfdx(_591);
                float3 _866 = dfdy(_591);
                float3 _879 = (cross(_866, _826) * dfdx(_722).x) + (cross(_826, _865) * dfdy(_722).x);
                float3 _885 = dfdx(_591);
                float3 _886 = dfdy(_591);
                float3 _899 = (cross(_886, _826) * dfdx(_722).y) + (cross(_826, _885) * dfdy(_722).y);
                _911 = fast::normalize((((_879 * (((dot(_826, cross(_865, _866)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_879, _879) + 9.9999999600419720025001879548654e-13))) * _860.x) - ((_899 * (((dot(_826, cross(_885, _886)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_899, _899) + 9.9999999600419720025001879548654e-13))) * _860.y)) + (_826 * precise::max(_860.z, 0.0500000007450580596923828125)));
            }
            else
            {
                _911 = _826;
            }
            float3 _916 = fast::normalize(mix(_911, _585, float3(Material.extra.z)));
            float _918 = fast::clamp(dot(_916, _587), 0.0, 1.0);
            float _926 = dot(_916, Material.cameraUp.xyz);
            float2 _927 = float2(dot(_916, Material.cameraRight.xyz), _926);
            float4 _931 = baseTexture.sample(baseSampler, _722);
            float4 _940;
            if (Material.switches.x > 0.5)
            {
                _940 = Material.color * _931;
            }
            else
            {
                _940 = Material.color;
            }
            float4 _970;
            if (_477)
            {
                _970 = _940 * _481;
            }
            else
            {
                float4 _968;
                if (Material.switches.y > 1.5)
                {
                    float3 _966 = _940.xyz + (_481.xyz * Material.shine.w);
                    _968 = float4(_966.x, _966.y, _966.z, _940.w);
                }
                else
                {
                    float4 _960;
                    if (Material.switches.y > 0.5)
                    {
                        float3 _958 = _940.xyz * mix(float3(1.0), _481.xyz, float3(fast::clamp(Material.shine.w, 0.0, 1.0)));
                        _960 = float4(_958.x, _958.y, _958.z, _940.w);
                    }
                    else
                    {
                        _960 = _940;
                    }
                    _968 = _960;
                }
                _970 = _968;
            }
            float4 _1013;
            if (Material.lookData[42].y > 0.0)
            {
                float _984;
                if (Material.lookData[42].z > 0.5)
                {
                    _984 = _591.y;
                }
                else
                {
                    _984 = _722.y;
                }
                float _990 = Material.lookData[43].x - Material.lookData[42].w;
                float _995 = fast::clamp((_984 - Material.lookData[42].w) / ((abs(_990) < 0.001000000047497451305389404296875) ? 0.001000000047497451305389404296875 : _990), 0.0, 1.0);
                float3 _1011 = _970.xyz * mix(float3(1.0), mix(Material.lookData[44].xyz, Material.lookData[45].xyz, float3((_995 * _995) * (3.0 - (2.0 * _995)))), float3(Material.lookData[42].y));
                _1013 = float4(_1011.x, _1011.y, _1011.z, _970.w);
            }
            else
            {
                _1013 = _970;
            }
            float4 _1118;
            if (Material.lookData[27].y > 0.0)
            {
                float2 _1021 = _722 * Material.lookData[27].z;
                float _1022 = _1021.x;
                float _1024 = _1021.y;
                float2 _1031 = fract(_1021) - float2(0.5);
                float _1041 = cos(_1031.x * 3.141590118408203125);
                float _1044 = cos(_1031.y * 3.141590118408203125);
                float2 _1052 = floor(_1021);
                float _1056 = floor((_1052.x * 10.0) + 0.5);
                float _1061 = _1056 - (floor((_1056 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1065 = floor((_1052.y * 10.0) + 0.5);
                float _1073 = ((34.0 * _1061) + 1.0) * _1061;
                float _1079 = (_1073 - (floor((_1073 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1065 - (floor((_1065 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1084 = _1079 - (floor((_1079 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1087 = ((34.0 * _1084) + 1.0) * _1084;
                float _1093 = (_1087 - (floor((_1087 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1061;
                float _1098 = _1093 - (floor((_1093 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1101 = ((34.0 * _1098) + 1.0) * _1098;
                float3 _1116 = _1013.xyz * (1.0 - (((((0.550000011920928955078125 - (0.449999988079071044921875 * mix(_1041 * (0.699999988079071044921875 + (0.300000011920928955078125 * _1044)), _1044 * (0.699999988079071044921875 + (0.300000011920928955078125 * _1041)), float(fract((floor(_1022) + floor(_1024)) * 0.5) < 0.25)))) + ((_1101 - (floor((_1101 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00034602076630108058452606201171875)) * 0.5) * Material.lookData[27].y) * fast::clamp(1.60000002384185791015625 - (2.0 * precise::max(fwidth(_1022), fwidth(_1024))), 0.0, 1.0)));
                _1118 = float4(_1116.x, _1116.y, _1116.z, _1013.w);
            }
            else
            {
                _1118 = _1013;
            }
            bool _1121 = Material.lookData[50].z > 0.0;
            bool _1127;
            if (_1121)
            {
                _1127 = Material.lookData[74].y < 0.5;
            }
            else
            {
                _1127 = false;
            }
            float4 _1140;
            if (_1127)
            {
                float3 _1138 = _1118.xyz * mix(float3(1.0), Material.lookData[51].xyz, float3(Material.lookData[50].z * _744.z));
                _1140 = float4(_1138.x, _1138.y, _1138.z, _1118.w);
            }
            else
            {
                _1140 = _1118;
            }
            bool _1146;
            if (_1121)
            {
                _1146 = Material.lookData[74].y > 0.5;
            }
            else
            {
                _1146 = false;
            }
            float4 _1159;
            if (_1146)
            {
                float3 _1157 = _1140.xyz * mix(float3(1.0), Material.lookData[51].xyz, float3(Material.lookData[50].z * _744.z));
                _1159 = float4(_1157.x, _1157.y, _1157.z, _1140.w);
            }
            else
            {
                _1159 = _1140;
            }
            float4 _1182;
            if (Material.lookData[55].x > 0.0)
            {
                float3 _1180 = mix(_1159.xyz, mix(Material.lookData[56].xyz, _1159.xyz * ((Material.lookData[56].xyz * 0.449999988079071044921875) + float3(0.550000011920928955078125)), float3(powr(_918 + 9.9999997473787516355514526367188e-05, Material.lookData[57].x) * 0.800000011920928955078125)), float3(Material.lookData[55].x));
                _1182 = float4(_1180.x, _1180.y, _1180.z, _1159.w);
            }
            else
            {
                _1182 = _1159;
            }
            bool _1185 = Material.lookData[50].x > 0.0;
            float4 _1195;
            if (_1185)
            {
                float3 _1193 = _1182.xyz * mix(float3(1.0), float3(0.86000001430511474609375, 0.829999983310699462890625, 0.819999992847442626953125), float3(Material.lookData[50].x * _733.x));
                _1195 = float4(_1193.x, _1193.y, _1193.z, _1182.w);
            }
            else
            {
                _1195 = _1182;
            }
            float _1196 = dot(_916, _585);
            float _1198 = (_1196 * 0.5) + 0.5;
            bool _1201 = Material.lookData[74].z > 0.5;
            bool _1207;
            if (_1201)
            {
                _1207 = Material.lookData[68].z > 0.0;
            }
            else
            {
                _1207 = false;
            }
            float _1265;
            if (_1207)
            {
                float4 _1213 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, _722);
                float4 _1221 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, float2(1.0 - _722.x, _722.y));
                float _1222 = _1213.x;
                float _1224 = precise::max(_1222, _1213.y);
                float _1253;
                if (Material.lookData[68].w > 4.5)
                {
                    _1253 = precise::max(_1224, precise::max(_1221.x, _1221.y));
                }
                else
                {
                    float _1248;
                    if (Material.lookData[68].w > 3.5)
                    {
                        _1248 = precise::max(_1213.w, _1221.w);
                    }
                    else
                    {
                        bool _1239;
)msl")
        + std::string(R"msl(                        if (Material.lookData[68].w > 0.5)
                        {
                            _1239 = Material.lookData[68].w < 1.5;
                        }
                        else
                        {
                            _1239 = false;
                        }
                        float _1244;
                        if (_1239)
                        {
                            _1244 = precise::max(_1222, _1221.x);
                        }
                        else
                        {
                            _1244 = _1224;
                        }
                        _1248 = _1244;
                    }
                    _1253 = _1248;
                }
                float _1264;
                if (Material.lookData[70].y > 0.5)
                {
                    _1264 = Material.lookData[68].z * fast::clamp(_1253 * 40.0, 0.0, 1.0);
                }
                else
                {
                    _1264 = Material.lookData[68].z;
                }
                _1265 = _1264;
            }
            else
            {
                _1265 = 0.0;
            }
            float _1291;
            if (Material.lookData[24].z > 0.0)
            {
                _1291 = mix(Material.shade.y, Material.lookData[23].y, (fast::clamp(1.10000002384185791015625 - ((length(fwidth(_916)) / precise::max(length(fwidth(_591)), 9.9999997473787516355514526367188e-06)) * 0.300000011920928955078125), 0.0, 1.0) * Material.lookData[24].z) * (1.0 - (_1265 * Material.lookData[70].z)));
            }
            else
            {
                _1291 = Material.shade.y;
            }
            float _1783;
            if (Material.lookData[24].x > 0.0)
            {
                float2 _1299 = _722 * Material.lookData[24].y;
                float2 _1300 = _1299 + float2(3.099999904632568359375, 7.69999980926513671875);
                float2 _1301 = floor(_1300);
                float2 _1302 = _1300 - _1301;
                float2 _1306 = (_1302 * _1302) * (float2(3.0) - (_1302 * 2.0));
                float _1310 = floor((_1301.x * 10.0) + 0.5);
                float _1315 = _1310 - (floor((_1310 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1319 = floor((_1301.y * 10.0) + 0.5);
                float _1327 = ((34.0 * _1315) + 1.0) * _1315;
                float _1333 = (_1327 - (floor((_1327 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1319 - (floor((_1319 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1338 = _1333 - (floor((_1333 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1341 = ((34.0 * _1338) + 1.0) * _1338;
                float _1347 = (_1341 - (floor((_1341 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1315;
                float _1352 = _1347 - (floor((_1347 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1355 = ((34.0 * _1352) + 1.0) * _1352;
                float2 _1362 = _1301 + float2(1.0, 0.0);
                float _1366 = floor((_1362.x * 10.0) + 0.5);
                float _1371 = _1366 - (floor((_1366 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1375 = floor((_1362.y * 10.0) + 0.5);
                float _1383 = ((34.0 * _1371) + 1.0) * _1371;
                float _1389 = (_1383 - (floor((_1383 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1375 - (floor((_1375 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1394 = _1389 - (floor((_1389 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1397 = ((34.0 * _1394) + 1.0) * _1394;
                float _1403 = (_1397 - (floor((_1397 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1371;
                float _1408 = _1403 - (floor((_1403 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1411 = ((34.0 * _1408) + 1.0) * _1408;
                float _1418 = _1306.x;
                float2 _1420 = _1301 + float2(0.0, 1.0);
                float _1424 = floor((_1420.x * 10.0) + 0.5);
                float _1429 = _1424 - (floor((_1424 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1433 = floor((_1420.y * 10.0) + 0.5);
                float _1441 = ((34.0 * _1429) + 1.0) * _1429;
                float _1447 = (_1441 - (floor((_1441 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1433 - (floor((_1433 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1452 = _1447 - (floor((_1447 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1455 = ((34.0 * _1452) + 1.0) * _1452;
                float _1461 = (_1455 - (floor((_1455 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1429;
                float _1466 = _1461 - (floor((_1461 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1469 = ((34.0 * _1466) + 1.0) * _1466;
                float2 _1476 = _1301 + float2(1.0);
                float _1480 = floor((_1476.x * 10.0) + 0.5);
                float _1485 = _1480 - (floor((_1480 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1489 = floor((_1476.y * 10.0) + 0.5);
                float _1497 = ((34.0 * _1485) + 1.0) * _1485;
                float _1503 = (_1497 - (floor((_1497 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1489 - (floor((_1489 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1508 = _1503 - (floor((_1503 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1511 = ((34.0 * _1508) + 1.0) * _1508;
                float _1517 = (_1511 - (floor((_1511 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1485;
                float _1522 = _1517 - (floor((_1517 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1525 = ((34.0 * _1522) + 1.0) * _1522;
                float2 _1537 = (_1299 * 2.7000000476837158203125) + float2(5.30000019073486328125, 2.900000095367431640625);
                float2 _1538 = floor(_1537);
                float2 _1539 = _1537 - _1538;
                float2 _1543 = (_1539 * _1539) * (float2(3.0) - (_1539 * 2.0));
                float _1547 = floor((_1538.x * 10.0) + 0.5);
                float _1552 = _1547 - (floor((_1547 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1556 = floor((_1538.y * 10.0) + 0.5);
                float _1564 = ((34.0 * _1552) + 1.0) * _1552;
                float _1570 = (_1564 - (floor((_1564 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1556 - (floor((_1556 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1575 = _1570 - (floor((_1570 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1578 = ((34.0 * _1575) + 1.0) * _1575;
                float _1584 = (_1578 - (floor((_1578 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1552;
                float _1589 = _1584 - (floor((_1584 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1592 = ((34.0 * _1589) + 1.0) * _1589;
                float2 _1599 = _1538 + float2(1.0, 0.0);
                float _1603 = floor((_1599.x * 10.0) + 0.5);
                float _1608 = _1603 - (floor((_1603 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1612 = floor((_1599.y * 10.0) + 0.5);
                float _1620 = ((34.0 * _1608) + 1.0) * _1608;
                float _1626 = (_1620 - (floor((_1620 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1612 - (floor((_1612 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1631 = _1626 - (floor((_1626 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1634 = ((34.0 * _1631) + 1.0) * _1631;
                float _1640 = (_1634 - (floor((_1634 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1608;
                float _1645 = _1640 - (floor((_1640 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1648 = ((34.0 * _1645) + 1.0) * _1645;
                float _1655 = _1543.x;
                float2 _1657 = _1538 + float2(0.0, 1.0);
                float _1661 = floor((_1657.x * 10.0) + 0.5);
                float _1666 = _1661 - (floor((_1661 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1670 = floor((_1657.y * 10.0) + 0.5);
                float _1678 = ((34.0 * _1666) + 1.0) * _1666;
                float _1684 = (_1678 - (floor((_1678 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1670 - (floor((_1670 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1689 = _1684 - (floor((_1684 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1692 = ((34.0 * _1689) + 1.0) * _1689;
                float _1698 = (_1692 - (floor((_1692 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1666;
                float _1703 = _1698 - (floor((_1698 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1706 = ((34.0 * _1703) + 1.0) * _1703;
                float2 _1713 = _1538 + float2(1.0);
                float _1717 = floor((_1713.x * 10.0) + 0.5);
                float _1722 = _1717 - (floor((_1717 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1726 = floor((_1713.y * 10.0) + 0.5);
                float _1734 = ((34.0 * _1722) + 1.0) * _1722;
                float _1740 = (_1734 - (floor((_1734 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1726 - (floor((_1726 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1745 = _1740 - (floor((_1740 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1748 = ((34.0 * _1745) + 1.0) * _1745;
                float _1754 = (_1748 - (floor((_1748 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1722;
                float _1759 = _1754 - (floor((_1754 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1762 = ((34.0 * _1759) + 1.0) * _1759;
                float _1775 = ((mix(mix((_1355 - (floor((_1355 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_1411 - (floor((_1411 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1418), mix((_1469 - (floor((_1469 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_1525 - (floor((_1525 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1418), _1306.y) * 0.64999997615814208984375) + (mix(mix((_1592 - (floor((_1592 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_1648 - (floor((_1648 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1655), mix((_1706 - (floor((_1706 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_1762 - (floor((_1762 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1655), _1543.y) * 0.3499999940395355224609375)) - (Material.lookData[24].x * 0.579999983310699462890625);
                _1783 = mix(1.0, smoothstep(0.0, 1.0, fast::clamp((_1775 * 4.0) + 0.5, 0.0, 1.0)), fast::clamp(Material.lookData[24].x * 4.0, 0.0, 1.0));
            }
            else
            {
                _1783 = 1.0;
            }
            float _2272;
            if (Material.lookData[23].z > 0.0)
            {
                float2 _1791 = _722 * Material.lookData[23].w;
                float2 _1792 = floor(_1791);
                float2 _1793 = _1791 - _1792;
                float2 _1797 = (_1793 * _1793) * (float2(3.0) - (_1793 * 2.0));
)msl")
        + std::string(R"msl(                float _1801 = floor((_1792.x * 10.0) + 0.5);
                float _1806 = _1801 - (floor((_1801 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1810 = floor((_1792.y * 10.0) + 0.5);
                float _1818 = ((34.0 * _1806) + 1.0) * _1806;
                float _1824 = (_1818 - (floor((_1818 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1810 - (floor((_1810 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1829 = _1824 - (floor((_1824 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1832 = ((34.0 * _1829) + 1.0) * _1829;
                float _1838 = (_1832 - (floor((_1832 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1806;
                float _1843 = _1838 - (floor((_1838 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1846 = ((34.0 * _1843) + 1.0) * _1843;
                float2 _1853 = _1792 + float2(1.0, 0.0);
                float _1857 = floor((_1853.x * 10.0) + 0.5);
                float _1862 = _1857 - (floor((_1857 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1866 = floor((_1853.y * 10.0) + 0.5);
                float _1874 = ((34.0 * _1862) + 1.0) * _1862;
                float _1880 = (_1874 - (floor((_1874 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1866 - (floor((_1866 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1885 = _1880 - (floor((_1880 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1888 = ((34.0 * _1885) + 1.0) * _1885;
                float _1894 = (_1888 - (floor((_1888 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1862;
                float _1899 = _1894 - (floor((_1894 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1902 = ((34.0 * _1899) + 1.0) * _1899;
                float _1909 = _1797.x;
                float2 _1911 = _1792 + float2(0.0, 1.0);
                float _1915 = floor((_1911.x * 10.0) + 0.5);
                float _1920 = _1915 - (floor((_1915 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1924 = floor((_1911.y * 10.0) + 0.5);
                float _1932 = ((34.0 * _1920) + 1.0) * _1920;
                float _1938 = (_1932 - (floor((_1932 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1924 - (floor((_1924 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1943 = _1938 - (floor((_1938 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1946 = ((34.0 * _1943) + 1.0) * _1943;
                float _1952 = (_1946 - (floor((_1946 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1920;
                float _1957 = _1952 - (floor((_1952 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1960 = ((34.0 * _1957) + 1.0) * _1957;
                float2 _1967 = _1792 + float2(1.0);
                float _1971 = floor((_1967.x * 10.0) + 0.5);
                float _1976 = _1971 - (floor((_1971 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _1980 = floor((_1967.y * 10.0) + 0.5);
                float _1988 = ((34.0 * _1976) + 1.0) * _1976;
                float _1994 = (_1988 - (floor((_1988 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_1980 - (floor((_1980 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _1999 = _1994 - (floor((_1994 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2002 = ((34.0 * _1999) + 1.0) * _1999;
                float _2008 = (_2002 - (floor((_2002 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _1976;
                float _2013 = _2008 - (floor((_2008 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2016 = ((34.0 * _2013) + 1.0) * _2013;
                float2 _2028 = (_1791 * 2.2999999523162841796875) + float2(5.19999980926513671875, 1.2999999523162841796875);
                float2 _2029 = floor(_2028);
                float2 _2030 = _2028 - _2029;
                float2 _2034 = (_2030 * _2030) * (float2(3.0) - (_2030 * 2.0));
                float _2038 = floor((_2029.x * 10.0) + 0.5);
                float _2043 = _2038 - (floor((_2038 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2047 = floor((_2029.y * 10.0) + 0.5);
                float _2055 = ((34.0 * _2043) + 1.0) * _2043;
                float _2061 = (_2055 - (floor((_2055 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2047 - (floor((_2047 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2066 = _2061 - (floor((_2061 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2069 = ((34.0 * _2066) + 1.0) * _2066;
                float _2075 = (_2069 - (floor((_2069 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2043;
                float _2080 = _2075 - (floor((_2075 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2083 = ((34.0 * _2080) + 1.0) * _2080;
                float2 _2090 = _2029 + float2(1.0, 0.0);
                float _2094 = floor((_2090.x * 10.0) + 0.5);
                float _2099 = _2094 - (floor((_2094 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2103 = floor((_2090.y * 10.0) + 0.5);
                float _2111 = ((34.0 * _2099) + 1.0) * _2099;
                float _2117 = (_2111 - (floor((_2111 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2103 - (floor((_2103 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2122 = _2117 - (floor((_2117 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2125 = ((34.0 * _2122) + 1.0) * _2122;
                float _2131 = (_2125 - (floor((_2125 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2099;
                float _2136 = _2131 - (floor((_2131 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2139 = ((34.0 * _2136) + 1.0) * _2136;
                float _2146 = _2034.x;
                float2 _2148 = _2029 + float2(0.0, 1.0);
                float _2152 = floor((_2148.x * 10.0) + 0.5);
                float _2157 = _2152 - (floor((_2152 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2161 = floor((_2148.y * 10.0) + 0.5);
                float _2169 = ((34.0 * _2157) + 1.0) * _2157;
                float _2175 = (_2169 - (floor((_2169 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2161 - (floor((_2161 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2180 = _2175 - (floor((_2175 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2183 = ((34.0 * _2180) + 1.0) * _2180;
                float _2189 = (_2183 - (floor((_2183 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2157;
                float _2194 = _2189 - (floor((_2189 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2197 = ((34.0 * _2194) + 1.0) * _2194;
                float2 _2204 = _2029 + float2(1.0);
                float _2208 = floor((_2204.x * 10.0) + 0.5);
                float _2213 = _2208 - (floor((_2208 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2217 = floor((_2204.y * 10.0) + 0.5);
                float _2225 = ((34.0 * _2213) + 1.0) * _2213;
                float _2231 = (_2225 - (floor((_2225 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_2217 - (floor((_2217 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _2236 = _2231 - (floor((_2231 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2239 = ((34.0 * _2236) + 1.0) * _2236;
                float _2245 = (_2239 - (floor((_2239 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _2213;
                float _2250 = _2245 - (floor((_2245 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _2253 = ((34.0 * _2250) + 1.0) * _2250;
                float _2267 = ((mix(mix((_1846 - (floor((_1846 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_1902 - (floor((_1902 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1909), mix((_1960 - (floor((_1960 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_2016 - (floor((_2016 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _1909), _1797.y) * 0.699999988079071044921875) + (mix(mix((_2083 - (floor((_2083 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_2139 - (floor((_2139 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _2146), mix((_2197 - (floor((_2197 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_2253 - (floor((_2253 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, _2146), _2034.y) * 0.300000011920928955078125)) - 0.36000001430511474609375;
                _2272 = mix(_1291, Material.lookData[23].y, fast::clamp(_2267 * 3.599999904632568359375, 0.0, 1.0) * Material.lookData[23].z);
            }
            else
            {
                _2272 = _1291;
            }
            float _2286;
            if (Material.lookData[71].w > 0.5)
            {
                _2286 = mix(_2272, Material.lookData[23].y, lookImage_soft_texture.sample(lookSampler_soft_texture, _722).x);
            }
            else
            {
                _2286 = _2272;
            }
            bool _2292;
            if (_1201)
            {
                _2292 = Material.lookData[68].z > 0.0;
            }
            else
            {
                _2292 = false;
            }
            float _2736;
            if (_2292)
            {
                float4 _2307 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, _722);
                float2 _2313 = float2(1.0 - _722.x, _722.y);
                float4 _2315 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, _2313);
                float _2316 = _2307.x;
                float _2318 = precise::max(_2316, _2307.y);
                float4 _2469;
                float4 _2470;
                if (Material.lookData[70].w > 0.0)
                {
                    float _2326 = precise::min(0.02999999932944774627685546875 + (_2286 * 0.17499999701976776123046875), 0.100000001490116119384765625);
                    float _2329 = _2286 * _2286;
                    float _2332 = 1.0 / ((0.01200000010430812835693359375 + (_2286 * 0.1500000059604644775390625)) + (10.0 * _2329));
                    float4 _2336;
                    float4 _2339;
                    _2336 = float4(0.001000000047497451305389404296875);
                    _2339 = _2307 * 0.001000000047497451305389404296875;
                    float4 _2337;
                    float4 _2340;
                    for (int _2341 = 0; _2341 < 40; _2336 = _2337, _2339 = _2340, _2341++)
                    {
                        float _2346 = float(_2341);
                        float _2347 = _2346 + 0.5;
                        float _2349 = _2346 * 2.399960041046142578125;
                        float _2359 = _2326 * 0.0949999988079071044921875;
                        float4 _2363 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, (_722 + (float2(cos(_2349), sin(_2349)) * (sqrt(_2347 * 0.02500000037252902984619140625) * _2326))), gradient2d(float2(_2359, 0.0), float2(0.0, _2359)));
                        float4 _2365 = (_2363 - _2307) * _2332;
                        float4 _2369 = fast::clamp(float4(1.0) - ((_2365 * _2365) * 0.25), float4(0.0), float4(1.0));
)msl")
        + std::string(R"msl(                        bool _2376;
                        if (Material.lookData[68].w > 3.5)
                        {
                            _2376 = Material.lookData[68].w < 4.5;
                        }
                        else
                        {
                            _2376 = false;
                        }
                        float _2386;
                        if (_2376)
                        {
                            _2386 = _2363.w;
                        }
                        else
                        {
                            _2386 = precise::max(precise::max(_2363.x, _2363.y), _2363.z);
                        }
                        float4 _2393 = _2369 * (_2369 * (exp(_2347 * (-0.0500000007450580596923828125)) * fast::clamp(_2386 * 40.0, 0.0, 1.0)));
                        _2340 = _2339 + (_2363 * _2393);
                        _2337 = _2336 + _2393;
                    }
                    float4 _2396;
                    float4 _2399;
                    _2396 = float4(0.001000000047497451305389404296875);
                    _2399 = _2315 * 0.001000000047497451305389404296875;
                    float4 _2397;
                    float4 _2400;
                    for (int _2401 = 0; _2401 < 40; _2396 = _2397, _2399 = _2400, _2401++)
                    {
                        float _2406 = float(_2401);
                        float _2407 = _2406 + 0.5;
                        float _2409 = _2406 * 2.399960041046142578125;
                        float _2419 = _2326 * 0.0949999988079071044921875;
                        float4 _2423 = lookImage_sdf_texture.sample(lookSampler_sdf_texture, (_2313 + (float2(cos(_2409), sin(_2409)) * (sqrt(_2407 * 0.02500000037252902984619140625) * _2326))), gradient2d(float2(_2419, 0.0), float2(0.0, _2419)));
                        float4 _2425 = (_2423 - _2315) * _2332;
                        float4 _2429 = fast::clamp(float4(1.0) - ((_2425 * _2425) * 0.25), float4(0.0), float4(1.0));
                        bool _2436;
                        if (Material.lookData[68].w > 3.5)
                        {
                            _2436 = Material.lookData[68].w < 4.5;
                        }
                        else
                        {
                            _2436 = false;
                        }
                        float _2446;
                        if (_2436)
                        {
                            _2446 = _2423.w;
                        }
                        else
                        {
                            _2446 = precise::max(precise::max(_2423.x, _2423.y), _2423.z);
                        }
                        float4 _2453 = _2429 * (_2429 * (exp(_2407 * (-0.0500000007450580596923828125)) * fast::clamp(_2446 * 40.0, 0.0, 1.0)));
                        _2400 = _2399 + (_2423 * _2453);
                        _2397 = _2396 + _2453;
                    }
                    float4 _2459 = float4((0.006000000052154064178466796875 + (50.0 * (_2329 * _2286))) * Material.lookData[70].w);
                    float4 _2462 = -_2459;
                    _2469 = _2315 + fast::clamp((_2399 / _2396) - _2315, _2462, _2459);
                    _2470 = _2307 + fast::clamp((_2339 / _2336) - _2307, _2462, _2459);
                }
                else
                {
                    _2469 = _2315;
                    _2470 = _2307;
                }
                float _2471 = dot(_585, Material.headUp.xyz);
                float _2472 = dot(_585, Material.headRight.xyz);
                float _2478 = fast::clamp(((_2472 / Material.lookData[69].w) * 0.5) + 0.5, 0.0, 1.0);
                float _2485;
                if (Material.lookData[69].y > 0.5)
                {
                    _2485 = 1.0 - _2478;
                }
                else
                {
                    _2485 = _2478;
                }
                float _2545;
                float _2546;
                float _2547;
                if (Material.lookData[68].w > 4.5)
                {
                    _2545 = precise::max(_2318, precise::max(_2315.x, _2315.y));
                    _2546 = (_2469.x + _2469.y) * 0.5;
                    _2547 = (_2470.x + _2470.y) * 0.5;
                }
                else
                {
                    float _2532;
                    float _2533;
                    float _2534;
                    if (Material.lookData[68].w > 3.5)
                    {
                        _2532 = precise::max(_2307.w, _2315.w);
                        _2533 = _2469.w;
                        _2534 = _2470.w;
                    }
                    else
                    {
                        float _2524;
                        float _2525;
                        float _2526;
                        if (Material.lookData[68].w > 2.5)
                        {
                            float _2521 = fast::clamp((dot(_591 - Material.headCenter.xyz, Material.headRight.xyz) * 20.0) + 0.5, 0.0, 1.0);
                            _2524 = _2318;
                            _2525 = mix(_2470.y, _2470.x, _2521);
                            _2526 = mix(_2470.x, _2470.y, _2521);
                        }
                        else
                        {
                            bool _2506;
                            if (Material.lookData[68].w > 0.5)
                            {
                                _2506 = Material.lookData[68].w < 1.5;
                            }
                            else
                            {
                                _2506 = false;
                            }
                            float _2512;
                            float _2513;
                            if (_2506)
                            {
                                _2512 = precise::max(_2316, _2315.x);
                                _2513 = _2469.x;
                            }
                            else
                            {
                                _2512 = _2318;
                                _2513 = _2470.y;
                            }
                            _2524 = _2512;
                            _2525 = _2513;
                            _2526 = _2470.x;
                        }
                        _2532 = _2524;
                        _2533 = _2525;
                        _2534 = _2526;
                    }
                    _2545 = _2532;
                    _2546 = _2533;
                    _2547 = _2534;
                }
                bool _2550 = Material.lookData[69].x > 1.5;
                float _2568;
                if (_2550)
                {
                    _2568 = acos(fast::clamp((2.0 * _2547) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                }
                else
                {
                    float _2562;
                    if (Material.lookData[69].x > 0.5)
                    {
                        _2562 = acos(fast::clamp(1.0 - (2.0 * _2547), -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        _2562 = _2547;
                    }
                    _2568 = _2562;
                }
                float _2569 = _2568 * 40.0;
                float _2595;
                if (_2550)
                {
                    _2595 = acos(fast::clamp((2.0 * _2546) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                }
                else
                {
                    float _2589;
                    if (Material.lookData[69].x > 0.5)
                    {
                        _2589 = acos(fast::clamp(1.0 - (2.0 * _2546), -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        _2589 = _2546;
                    }
                    _2595 = _2589;
                }
                float _2596 = _2595 * 40.0;
                float3 _2607 = _585 - (Material.headUp.xyz * _2471);
                float _2608 = length(_2607);
                float _2621 = (mix((_2568 + (0.5 * fast::clamp(_2569 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _2569, 0.0, 1.0)), (_2595 + (0.5 * fast::clamp(_2596 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _2596, 0.0, 1.0)), _2485) - ((acos(fast::clamp(dot(_2607, Material.headFront.xyz) / precise::max(_2608, 9.9999997473787516355514526367188e-05), -1.0, 1.0)) * 0.3183098733425140380859375) * fast::clamp(_2608 * 20.0, 0.0, 1.0))) - Material.lookData[69].z;
                float _2718;
                if (Material.lookData[70].x > 0.0)
                {
                    bool _2631;
                    if (Material.lookData[68].w > 1.5)
                    {
                        _2631 = Material.lookData[68].w < 2.5;
                    }
                    else
                    {
                        _2631 = false;
                    }
                    float _2632 = float(_2631);
                    float _2656;
                    if (_2550)
                    {
                        _2656 = acos(fast::clamp((2.0 * _2470.w) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        float _2650;
                        if (Material.lookData[69].x > 0.5)
                        {
                            _2650 = acos(fast::clamp(1.0 - (2.0 * _2470.w), -1.0, 1.0)) * 0.3183098733425140380859375;
                        }
                        else
                        {
                            _2650 = _2470.w;
                        }
                        _2656 = _2650;
                    }
                    float _2657 = _2656 * 40.0;
                    float _2684;
                    if (_2550)
                    {
                        _2684 = acos(fast::clamp((2.0 * _2470.z) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        float _2678;
                        if (Material.lookData[69].x > 0.5)
                        {
                            _2678 = acos(fast::clamp(1.0 - (2.0 * _2470.z), -1.0, 1.0)) * 0.3183098733425140380859375;
                        }
                        else
                        {
                            _2678 = _2470.z;
                        }
                        _2684 = _2678;
                    }
                    float _2685 = _2684 * 40.0;
                    float3 _2696 = _585 - (Material.headRight.xyz * _2472);
                    float _2697 = length(_2696);
                    _2718 = mix(_2621, precise::min(_2621, (mix((_2656 + (0.5 * fast::clamp(_2657 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _2657, 0.0, 1.0)), (_2684 + (0.5 * fast::clamp(_2685 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _2685, 0.0, 1.0)), mix(1.0, fast::clamp(((_2471 / Material.lookData[69].w) * 0.5) + 0.5, 0.0, 1.0), _2632)) - ((acos(fast::clamp(dot(_2696, Material.headFront.xyz) / precise::max(_2697, 9.9999997473787516355514526367188e-05), -1.0, 1.0)) * 0.3183098733425140380859375) * fast::clamp(_2697 * 20.0, 0.0, 1.0))) - Material.lookData[69].z), (mix(fast::clamp(_2471, 0.0, 1.0), 1.0, _2632) * fast::clamp(1.0 - abs(_2472), 0.0, 1.0)) * Material.lookData[70].x);
                }
                else
                {
                    _2718 = _2621;
                }
                float _2729;
                if (Material.lookData[70].y > 0.5)
                {
                    _2729 = Material.lookData[68].z * fast::clamp(_2545 * 40.0, 0.0, 1.0);
                }
                else
                {
                    _2729 = Material.lookData[68].z;
                }
)msl")
        + std::string(R"msl(                _2736 = mix(_1198, 0.5 + _2718, _2729 * fast::clamp((_2608 - 0.100000001490116119384765625) * 6.666699886322021484375, 0.0, 1.0));
            }
            else
            {
                _2736 = _1198;
            }
            bool _2742;
            if (_725)
            {
                _2742 = Material.lookData[27].w > 0.0;
            }
            else
            {
                _2742 = false;
            }
            float4 _2761;
            float _2762;
            if (_2742)
            {
                float3 _2759 = _1195.xyz * mix(1.0, 0.5 + (0.5 * _733.z), Material.lookData[27].w * Material.lookData[28].x);
                _2761 = float4(_2759.x, _2759.y, _2759.z, _1195.w);
                _2762 = _2736 - (((1.0 - _733.z) * 0.60000002384185791015625) * Material.lookData[27].w);
            }
            else
            {
                _2761 = _1195;
                _2762 = _2736;
            }
            float _2769 = fast::clamp(((_2762 - Material.shade.x) / (_2286 + 0.001000000047497451305389404296875)) + 0.5, 0.0, 1.0);
            bool _2776 = Material.lookData[71].x > 0.5;
            float _2829;
            if (_2776)
            {
                uint2 _2781 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                uint _2782 = _2781.x;
                uint _2783 = _2781.y;
                float2 _2789 = float2(fast::clamp(_2762, 0.0, 1.0) * float(_2782), 0.5 * float(_2783)) - float2(0.5);
                float2 _2790 = floor(_2789);
                float2 _2791 = _2789 - _2790;
                int2 _2795 = int2(int(_2782), int(_2783)) - int2(1);
                int2 _2796 = int2(_2790);
                int2 _2797 = clamp(_2796, int2(0), _2795);
                int2 _2799 = clamp(_2796 + int2(1), int2(0), _2795);
                int _2800 = _2797.x;
                int _2807 = _2799.x;
                float _2813 = _2791.x;
                _2829 = mix(mix(lookImage_hint_texture.read(uint2(int3(_2800, _2797.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_2807, _2797.y, 0).xy), 0).x, _2813), mix(lookImage_hint_texture.read(uint2(int3(_2800, _2799.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_2807, _2799.y, 0).xy), 0).x, _2813), _2791.y);
            }
            else
            {
                _2829 = (_2769 * _2769) * (3.0 - (2.0 * _2769));
            }
            float _2867;
            if (Material.lookData[24].w > 0.0)
            {
                bool _2837 = Material.lookData[25].x > 0.5;
                float _2853;
                if (_2837)
                {
                    _2853 = (_2762 - Material.lookData[0].x) / Material.lookData[25].y;
                }
                else
                {
                    _2853 = (Material.lookData[0].x - _2762) / Material.lookData[25].y;
                }
                float _2854 = fast::clamp(_2853, 0.0, 1.0);
                float _2858 = (_2854 * _2854) * (3.0 - (2.0 * _2854));
                float _2866;
                if (_2837)
                {
                    _2866 = _2829 * mix(1.0, _2858, Material.lookData[24].w);
                }
                else
                {
                    _2866 = precise::max(_2829, _2858 * Material.lookData[24].w);
                }
                _2867 = _2866;
            }
            else
            {
                _2867 = _2829;
            }
            bool _2876;
            if (Material.lookData[71].z > 0.5)
            {
                _2876 = Material.lookData[25].z > 0.0;
            }
            else
            {
                _2876 = false;
            }
            float _2891;
            float _2892;
            if (_2876)
            {
                float _2886 = lookImage_paint_texture.sample(lookSampler_paint_texture, _722).x * Material.lookData[25].z;
                float _2887 = 1.0 - _2886;
                _2891 = (1.60000002384185791015625 * _2886) * _2887;
                _2892 = precise::min(_2867, _2887);
            }
            else
            {
                _2891 = 0.0;
                _2892 = _2867;
            }
            float4 _2899 = Material.lightMatrix * float4(_591, 1.0);
            float _2900 = _2899.w;
            float4 _2905 = _2899 / float4((abs(_2900) > 9.9999999747524270787835121154785e-07) ? _2900 : 1.0);
            float2 _2911 = float2(1.0 + _2905.x, 1.0 - _2905.y) * 0.5;
            float _2912 = _2905.z;
            float2 _2913 = dfdx(_2911);
            float2 _2914 = dfdy(_2911);
            float _2915 = dfdx(_2912);
            float _2916 = dfdy(_2912);
            float _2917 = _2913.x;
            float _2918 = _2914.y;
            float _2920 = _2913.y;
            float _2921 = _2914.x;
            float _2923 = (_2917 * _2918) - (_2920 * _2921);
            float2 _2938;
            if (abs(_2923) > 9.9999998245167004418121337039338e-15)
            {
                _2938 = float2((_2915 * _2918) - (_2920 * _2916), (_2917 * _2916) - (_2921 * _2915)) / float2(_2923);
            }
            else
            {
                _2938 = float2(0.0);
            }
            float2 _2953 = float2(dot(_591, Material.fakeU.xyz) + Material.fakeU.w, dot(_591, Material.fakeV.xyz) + Material.fakeV.w);
            float _2966 = (dot(_591, Material.fakeD.xyz) + Material.fakeD.w) - (Material.lookData[14].y * Material.fakeFront.w);
            float2 _2967 = dfdx(_2953);
            float2 _2968 = dfdy(_2953);
            float _2969 = dfdx(_2966);
            float _2970 = dfdy(_2966);
            float _2971 = _2967.x;
            float _2972 = _2968.y;
            float _2974 = _2967.y;
            float _2975 = _2968.x;
            float _2977 = (_2971 * _2972) - (_2974 * _2975);
            float2 _2992;
            if (abs(_2977) > 9.9999998245167004418121337039338e-15)
            {
                _2992 = float2((_2969 * _2972) - (_2974 * _2970), (_2971 * _2970) - (_2975 * _2969)) / float2(_2977);
            }
            else
            {
                _2992 = float2(0.0);
            }
            float2 _2994 = fast::clamp(_2992, float2(-4.0), float2(4.0)) * float2(0.000244140625);
            bool _3003;
            if (Material.shadowInfo.x > 0.5)
            {
                _3003 = Material.shadowInfo.y > 0.5;
            }
            else
            {
                _3003 = false;
            }
            bool _3009;
            if (_3003)
            {
                _3009 = Material.lookData[4].w > 0.0;
            }
            else
            {
                _3009 = false;
            }
            float _3318;
            float _3319;
            if (_3009)
            {
                float4 _3015 = _2899 / float4(_2900);
                float2 _3021 = float2(1.0 + _3015.x, 1.0 - _3015.y) * 0.5;
                bool _3024 = any(fast::clamp(_3021, float2(0.0), float2(1.0)) != _3021);
                bool _3026 = Material.shadowInfo.x > 1.5;
                float _3032;
                if (_3026)
                {
                    _3032 = 8000.0 * _3021.y;
                }
                else
                {
                    _3032 = 1500.0;
                }
                float _3218;
                if (Material.lookData[25].w > 0.0)
                {
                    float _3087;
                    float _3090;
                    _3087 = 0.0;
                    _3090 = 0.0;
                    for (int _3092 = 0; _3092 < 12; )
                    {
                        float2 _3105 = ((_3021 + (_431[_3092] * (0.006000000052154064178466796875 * Material.lookData[25].w))) * Material.shadowInfo.z) - float2(0.5);
                        float2 _3106 = floor(_3105);
                        float2 _3107 = _3105 - _3106;
                        int2 _3110 = int2(_3106);
                        int2 _3111 = int2(int(Material.shadowInfo.z) - 1);
                        int2 _3112 = clamp(_3110, int2(0), _3111);
                        int2 _3114 = clamp(_3110 + int2(1), int2(0), _3111);
                        int _3115 = _3112.x;
                        int _3122 = _3114.x;
                        float _3128 = _3107.x;
                        float _3144 = _3015.z - mix(mix(shadowMap.read(uint2(int3(_3115, _3112.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3122, _3112.y, 0).xy), 0).x, _3128), mix(shadowMap.read(uint2(int3(_3115, _3114.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3122, _3114.y, 0).xy), 0).x, _3128), _3107.y);
                        float _3147 = float((_3144 * _3032) > 0.300000011920928955078125);
                        _3087 += _3147;
                        _3090 += (_3144 * _3147);
                        _3092++;
                        continue;
                    }
                    float _3155 = ((fast::clamp((_3090 / precise::max(_3087, 1.0)) * 120.0, 0.0, 1.0) * 0.006000000052154064178466796875) * Material.lookData[25].w) + 0.00025000001187436282634735107421875;
                    float _3157;
                    _3157 = 0.0;
                    for (int _3160 = 0; _3160 < 12; )
                    {
                        float2 _3172 = ((_3021 + (_431[_3160] * _3155)) * Material.shadowInfo.z) - float2(0.5);
                        float2 _3173 = floor(_3172);
                        float2 _3174 = _3172 - _3173;
                        int2 _3177 = int2(_3173);
                        int2 _3178 = int2(int(Material.shadowInfo.z) - 1);
                        int2 _3179 = clamp(_3177, int2(0), _3178);
                        int2 _3181 = clamp(_3177 + int2(1), int2(0), _3178);
                        int _3182 = _3179.x;
                        int _3189 = _3181.x;
                        float _3195 = _3174.x;
                        _3157 += ((1.0 - fast::clamp((precise::max(_3015.z - mix(mix(shadowMap.read(uint2(int3(_3182, _3179.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3189, _3179.y, 0).xy), 0).x, _3195), mix(shadowMap.read(uint2(int3(_3182, _3181.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3189, _3181.y, 0).xy), 0).x, _3195), _3174.y), 0.0) * _3032) - 0.300000011920928955078125, 0.0, 1.0)) * 0.083333335816860198974609375);
                        _3160++;
                        continue;
                    }
                    _3218 = _3157;
                }
                else
                {
                    float2 _3041 = (_3021 * Material.shadowInfo.z) - float2(0.5);
                    float2 _3042 = floor(_3041);
                    float2 _3043 = _3041 - _3042;
                    int2 _3046 = int2(_3042);
                    int2 _3047 = int2(int(Material.shadowInfo.z) - 1);
                    int2 _3048 = clamp(_3046, int2(0), _3047);
                    int2 _3050 = clamp(_3046 + int2(1), int2(0), _3047);
                    int _3051 = _3048.x;
                    int _3058 = _3050.x;
                    float _3064 = _3043.x;
                    _3218 = 1.0 - fast::clamp((precise::max(_3015.z - mix(mix(shadowMap.read(uint2(int3(_3051, _3048.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3058, _3048.y, 0).xy), 0).x, _3064), mix(shadowMap.read(uint2(int3(_3051, _3050.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3058, _3050.y, 0).xy), 0).x, _3064), _3043.y), 0.0) * _3032) - 0.300000011920928955078125, 0.0, 1.0);
                }
                bool _3219 = false;
                bool _3220 = true;
                float _3317;
                if (Material.sss.x > 0.0)
                {
                    float _3240 = ((0.0199999995529651641845703125 * Material.sss.y) * (1.0 + (14.0 * Material.sss.w))) + (0.0030000000260770320892333984375 * Material.lookData[25].w);
                    float _3316;
                    do
                    {
                        if (_3024)
                        {
                            _3316 = 1.0;
                            break;
                        }
                        float _3250;
)msl")
        + std::string(R"msl(                        if (_3026)
                        {
                            _3250 = 8000.0 * _3021.y;
                        }
                        else
                        {
                            _3250 = 1500.0;
                        }
                        float _3252;
                        _3252 = 0.0;
                        for (int _3255 = 0; _3255 < 24; )
                        {
                            float2 _3261 = _432[_3255] * _3240;
                            float2 _3270 = ((_3021 + _3261) * Material.shadowInfo.z) - float2(0.5);
                            float2 _3271 = floor(_3270);
                            float2 _3272 = _3270 - _3271;
                            int2 _3275 = int2(_3271);
                            int2 _3276 = int2(int(Material.shadowInfo.z) - 1);
                            int2 _3277 = clamp(_3275, int2(0), _3276);
                            int2 _3279 = clamp(_3275 + int2(1), int2(0), _3276);
                            int _3280 = _3277.x;
                            int _3287 = _3279.x;
                            float _3293 = _3272.x;
                            _3252 += (1.0 - fast::clamp((precise::max((_3015.z + fast::clamp(dot(_3261, _2938), -0.0040000001899898052215576171875, 0.0040000001899898052215576171875)) - mix(mix(shadowMap.read(uint2(int3(_3280, _3277.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3287, _3277.y, 0).xy), 0).x, _3293), mix(shadowMap.read(uint2(int3(_3280, _3279.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_3287, _3279.y, 0).xy), 0).x, _3293), _3272.y), 0.0) * _3250) - 0.300000011920928955078125, 0.0, 1.0));
                            _3255++;
                            continue;
                        }
                        _3316 = _3252 * 0.0416666679084300994873046875;
                        break;
                    } while(false);
                    _3317 = _3316;
                }
                else
                {
                    _3317 = 1.0;
                }
                _3318 = _3317;
                _3319 = mix(1.0, (!_3024) ? _3218 : 1.0, Material.lookData[4].w);
            }
            else
            {
                _3318 = 1.0;
                _3319 = 1.0;
            }
            float _3320 = precise::min(_2892, _3319);
            bool _3329;
            if (Material.through.w > 0.5)
            {
                _3329 = Material.lookData[13].y > 0.0;
            }
            else
            {
                _3329 = false;
            }
            float _3563;
            float _3564;
            float _3565;
            float _3566;
            if (_3329)
            {
                float2 _3345 = _2953 * 4096.0;
                float _3348 = Material.lookData[14].x * 48.0;
                uint2 _3350 = uint2(fakeMap.get_width(), fakeMap.get_height());
                int2 _3357 = int2(int(_3350.x) - 1, int(_3350.y) - 1);
                float2 _3358 = _3345 - float2(0.5);
                float2 _3359 = floor(_3358);
                float2 _3360 = _3358 - _3359;
                int2 _3361 = int2(_3359);
                int2 _3362 = clamp(_3361, int2(0), _3357);
                int2 _3364 = clamp(_3361 + int2(1), int2(0), _3357);
                int _3365 = _3362.x;
                int _3374 = _3364.x;
                float _3397 = _3360.x;
                float _3403;
                _3403 = mix(mix(float(fakeMap.read(uint2(int3(_3365, _3362.y, 0).xy), 0).x < _2966), float(fakeMap.read(uint2(int3(_3374, _3362.y, 0).xy), 0).x < _2966), _3397), mix(float(fakeMap.read(uint2(int3(_3365, _3364.y, 0).xy), 0).x < _2966), float(fakeMap.read(uint2(int3(_3374, _3364.y, 0).xy), 0).x < _2966), _3397), _3360.y);
                for (int _3406 = 0; _3406 < 12; )
                {
                    float2 _3412 = _431[_3406] * _3348;
                    float _3415 = _2966 + dot(_3412, _2994);
                    uint2 _3417 = uint2(fakeMap.get_width(), fakeMap.get_height());
                    int2 _3424 = int2(int(_3417.x) - 1, int(_3417.y) - 1);
                    float2 _3425 = (_3345 + _3412) - float2(0.5);
                    float2 _3426 = floor(_3425);
                    float2 _3427 = _3425 - _3426;
                    int2 _3428 = int2(_3426);
                    int2 _3429 = clamp(_3428, int2(0), _3424);
                    int2 _3431 = clamp(_3428 + int2(1), int2(0), _3424);
                    int _3432 = _3429.x;
                    int _3441 = _3431.x;
                    float _3464 = _3427.x;
                    _3403 += mix(mix(float(fakeMap.read(uint2(int3(_3432, _3429.y, 0).xy), 0).x < _3415), float(fakeMap.read(uint2(int3(_3441, _3429.y, 0).xy), 0).x < _3415), _3464), mix(float(fakeMap.read(uint2(int3(_3432, _3431.y, 0).xy), 0).x < _3415), float(fakeMap.read(uint2(int3(_3441, _3431.y, 0).xy), 0).x < _3415), _3464), _3427.y);
                    _3406++;
                    continue;
                }
                float _3469 = _3403 * 0.076923079788684844970703125;
                float _3473 = Material.lookData[13].y * (any(fast::clamp(_2953, float2(0.0), float2(1.0)) != _2953) ? 0.0 : smoothstep(mix(-0.100000001490116119384765625, 0.449999988079071044921875, Material.lookData[16].x), mix(0.20000000298023223876953125, 0.800000011920928955078125, Material.lookData[16].x), dot(_586, Material.fakeFront.xyz)));
                float _3559;
                if (Material.sss.x > 0.0)
                {
                    float _3489 = ((Material.lookData[14].x * 24.0) + ((Material.sss.y * 120.0) * (1.0 + (14.0 * Material.sss.w)))) * 2.0;
                    float _3491;
                    _3491 = 0.0;
                    for (int _3494 = 0; _3494 < 24; )
                    {
                        float2 _3500 = _432[_3494] * _3489;
                        float _3503 = _2966 + dot(_3500, _2994);
                        uint2 _3505 = uint2(fakeMap.get_width(), fakeMap.get_height());
                        int2 _3512 = int2(int(_3505.x) - 1, int(_3505.y) - 1);
                        float2 _3513 = (_3345 + _3500) - float2(0.5);
                        float2 _3514 = floor(_3513);
                        float2 _3515 = _3513 - _3514;
                        int2 _3516 = int2(_3514);
                        int2 _3517 = clamp(_3516, int2(0), _3512);
                        int2 _3519 = clamp(_3516 + int2(1), int2(0), _3512);
                        int _3520 = _3517.x;
                        int _3529 = _3519.x;
                        float _3552 = _3515.x;
                        _3491 += mix(mix(float(fakeMap.read(uint2(int3(_3520, _3517.y, 0).xy), 0).x < _3503), float(fakeMap.read(uint2(int3(_3529, _3517.y, 0).xy), 0).x < _3503), _3552), mix(float(fakeMap.read(uint2(int3(_3520, _3519.y, 0).xy), 0).x < _3503), float(fakeMap.read(uint2(int3(_3529, _3519.y, 0).xy), 0).x < _3503), _3552), _3515.y);
                        _3494++;
                        continue;
                    }
                    _3559 = 1.0 - (_3491 * 0.0416666679084300994873046875);
                }
                else
                {
                    _3559 = 1.0;
                }
                _3563 = 1.0 - _3469;
                _3564 = _3473;
                _3565 = _3559;
                _3566 = precise::min(_3320, 1.0 - (_3469 * _3473));
            }
            else
            {
                _3563 = 1.0;
                _3564 = 0.0;
                _3565 = 1.0;
                _3566 = _3320;
            }
            float3 _3580 = mix(Material.shadowColor.xyz, Material.shadowColor.xyz * _2761.xyz, float3(Material.shade.w)) * mix(float3(1.0), _486, float3(Material.shadowColor.w));
            float3 _3583 = float3(Material.shade.z);
            float3 _3600;
            if (Material.lookData[71].y > 0.5)
            {
                _3600 = mix(_2761.xyz, (lookImage_shadow_texture.sample(lookSampler_shadow_texture, _722).xyz * Material.color.xyz) * _3580, _3583);
            }
            else
            {
                _3600 = _2761.xyz * mix(float3(1.0), _3580, _3583);
            }
            float3 _3624;
            if (Material.lookData[16].z > 0.0)
            {
                float _3610 = Material.lookData[17].x * 0.5;
                _3624 = _3600 * mix(float3(1.0), mix(Material.lookData[18].xyz, float3(1.0), float3(smoothstep((Material.lookData[16].w - _3610) - 0.0005000000237487256526947021484375, (Material.lookData[16].w + _3610) + 0.0005000000237487256526947021484375, _2762))), float3(Material.lookData[16].z));
            }
            else
            {
                _3624 = _3600;
            }
            bool _3633;
            if ((isunordered(Material.lookData[19].x, 0.0) || Material.lookData[19].x == 0.0))
            {
                _3633 = Material.lookData[19].y != 1.0;
            }
            else
            {
                _3633 = true;
            }
            float3 _3655;
            if (_3633)
            {
                float _3638 = Material.lookData[19].x * 6.283185482025146484375;
                float _3639 = cos(_3638);
                float3 _3649 = ((_3624 * _3639) + (cross(float3(0.57735002040863037109375), _3624) * sin(_3638))) + (float3(0.57735002040863037109375) * (dot(float3(0.57735002040863037109375), _3624) * (1.0 - _3639)));
                _3655 = fast::clamp(mix(float3(dot(_3649, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625))), _3649, float3(Material.lookData[19].y)), float3(0.0), float3(1.0));
            }
            else
            {
                _3655 = _3624;
            }
            float3 _3680;
            if (Material.lookData[19].z > 0.0)
            {
                _3680 = mix(_3655, _2761.xyz, (Material.lookData[20].xyz * fast::clamp(((_2762 * _3319) - ((Material.lookData[0].x - (_2286 * 0.5)) - Material.lookData[21].x)) / ((_2286 + Material.lookData[21].x) + 0.001000000047497451305389404296875), 0.0, 1.0)) * Material.lookData[19].z);
            }
            else
            {
                _3680 = _3655;
            }
            float3 _3682 = mix(_3680, _2761.xyz, float3(_3566));
            bool _3691;
            if (Material.lookData[72].x > 0.5)
            {
                _3691 = Material.lookData[23].x > 0.0;
            }
            else
            {
                _3691 = false;
            }
            float3 _3711;
            if (_3691)
            {
                float _3694 = fast::clamp(_2762, 0.0, 1.0);
                _3711 = mix(_3682, _2761.xyz * lookImage_ramp_texture.sample(lookSampler_ramp_texture, float2(precise::min(_3694, 0.0199999995529651641845703125 + (0.959999978542327880859375 * precise::max(_3319, _3694 * 0.4000000059604644775390625))), 0.5)).xyz, float3(Material.lookData[23].x));
            }
            else
            {
                _3711 = _3682;
            }
            float3 _3733;
            if (Material.lookData[21].y > 0.0)
            {
                _3733 = _3711 + ((_2761.xyz * Material.lookData[22].xyz) * ((((0.3499999940395355224609375 + (0.64999997615814208984375 * fast::clamp(0.5 - (0.5 * _916.y), 0.0, 1.0))) * (1.0 - _3566)) * Material.lookData[21].y) * 0.60000002384185791015625));
            }
            else
            {
                _3733 = _3711;
            }
            float3 _3750;
            if (Material.lookData[48].y > 0.0)
            {
                _3750 = mix(_3733, _2761.xyz * Material.lookData[49].xyz, float3((fast::clamp(-_1196, 0.0, 1.0) * Material.lookData[48].y) * _733.w));
            }
            else
            {
                _3750 = _3733;
            }
            float3 _4211;
            if (Material.sss.x > 0.0)
            {
                float _3761 = 1.0 + (14.0 * Material.sss.w);
                float _3762 = Material.sss.y * _3761;
                float _4083;
                float _4084;
                float _4085;
                float _4086;
)msl")
        + std::string(R"msl(                if (_2776)
                {
                    uint2 _3766 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3768 = _3766.y;
                    float2 _3772 = float2(0.0, 0.5 * float(_3768)) - float2(0.5);
                    float2 _3773 = floor(_3772);
                    float2 _3774 = _3772 - _3773;
                    int2 _3778 = int2(int(_3766.x), int(_3768)) - int2(1);
                    int2 _3779 = int2(_3773);
                    int2 _3780 = clamp(_3779, int2(0), _3778);
                    int2 _3782 = clamp(_3779 + int2(1), int2(0), _3778);
                    int _3783 = _3780.x;
                    int _3790 = _3782.x;
                    float _3796 = _3774.x;
                    float _3811 = mix(mix(lookImage_hint_texture.read(uint2(int3(_3783, _3780.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3790, _3780.y, 0).xy), 0).x, _3796), mix(lookImage_hint_texture.read(uint2(int3(_3783, _3782.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3790, _3782.y, 0).xy), 0).x, _3796), _3774.y);
                    uint2 _3813 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3814 = _3813.x;
                    uint _3815 = _3813.y;
                    float2 _3820 = float2(float(_3814), 0.5 * float(_3815)) - float2(0.5);
                    float2 _3821 = floor(_3820);
                    float2 _3822 = _3820 - _3821;
                    int2 _3826 = int2(int(_3814), int(_3815)) - int2(1);
                    int2 _3827 = int2(_3821);
                    int2 _3828 = clamp(_3827, int2(0), _3826);
                    int2 _3830 = clamp(_3827 + int2(1), int2(0), _3826);
                    int _3831 = _3828.x;
                    int _3838 = _3830.x;
                    float _3844 = _3822.x;
                    float _3859 = mix(mix(lookImage_hint_texture.read(uint2(int3(_3831, _3828.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3838, _3828.y, 0).xy), 0).x, _3844), mix(lookImage_hint_texture.read(uint2(int3(_3831, _3830.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3838, _3830.y, 0).xy), 0).x, _3844), _3822.y);
                    float _3860 = _3859 - _3811;
                    float _3865;
                    _3865 = 0.0;
                    float _3862 = 0.5;
                    int _3867 = 0;
                    for (; _3867 < 9; )
                    {
                        uint2 _3873 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                        uint _3874 = _3873.x;
                        uint _3875 = _3873.y;
                        float2 _3881 = float2((_3865 + _3862) * float(_3874), 0.5 * float(_3875)) - float2(0.5);
                        float2 _3882 = floor(_3881);
                        float2 _3883 = _3881 - _3882;
                        int2 _3887 = int2(int(_3874), int(_3875)) - int2(1);
                        int2 _3888 = int2(_3882);
                        int2 _3889 = clamp(_3888, int2(0), _3887);
                        int2 _3891 = clamp(_3888 + int2(1), int2(0), _3887);
                        int _3892 = _3889.x;
                        int _3899 = _3891.x;
                        float _3905 = _3883.x;
                        float _3924 = (mix(mix(lookImage_hint_texture.read(uint2(int3(_3892, _3889.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3899, _3889.y, 0).xy), 0).x, _3905), mix(lookImage_hint_texture.read(uint2(int3(_3892, _3891.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3899, _3891.y, 0).xy), 0).x, _3905), _3883.y) < (_3811 + (_3860 * 0.550000011920928955078125))) ? _3862 : 0.0;
                        _3862 *= 0.5;
                        _3865 += _3924;
                        _3867++;
                        continue;
                    }
                    uint2 _3927 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3928 = _3927.x;
                    uint _3929 = _3927.y;
                    float2 _3935 = float2((_3865 + 0.02999999932944774627685546875) * float(_3928), 0.5 * float(_3929)) - float2(0.5);
                    float2 _3936 = floor(_3935);
                    float2 _3937 = _3935 - _3936;
                    int2 _3941 = int2(int(_3928), int(_3929)) - int2(1);
                    int2 _3942 = int2(_3936);
                    int2 _3943 = clamp(_3942, int2(0), _3941);
                    int2 _3945 = clamp(_3942 + int2(1), int2(0), _3941);
                    int _3946 = _3943.x;
                    int _3953 = _3945.x;
                    float _3959 = _3937.x;
                    uint2 _3977 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _3978 = _3977.x;
                    uint _3979 = _3977.y;
                    float2 _3985 = float2((_3865 - 0.02999999932944774627685546875) * float(_3978), 0.5 * float(_3979)) - float2(0.5);
                    float2 _3986 = floor(_3985);
                    float2 _3987 = _3985 - _3986;
                    int2 _3991 = int2(int(_3978), int(_3979)) - int2(1);
                    int2 _3992 = int2(_3986);
                    int2 _3993 = clamp(_3992, int2(0), _3991);
                    int2 _3995 = clamp(_3992 + int2(1), int2(0), _3991);
                    int _3996 = _3993.x;
                    int _4003 = _3995.x;
                    float _4009 = _3987.x;
                    float _4030 = fast::clamp(((0.0900000035762786865234375 * _3860) / precise::max(mix(mix(lookImage_hint_texture.read(uint2(int3(_3946, _3943.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3953, _3943.y, 0).xy), 0).x, _3959), mix(lookImage_hint_texture.read(uint2(int3(_3946, _3945.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_3953, _3945.y, 0).xy), 0).x, _3959), _3937.y) - mix(mix(lookImage_hint_texture.read(uint2(int3(_3996, _3993.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_4003, _3993.y, 0).xy), 0).x, _4009), mix(lookImage_hint_texture.read(uint2(int3(_3996, _3995.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_4003, _3995.y, 0).xy), 0).x, _4009), _3987.y), 0.001000000047497451305389404296875)) - 0.070000000298023223876953125, 0.0199999995529651641845703125, 1.0);
                    uint2 _4035 = uint2(lookImage_hint_texture.get_width(), lookImage_hint_texture.get_height());
                    uint _4036 = _4035.x;
                    uint _4037 = _4035.y;
                    float2 _4043 = float2(precise::max(_3865 - (_4030 * 0.5), 0.0) * float(_4036), 0.5 * float(_4037)) - float2(0.5);
                    float2 _4044 = floor(_4043);
                    float2 _4045 = _4043 - _4044;
                    int2 _4049 = int2(int(_4036), int(_4037)) - int2(1);
                    int2 _4050 = int2(_4044);
                    int2 _4051 = clamp(_4050, int2(0), _4049);
                    int2 _4053 = clamp(_4050 + int2(1), int2(0), _4049);
                    int _4054 = _4051.x;
                    int _4061 = _4053.x;
                    float _4067 = _4045.x;
                    _4083 = _3859;
                    _4084 = mix(mix(lookImage_hint_texture.read(uint2(int3(_4054, _4051.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_4061, _4051.y, 0).xy), 0).x, _4067), mix(lookImage_hint_texture.read(uint2(int3(_4054, _4053.y, 0).xy), 0).x, lookImage_hint_texture.read(uint2(int3(_4061, _4053.y, 0).xy), 0).x, _4067), _4045.y);
                    _4085 = _3865;
                    _4086 = _4030;
                }
                else
                {
                    _4083 = 1.0;
                    _4084 = 0.0;
                    _4085 = Material.shade.x;
                    _4086 = _2286;
                }
                float _4088 = precise::max(_4086 - 0.02999999932944774627685546875, 0.0);
                float _4089 = _3762 + _4088;
                float _4091 = fast::clamp(0.07999999821186065673828125 / _4089, 0.0, 1.0);
                float _4093 = mix(1.0, _1783, _4091 * _4091);
                float _4123 = ((0.89999997615814208984375 * powr(1.0 - Material.sss.w, 4.0)) / _3761) * (_3762 / _4089);
                float _4124 = precise::max(_2829, _2892);
                float _4129 = fast::clamp((_4124 - _4084) / precise::max(_4083 - _4084, 0.0500000007450580596923828125), 0.0, 1.0);
                float _4132 = fast::clamp(1.5 - (1.5 * _4129), 0.0, 1.0);
                float _4136 = _4132 * (_4132 * (3.0 - (2.0 * _4132)));
                float3 _4160 = float3(1.0) - fast::clamp((float3(fast::clamp(((_4085 - _2762) + ((_4086 - _4088) * 0.5)) / ((precise::min(_3762, precise::max(_4085, 0.0500000007450580596923828125)) * mix(0.3499999940395355224609375, 1.0, _4093)) + (_4088 * 0.5)), 0.0, 1.0), fast::clamp(1.0 - (2.0 * _3318), 0.0, 1.0) * step(0.001000000047497451305389404296875, Material.lookData[4].w), fast::clamp(1.0 - (2.0 * _3565), 0.0, 1.0) * step(0.001000000047497451305389404296875, _3564)) - float3(_4123)) / float3(1.0 - _4123), float3(0.0), float3(1.0));
                float3 _4169 = mix(_4160 * sqrt(_4160), (_4160 * _4160) * (float3(3.0) - (_4160 * 2.0)), float3(_4088 / _4089));
                float3 _4193 = float3(dot(_2761.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)));
                _4211 = mix(_3750, mix(precise::max(_3750 - ((_2761.xyz - _3680) * (precise::max(precise::min(_3566, _4124) - _4084, 0.0) * _4136)), precise::min(_3750, _3680)), mix(_2761.xyz * Material.sssColor.xyz, fast::clamp(_4193 + ((_2761.xyz - _4193) * 2.2000000476837158203125), float3(0.0), float3(1.0)), float3(Material.sss.z)), float3(precise::max(precise::min(precise::max(_4169.x, smoothstep(0.0, 1.0, fast::clamp(3.0 * _4129, 0.0, 1.0))), precise::min(_4169.y, _4169.z)) * precise::max(precise::max(_4136, precise::min(Material.lookData[4].w, (1.0 + Material.lookData[25].w) * (1.0 - _3319)) * Material.lookData[26].x), (_3564 * fast::clamp(2.0 - (2.0 * _3563), 0.0, 1.0)) * Material.lookData[26].x), _2891 * (1.0 - _3566)))), float3(Material.sss.x * _4093));
            }
            else
            {
                _4211 = _3750;
            }
            float3 _4221 = fast::normalize(_585 + _587);
            float _4222 = dot(_916, _4221);
            float _4230 = powr(precise::max(_4222, 0.0), precise::max(Material.specular.w * Material.shine.y, 0.00999999977648258209228515625));
            float3 _4244 = (_4211 + (_2761.xyz * (((Material.extra.y * _918) * _918) * (1.0 - _3566)))) + (Material.specular.xyz * ((mix(_4230, smoothstep(0.449999988079071044921875, 0.550000011920928955078125, _4230), Material.shine.z) * Material.shine.x) * mix(1.0, _3566, _1265)));
            float3 _4274;
            if (Material.lookData[46].x > 0.0)
            {
                _4274 = _4244 + ((((_2761.xyz * 0.60000002384185791015625) + float3(0.4000000059604644775390625)) * Material.lookData[47].xyz) * (((powr(fast::clamp(dot(_587, fast::normalize((_916 * 0.3499999940395355224609375) - _585)), 0.0, 1.0) + 9.9999997473787516355514526367188e-05, Material.lookData[48].x) * Material.lookData[46].x) * _733.w) * (0.119999997317790985107421875 + (0.87999999523162841796875 * (1.0 - _918)))));
            }
            else
            {
                _4274 = _4244;
            }
            bool _4277 = Material.lookData[28].y > 0.0;
            bool _4283;
            if (_4277)
            {
                _4283 = Material.lookData[74].x < 0.5;
            }
            else
            {
                _4283 = false;
            }
            bool _4289;
            if (_4283)
            {
                _4289 = Material.lookData[73].w < 0.5;
            }
            else
            {
                _4289 = false;
            }
            float3 _4339;
            if (_4289)
            {
)msl")
        + std::string(R"msl(                float _4295 = Material.lookData[28].z * _733.y;
                float _4298 = fast::clamp(_4222, 0.0, 1.0);
                float _4300 = fast::clamp(dot(_585, _4221), 0.0, 1.0);
                float _4301 = Material.lookData[28].w * Material.lookData[28].w;
                float _4303 = _4301 * _4301;
                float _4306 = ((_4298 * _4298) * (_4303 - 1.0)) + 1.00010001659393310546875;
                float _4321 = (precise::min(_4303 / (((_4306 * _4306) * precise::max(0.100000001490116119384765625, _4300 * _4300)) * ((_4301 * 4.0) + 2.0)), 24.0) * fast::clamp(_1196 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3319));
                _4339 = (_4274 * (1.0 - ((_4295 * 0.550000011920928955078125) * fast::clamp(Material.lookData[28].y, 0.0, 1.0)))) + (mix(float3(0.2199999988079071044921875), _2761.xyz, float3(_4295)) * ((mix(_4321, smoothstep(0.699999988079071044921875, 0.949999988079071044921875, _4321) * 1.60000002384185791015625, Material.lookData[29].w) * Material.lookData[28].y) * _733.x));
            }
            else
            {
                _4339 = _4274;
            }
            bool _4345;
            if (_4277)
            {
                _4345 = Material.lookData[74].x < 0.5;
            }
            else
            {
                _4345 = false;
            }
            bool _4351;
            if (_4345)
            {
                _4351 = Material.lookData[73].w > 0.5;
            }
            else
            {
                _4351 = false;
            }
            float3 _4435;
            if (_4351)
            {
                float _4357 = Material.lookData[28].z * _733.y;
                float4 _4361 = lookImage_rough_texture.sample(lookSampler_rough_texture, _722);
                float _4386;
                if (Material.lookData[29].y > 2.5)
                {
                    _4386 = _4361.w;
                }
                else
                {
                    float _4384;
                    if (Material.lookData[29].y > 1.5)
                    {
                        _4384 = _4361.z;
                    }
                    else
                    {
                        float _4382;
                        if (Material.lookData[29].y > 0.5)
                        {
                            _4382 = _4361.y;
                        }
                        else
                        {
                            _4382 = _4361.x;
                        }
                        _4384 = _4382;
                    }
                    _4386 = _4384;
                }
                float _4391;
                if (Material.lookData[29].z > 0.5)
                {
                    _4391 = 1.0 - _4386;
                }
                else
                {
                    _4391 = _4386;
                }
                float _4393 = fast::clamp(_4391 * Material.lookData[28].w, 0.0500000007450580596923828125, 1.0);
                float _4394 = fast::clamp(_4222, 0.0, 1.0);
                float _4396 = fast::clamp(dot(_585, _4221), 0.0, 1.0);
                float _4397 = _4393 * _4393;
                float _4399 = _4397 * _4397;
                float _4402 = ((_4394 * _4394) * (_4399 - 1.0)) + 1.00010001659393310546875;
                float _4417 = (precise::min(_4399 / (((_4402 * _4402) * precise::max(0.100000001490116119384765625, _4396 * _4396)) * ((_4397 * 4.0) + 2.0)), 24.0) * fast::clamp(_1196 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3319));
                _4435 = (_4339 * (1.0 - ((_4357 * 0.550000011920928955078125) * fast::clamp(Material.lookData[28].y, 0.0, 1.0)))) + (mix(float3(0.2199999988079071044921875), _2761.xyz, float3(_4357)) * ((mix(_4417, smoothstep(0.699999988079071044921875, 0.949999988079071044921875, _4417) * 1.60000002384185791015625, Material.lookData[29].w) * Material.lookData[28].y) * _733.x));
            }
            else
            {
                _4435 = _4339;
            }
            bool _4441;
            if (_4277)
            {
                _4441 = Material.lookData[74].x > 0.5;
            }
            else
            {
                _4441 = false;
            }
            bool _4447;
            if (_4441)
            {
                _4447 = Material.lookData[73].w < 0.5;
            }
            else
            {
                _4447 = false;
            }
            float3 _4523;
            if (_4447)
            {
                float4 _4457 = lookImage_metal_texture.sample(lookSampler_metal_texture, _722);
                float _4478;
                if (Material.lookData[29].x > 2.5)
                {
                    _4478 = _4457.w;
                }
                else
                {
                    float _4476;
                    if (Material.lookData[29].x > 1.5)
                    {
                        _4476 = _4457.z;
                    }
                    else
                    {
                        float _4474;
                        if (Material.lookData[29].x > 0.5)
                        {
                            _4474 = _4457.y;
                        }
                        else
                        {
                            _4474 = _4457.x;
                        }
                        _4476 = _4474;
                    }
                    _4478 = _4476;
                }
                float _4479 = (Material.lookData[28].z * _733.y) * _4478;
                float _4482 = fast::clamp(_4222, 0.0, 1.0);
                float _4484 = fast::clamp(dot(_585, _4221), 0.0, 1.0);
                float _4485 = Material.lookData[28].w * Material.lookData[28].w;
                float _4487 = _4485 * _4485;
                float _4490 = ((_4482 * _4482) * (_4487 - 1.0)) + 1.00010001659393310546875;
                float _4505 = (precise::min(_4487 / (((_4490 * _4490) * precise::max(0.100000001490116119384765625, _4484 * _4484)) * ((_4485 * 4.0) + 2.0)), 24.0) * fast::clamp(_1196 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3319));
                _4523 = (_4435 * (1.0 - ((_4479 * 0.550000011920928955078125) * fast::clamp(Material.lookData[28].y, 0.0, 1.0)))) + (mix(float3(0.2199999988079071044921875), _2761.xyz, float3(_4479)) * ((mix(_4505, smoothstep(0.699999988079071044921875, 0.949999988079071044921875, _4505) * 1.60000002384185791015625, Material.lookData[29].w) * Material.lookData[28].y) * _733.x));
            }
            else
            {
                _4523 = _4435;
            }
            bool _4529;
            if (_4277)
            {
                _4529 = Material.lookData[74].x > 0.5;
            }
            else
            {
                _4529 = false;
            }
            bool _4535;
            if (_4529)
            {
                _4535 = Material.lookData[73].w > 0.5;
            }
            else
            {
                _4535 = false;
            }
            float3 _4645;
            if (_4535)
            {
                float4 _4545 = lookImage_metal_texture.sample(lookSampler_metal_texture, _722);
                float _4566;
                if (Material.lookData[29].x > 2.5)
                {
                    _4566 = _4545.w;
                }
                else
                {
                    float _4564;
                    if (Material.lookData[29].x > 1.5)
                    {
                        _4564 = _4545.z;
                    }
                    else
                    {
                        float _4562;
                        if (Material.lookData[29].x > 0.5)
                        {
                            _4562 = _4545.y;
                        }
                        else
                        {
                            _4562 = _4545.x;
                        }
                        _4564 = _4562;
                    }
                    _4566 = _4564;
                }
                float _4567 = (Material.lookData[28].z * _733.y) * _4566;
                float4 _4571 = lookImage_rough_texture.sample(lookSampler_rough_texture, _722);
                float _4596;
                if (Material.lookData[29].y > 2.5)
                {
                    _4596 = _4571.w;
                }
                else
                {
                    float _4594;
                    if (Material.lookData[29].y > 1.5)
                    {
                        _4594 = _4571.z;
                    }
                    else
                    {
                        float _4592;
                        if (Material.lookData[29].y > 0.5)
                        {
                            _4592 = _4571.y;
                        }
                        else
                        {
                            _4592 = _4571.x;
                        }
                        _4594 = _4592;
                    }
                    _4596 = _4594;
                }
                float _4601;
                if (Material.lookData[29].z > 0.5)
                {
                    _4601 = 1.0 - _4596;
                }
                else
                {
                    _4601 = _4596;
                }
                float _4603 = fast::clamp(_4601 * Material.lookData[28].w, 0.0500000007450580596923828125, 1.0);
                float _4604 = fast::clamp(_4222, 0.0, 1.0);
                float _4606 = fast::clamp(dot(_585, _4221), 0.0, 1.0);
                float _4607 = _4603 * _4603;
                float _4609 = _4607 * _4607;
                float _4612 = ((_4604 * _4604) * (_4609 - 1.0)) + 1.00010001659393310546875;
                float _4627 = (precise::min(_4609 / (((_4612 * _4612) * precise::max(0.100000001490116119384765625, _4606 * _4606)) * ((_4607 * 4.0) + 2.0)), 24.0) * fast::clamp(_1196 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3319));
                _4645 = (_4523 * (1.0 - ((_4567 * 0.550000011920928955078125) * fast::clamp(Material.lookData[28].y, 0.0, 1.0)))) + (mix(float3(0.2199999988079071044921875), _2761.xyz, float3(_4567)) * ((mix(_4627, smoothstep(0.699999988079071044921875, 0.949999988079071044921875, _4627) * 1.60000002384185791015625, Material.lookData[29].w) * Material.lookData[28].y) * _733.x));
            }
            else
            {
                _4645 = _4523;
            }
            bool _4648 = Material.lookData[30].x > 0.0;
            bool _4654;
            if (_4648)
            {
                _4654 = Material.lookData[74].x < 0.5;
            }
            else
            {
                _4654 = false;
            }
            bool _4660;
            if (_4654)
            {
                _4660 = Material.lookData[73].w < 0.5;
            }
            else
            {
                _4660 = false;
            }
            float3 _4713;
            if (_4660)
            {
                float3 _4670 = mix(float3(0.039999999105930328369140625), _2761.xyz, float3(Material.lookData[28].z * _733.y));
                float3 _4672 = reflect(-_587, _916);
                float _4683 = _4672.y;
                float _4693 = (_4683 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (Material.lookData[28].w * 0.5));
                _4713 = _4645 + (((mix(Material.lookData[32].xyz, Material.lookData[31].xyz, float3(fast::clamp((_4683 / ((0.0599999986588954925537109375 + (Material.lookData[28].w * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[31].xyz * ((exp((-_4693) * _4693) * 0.60000002384185791015625) * (1.0 - (Material.lookData[28].w * 0.699999988079071044921875))))) * (_4670 + ((float3(1.0) - _4670) * (powr(1.00010001659393310546875 - _918, 5.0) * (1.0 - Material.lookData[28].w))))) * (Material.lookData[30].x * _733.x));
            }
            else
            {
)msl")
        + std::string(R"msl(                _4713 = _4645;
            }
            bool _4719;
            if (_4648)
            {
                _4719 = Material.lookData[74].x < 0.5;
            }
            else
            {
                _4719 = false;
            }
            bool _4725;
            if (_4719)
            {
                _4725 = Material.lookData[73].w > 0.5;
            }
            else
            {
                _4725 = false;
            }
            float3 _4812;
            if (_4725)
            {
                float4 _4735 = lookImage_rough_texture.sample(lookSampler_rough_texture, _722);
                float _4760;
                if (Material.lookData[29].y > 2.5)
                {
                    _4760 = _4735.w;
                }
                else
                {
                    float _4758;
                    if (Material.lookData[29].y > 1.5)
                    {
                        _4758 = _4735.z;
                    }
                    else
                    {
                        float _4756;
                        if (Material.lookData[29].y > 0.5)
                        {
                            _4756 = _4735.y;
                        }
                        else
                        {
                            _4756 = _4735.x;
                        }
                        _4758 = _4756;
                    }
                    _4760 = _4758;
                }
                float _4765;
                if (Material.lookData[29].z > 0.5)
                {
                    _4765 = 1.0 - _4760;
                }
                else
                {
                    _4765 = _4760;
                }
                float _4767 = fast::clamp(_4765 * Material.lookData[28].w, 0.0500000007450580596923828125, 1.0);
                float3 _4771 = mix(float3(0.039999999105930328369140625), _2761.xyz, float3(Material.lookData[28].z * _733.y));
                float3 _4773 = reflect(-_587, _916);
                float _4782 = _4773.y;
                float _4792 = (_4782 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (_4767 * 0.5));
                _4812 = _4713 + (((mix(Material.lookData[32].xyz, Material.lookData[31].xyz, float3(fast::clamp((_4782 / ((0.0599999986588954925537109375 + (_4767 * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[31].xyz * ((exp((-_4792) * _4792) * 0.60000002384185791015625) * (1.0 - (_4767 * 0.699999988079071044921875))))) * (_4771 + ((float3(1.0) - _4771) * (powr(1.00010001659393310546875 - _918, 5.0) * (1.0 - _4767))))) * (Material.lookData[30].x * _733.x));
            }
            else
            {
                _4812 = _4713;
            }
            bool _4818;
            if (_4648)
            {
                _4818 = Material.lookData[74].x > 0.5;
            }
            else
            {
                _4818 = false;
            }
            bool _4824;
            if (_4818)
            {
                _4824 = Material.lookData[73].w < 0.5;
            }
            else
            {
                _4824 = false;
            }
            float3 _4903;
            if (_4824)
            {
                float4 _4834 = lookImage_metal_texture.sample(lookSampler_metal_texture, _722);
                float _4855;
                if (Material.lookData[29].x > 2.5)
                {
                    _4855 = _4834.w;
                }
                else
                {
                    float _4853;
                    if (Material.lookData[29].x > 1.5)
                    {
                        _4853 = _4834.z;
                    }
                    else
                    {
                        float _4851;
                        if (Material.lookData[29].x > 0.5)
                        {
                            _4851 = _4834.y;
                        }
                        else
                        {
                            _4851 = _4834.x;
                        }
                        _4853 = _4851;
                    }
                    _4855 = _4853;
                }
                float3 _4860 = mix(float3(0.039999999105930328369140625), _2761.xyz, float3((Material.lookData[28].z * _733.y) * _4855));
                float3 _4862 = reflect(-_587, _916);
                float _4873 = _4862.y;
                float _4883 = (_4873 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (Material.lookData[28].w * 0.5));
                _4903 = _4812 + (((mix(Material.lookData[32].xyz, Material.lookData[31].xyz, float3(fast::clamp((_4873 / ((0.0599999986588954925537109375 + (Material.lookData[28].w * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[31].xyz * ((exp((-_4883) * _4883) * 0.60000002384185791015625) * (1.0 - (Material.lookData[28].w * 0.699999988079071044921875))))) * (_4860 + ((float3(1.0) - _4860) * (powr(1.00010001659393310546875 - _918, 5.0) * (1.0 - Material.lookData[28].w))))) * (Material.lookData[30].x * _733.x));
            }
            else
            {
                _4903 = _4812;
            }
            bool _4909;
            if (_4648)
            {
                _4909 = Material.lookData[74].x > 0.5;
            }
            else
            {
                _4909 = false;
            }
            bool _4915;
            if (_4909)
            {
                _4915 = Material.lookData[73].w > 0.5;
            }
            else
            {
                _4915 = false;
            }
            float3 _5028;
            if (_4915)
            {
                float4 _4925 = lookImage_metal_texture.sample(lookSampler_metal_texture, _722);
                float _4946;
                if (Material.lookData[29].x > 2.5)
                {
                    _4946 = _4925.w;
                }
                else
                {
                    float _4944;
                    if (Material.lookData[29].x > 1.5)
                    {
                        _4944 = _4925.z;
                    }
                    else
                    {
                        float _4942;
                        if (Material.lookData[29].x > 0.5)
                        {
                            _4942 = _4925.y;
                        }
                        else
                        {
                            _4942 = _4925.x;
                        }
                        _4944 = _4942;
                    }
                    _4946 = _4944;
                }
                float4 _4951 = lookImage_rough_texture.sample(lookSampler_rough_texture, _722);
                float _4976;
                if (Material.lookData[29].y > 2.5)
                {
                    _4976 = _4951.w;
                }
                else
                {
                    float _4974;
                    if (Material.lookData[29].y > 1.5)
                    {
                        _4974 = _4951.z;
                    }
                    else
                    {
                        float _4972;
                        if (Material.lookData[29].y > 0.5)
                        {
                            _4972 = _4951.y;
                        }
                        else
                        {
                            _4972 = _4951.x;
                        }
                        _4974 = _4972;
                    }
                    _4976 = _4974;
                }
                float _4981;
                if (Material.lookData[29].z > 0.5)
                {
                    _4981 = 1.0 - _4976;
                }
                else
                {
                    _4981 = _4976;
                }
                float _4983 = fast::clamp(_4981 * Material.lookData[28].w, 0.0500000007450580596923828125, 1.0);
                float3 _4987 = mix(float3(0.039999999105930328369140625), _2761.xyz, float3((Material.lookData[28].z * _733.y) * _4946));
                float3 _4989 = reflect(-_587, _916);
                float _4998 = _4989.y;
                float _5008 = (_4998 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (_4983 * 0.5));
                _5028 = _4903 + (((mix(Material.lookData[32].xyz, Material.lookData[31].xyz, float3(fast::clamp((_4998 / ((0.0599999986588954925537109375 + (_4983 * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[31].xyz * ((exp((-_5008) * _5008) * 0.60000002384185791015625) * (1.0 - (_4983 * 0.699999988079071044921875))))) * (_4987 + ((float3(1.0) - _4987) * (powr(1.00010001659393310546875 - _918, 5.0) * (1.0 - _4983))))) * (Material.lookData[30].x * _733.x));
            }
            else
            {
                _5028 = _4903;
            }
            float3 _5219;
            if (Material.lookData[37].x > 0.0)
            {
                float3 _5036 = float3(0.0, 1.0, 0.0) - (_916 * _916.y);
                float3 _5068;
                if (Material.lookData[40].y > 0.5)
                {
                    float3 _5048 = dfdx(_591);
                    float3 _5049 = dfdy(_591);
                    float3 _5062 = (cross(_5049, _916) * dfdx(_722).y) + (cross(_916, _5048) * dfdy(_722).y);
                    _5068 = _5062 * (((dot(_916, cross(_5048, _5049)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_5062, _5062) + 9.9999999600419720025001879548654e-13));
                }
                else
                {
                    _5068 = _5036 / float3(sqrt(dot(_5036, _5036) + 9.9999997473787516355514526367188e-05));
                }
                float _5072 = _722.x * Material.lookData[40].x;
                float _5073 = floor(_5072);
                float _5074 = _5072 - _5073;
                float _5077 = floor((_5073 * 10.0) + 0.5);
                float _5082 = _5077 - (floor((_5077 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5083 = floor(73.5);
                float _5088 = _5083 - (floor((_5083 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5091 = ((34.0 * _5082) + 1.0) * _5082;
                float _5097 = (_5091 - (floor((_5091 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5088;
                float _5102 = _5097 - (floor((_5097 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5105 = ((34.0 * _5102) + 1.0) * _5102;
                float _5111 = (_5105 - (floor((_5105 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5082;
                float _5116 = _5111 - (floor((_5111 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5119 = ((34.0 * _5116) + 1.0) * _5116;
                float _5129 = floor(((_5073 + 1.0) * 10.0) + 0.5);
                float _5134 = _5129 - (floor((_5129 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5137 = ((34.0 * _5134) + 1.0) * _5134;
                float _5143 = (_5137 - (floor((_5137 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5088;
                float _5148 = _5143 - (floor((_5143 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5151 = ((34.0 * _5148) + 1.0) * _5148;
                float _5157 = (_5151 - (floor((_5151 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5134;
                float _5162 = _5157 - (floor((_5157 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5165 = ((34.0 * _5162) + 1.0) * _5162;
)msl")
        + std::string(R"msl(                float _5199 = dot(fast::normalize(_5068 + (_916 * ((((mix((_5119 - (floor((_5119 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_5165 - (floor((_5165 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_5074 * _5074) * (3.0 - (2.0 * _5074))) - 0.5) * Material.lookData[39].w) * 0.5) - Material.lookData[39].x))), fast::normalize(_587 + mix(_585, float3(0.0, 0.3499999940395355224609375, 0.0), float3(Material.lookData[39].z))));
                _5219 = _5028 + (Material.lookData[38].xyz * ((((powr(sqrt(fast::clamp(1.0 - (_5199 * _5199), 0.0, 1.0)), 6.0 / (((Material.lookData[39].y * Material.lookData[39].y) * 0.89999997615814208984375) + 0.0040000001899898052215576171875)) * smoothstep(-1.0, 0.0, _5199)) * Material.lookData[37].x) * _733.x) * (0.3499999940395355224609375 + (0.64999997615814208984375 * _3566))));
            }
            else
            {
                _5219 = _5028;
            }
            float3 _5414;
            if (Material.lookData[40].z > 0.0)
            {
                float3 _5227 = float3(0.0, 1.0, 0.0) - (_916 * _916.y);
                float3 _5259;
                if (Material.lookData[40].y > 0.5)
                {
                    float3 _5239 = dfdx(_591);
                    float3 _5240 = dfdy(_591);
                    float3 _5253 = (cross(_5240, _916) * dfdx(_722).y) + (cross(_916, _5239) * dfdy(_722).y);
                    _5259 = _5253 * (((dot(_916, cross(_5239, _5240)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_5253, _5253) + 9.9999999600419720025001879548654e-13));
                }
                else
                {
                    _5259 = _5227 / float3(sqrt(dot(_5227, _5227) + 9.9999997473787516355514526367188e-05));
                }
                float _5264 = (_722.x * Material.lookData[40].x) + 17.0;
                float _5265 = floor(_5264);
                float _5266 = _5264 - _5265;
                float _5269 = floor((_5265 * 10.0) + 0.5);
                float _5274 = _5269 - (floor((_5269 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5275 = floor(73.5);
                float _5280 = _5275 - (floor((_5275 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5283 = ((34.0 * _5274) + 1.0) * _5274;
                float _5289 = (_5283 - (floor((_5283 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5280;
                float _5294 = _5289 - (floor((_5289 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5297 = ((34.0 * _5294) + 1.0) * _5294;
                float _5303 = (_5297 - (floor((_5297 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5274;
                float _5308 = _5303 - (floor((_5303 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5311 = ((34.0 * _5308) + 1.0) * _5308;
                float _5321 = floor(((_5265 + 1.0) * 10.0) + 0.5);
                float _5326 = _5321 - (floor((_5321 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5329 = ((34.0 * _5326) + 1.0) * _5326;
                float _5335 = (_5329 - (floor((_5329 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5280;
                float _5340 = _5335 - (floor((_5335 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5343 = ((34.0 * _5340) + 1.0) * _5340;
                float _5349 = (_5343 - (floor((_5343 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5326;
                float _5354 = _5349 - (floor((_5349 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5357 = ((34.0 * _5354) + 1.0) * _5354;
                float _5388 = fast::clamp(Material.lookData[39].y * 1.60000002384185791015625, 0.0, 1.0);
                float _5394 = dot(fast::normalize(_5259 + (_916 * ((((mix((_5311 - (floor((_5311 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_5357 - (floor((_5357 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_5266 * _5266) * (3.0 - (2.0 * _5266))) - 0.5) * Material.lookData[39].w) * 0.5) - Material.lookData[42].x))), fast::normalize(_587 + mix(_585, float3(0.0, 0.3499999940395355224609375, 0.0), float3(Material.lookData[39].z))));
                _5414 = _5219 + ((_2761.xyz * Material.lookData[41].xyz) * ((((powr(sqrt(fast::clamp(1.0 - (_5394 * _5394), 0.0, 1.0)), 6.0 / (((_5388 * _5388) * 0.89999997615814208984375) + 0.0040000001899898052215576171875)) * smoothstep(-1.0, 0.0, _5394)) * Material.lookData[40].z) * _733.x) * (0.3499999940395355224609375 + (0.64999997615814208984375 * _3566))));
            }
            else
            {
                _5414 = _5219;
            }
            float3 _5435;
            if (Material.lookData[52].x > 0.0)
            {
                _5435 = _5414 + (Material.lookData[53].xyz * (((powr(1.00010001659393310546875 - _918, Material.lookData[54].x) * Material.lookData[52].x) * _733.x) * (0.3499999940395355224609375 + (0.64999997615814208984375 * _3566))));
            }
            else
            {
                _5435 = _5414;
            }
            float3 _5502;
            if (Material.lookData[54].y > 0.0)
            {
                float3 _5445 = dfdx(_591);
                float3 _5446 = dfdy(_591);
                float2 _5447 = dfdx(_722);
                float2 _5448 = dfdy(_722);
                float3 _5453 = cross(_5446, _916);
                float3 _5454 = cross(_916, _5445);
                bool _5455 = false;
                bool _5456 = true;
                float3 _5471;
                if ((isunordered(Material.lookData[54].w, 0.5) || Material.lookData[54].w <= 0.5))
                {
                    _5471 = (_5453 * _5447.y) + (_5454 * _5448.y);
                }
                else
                {
                    _5471 = (_5453 * _5447.x) + (_5454 * _5448.x);
                }
                float _5482 = dot(fast::normalize(_5471 * (((dot(_916, cross(_5445, _5446)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_5471, _5471) + 9.9999999600419720025001879548654e-13))), _4221);
                _5502 = _5435 + (((_2761.xyz * 0.699999988079071044921875) + float3(0.1500000059604644775390625)) * ((((powr(sqrt(fast::clamp(1.0 - (_5482 * _5482), 0.0, 1.0)), 6.0 / (((Material.lookData[54].z * Material.lookData[54].z) * 0.89999997615814208984375) + 0.0040000001899898052215576171875)) * smoothstep(-1.0, 0.0, _5482)) * Material.lookData[54].y) * _733.x) * (0.25 + (0.75 * _3566))));
            }
            else
            {
                _5502 = _5435;
            }
            bool _5505 = Material.lookData[33].z > 0.0;
            bool _5511;
            if (_5505)
            {
                _5511 = Material.lookData[72].w > 0.5;
            }
            else
            {
                _5511 = false;
            }
            float3 _5549;
            if (_5511)
            {
                float4 _5519 = lookImage_matcap1_texture.sample(lookSampler_matcap1_texture, ((_927 * float2(0.4900000095367431640625, -0.4900000095367431640625)) + float2(0.5)));
                float3 _5524 = _5519.xyz * Material.lookData[34].xyz;
                float3 _5529 = _5502 + _5524;
                float3 _5546;
                if (Material.lookData[33].w > 2.5)
                {
                    _5546 = _5524;
                }
                else
                {
                    float3 _5545;
                    if (Material.lookData[33].w > 1.5)
                    {
                        _5545 = _5529 - (_5502 * _5524);
                    }
                    else
                    {
                        float3 _5542;
                        if (Material.lookData[33].w > 0.5)
                        {
                            _5542 = _5502 * _5524;
                        }
                        else
                        {
                            _5542 = _5529;
                        }
                        _5545 = _5542;
                    }
                    _5546 = _5545;
                }
                _5549 = mix(_5502, _5546, float3(Material.lookData[33].z * _744.x));
            }
            else
            {
                _5549 = _5502;
            }
            bool _5555;
            if (_5505)
            {
                _5555 = Material.lookData[72].w < 0.5;
            }
            else
            {
                _5555 = false;
            }
            float3 _5599;
            if (_5555)
            {
                float2 _5558 = _927 - float2(-0.3499999940395355224609375, 0.449999988079071044921875);
                float _5562 = fast::clamp(1.0 - (dot(_5558, _5558) * 2.599999904632568359375), 0.0, 1.0);
                float3 _5574 = float3(((_5562 * _5562) * 0.89999997615814208984375) + (fast::clamp((_926 * 0.5) + 0.20000000298023223876953125, 0.0, 1.0) * 0.1500000059604644775390625)) * Material.lookData[34].xyz;
                float3 _5579 = _5549 + _5574;
                float3 _5596;
                if (Material.lookData[33].w > 2.5)
                {
                    _5596 = _5574;
                }
                else
                {
                    float3 _5595;
                    if (Material.lookData[33].w > 1.5)
                    {
                        _5595 = _5579 - (_5549 * _5574);
                    }
                    else
                    {
                        float3 _5592;
                        if (Material.lookData[33].w > 0.5)
                        {
                            _5592 = _5549 * _5574;
                        }
                        else
                        {
                            _5592 = _5579;
                        }
                        _5595 = _5592;
                    }
                    _5596 = _5595;
                }
                _5599 = mix(_5549, _5596, float3(Material.lookData[33].z * _744.x));
            }
            else
            {
                _5599 = _5549;
            }
            bool _5602 = Material.lookData[35].x > 0.0;
            bool _5608;
            if (_5602)
            {
                _5608 = Material.lookData[73].x > 0.5;
            }
            else
            {
                _5608 = false;
            }
            float3 _5646;
            if (_5608)
            {
                float4 _5616 = lookImage_matcap2_texture.sample(lookSampler_matcap2_texture, ((_927 * float2(0.4900000095367431640625, -0.4900000095367431640625)) + float2(0.5)));
                float3 _5621 = _5616.xyz * Material.lookData[36].xyz;
                float3 _5626 = _5599 + _5621;
                float3 _5643;
                if (Material.lookData[35].y > 2.5)
                {
                    _5643 = _5621;
                }
                else
                {
                    float3 _5642;
                    if (Material.lookData[35].y > 1.5)
                    {
                        _5642 = _5626 - (_5599 * _5621);
                    }
                    else
                    {
                        float3 _5639;
                        if (Material.lookData[35].y > 0.5)
                        {
                            _5639 = _5599 * _5621;
                        }
                        else
                        {
                            _5639 = _5626;
                        }
                        _5642 = _5639;
                    }
                    _5643 = _5642;
                }
                _5646 = mix(_5599, _5643, float3(Material.lookData[35].x * _744.y));
            }
            else
            {
                _5646 = _5599;
            }
            bool _5652;
            if (_5602)
            {
                _5652 = Material.lookData[73].x < 0.5;
            }
            else
            {
)msl")
        + std::string(R"msl(                _5652 = false;
            }
            float3 _5696;
            if (_5652)
            {
                float2 _5655 = _927 - float2(-0.3499999940395355224609375, 0.449999988079071044921875);
                float _5659 = fast::clamp(1.0 - (dot(_5655, _5655) * 2.599999904632568359375), 0.0, 1.0);
                float3 _5671 = float3(((_5659 * _5659) * 0.89999997615814208984375) + (fast::clamp((_926 * 0.5) + 0.20000000298023223876953125, 0.0, 1.0) * 0.1500000059604644775390625)) * Material.lookData[36].xyz;
                float3 _5676 = _5646 + _5671;
                float3 _5693;
                if (Material.lookData[35].y > 2.5)
                {
                    _5693 = _5671;
                }
                else
                {
                    float3 _5692;
                    if (Material.lookData[35].y > 1.5)
                    {
                        _5692 = _5676 - (_5646 * _5671);
                    }
                    else
                    {
                        float3 _5689;
                        if (Material.lookData[35].y > 0.5)
                        {
                            _5689 = _5646 * _5671;
                        }
                        else
                        {
                            _5689 = _5676;
                        }
                        _5692 = _5689;
                    }
                    _5693 = _5692;
                }
                _5696 = mix(_5646, _5693, float3(Material.lookData[35].x * _744.y));
            }
            else
            {
                _5696 = _5646;
            }
            float3 _5723;
            if (Material.lookData[59].z > 0.0)
            {
                float _5704 = 1.0 - _918;
                float _5706 = (Material.lookData[59].w * _5704) * 6.283185482025146484375;
                _5723 = _5696 + ((float3(0.5) + (cos(float3(_5706, _5706 + 2.094399929046630859375, _5706 + 4.188789844512939453125)) * 0.5)) * (((Material.lookData[59].z * _744.w) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _5704))) * (0.4000000059604644775390625 + (0.60000002384185791015625 * _3566))));
            }
            else
            {
                _5723 = _5696;
            }
            float3 _5801;
            if (Material.lookData[33].x > 0.0)
            {
                float _5732 = 0.039999999105930328369140625 + (0.959999978542327880859375 * powr(1.00010001659393310546875 - _918, 5.0));
                float _5735 = fast::clamp(_4222, 0.0, 1.0);
                float _5737 = fast::clamp(dot(_585, _4221), 0.0, 1.0);
                float _5738 = Material.lookData[33].y * Material.lookData[33].y;
                float _5740 = _5738 * _5738;
                float _5743 = ((_5735 * _5735) * (_5740 - 1.0)) + 1.00010001659393310546875;
                float3 _5766 = reflect(-_587, _916);
                float _5775 = _5766.y;
                float _5785 = (_5775 - 0.119999997317790985107421875) / (0.100000001490116119384765625 + (Material.lookData[33].y * 0.5));
                _5801 = (_5723 * (1.0 - ((_5732 * 0.5) * Material.lookData[33].x))) + ((float3(((precise::min(_5740 / (((_5743 * _5743) * precise::max(0.100000001490116119384765625, _5737 * _5737)) * ((_5738 * 4.0) + 2.0)), 24.0) * fast::clamp(_1196 * 2.0, 0.0, 1.0)) * (0.1500000059604644775390625 + (0.85000002384185791015625 * _3319))) * 0.300000011920928955078125) + ((mix(Material.lookData[32].xyz, Material.lookData[31].xyz, float3(fast::clamp((_5775 / ((0.0599999986588954925537109375 + (Material.lookData[33].y * 0.60000002384185791015625)) * 2.0)) + 0.5, 0.0, 1.0))) + (Material.lookData[31].xyz * ((exp((-_5785) * _5785) * 0.60000002384185791015625) * (1.0 - (Material.lookData[33].y * 0.699999988079071044921875))))) * _5732)) * (Material.lookData[33].x * _733.x));
            }
            else
            {
                _5801 = _5723;
            }
            float3 _6094;
            if (_1185)
            {
                float _5804 = fast::clamp(_4222, 0.0, 1.0);
                float _5806 = fast::clamp(dot(_585, _4221), 0.0, 1.0);
                float _5809 = ((_5804 * _5804) * (-0.99385344982147216796875)) + 1.00010001659393310546875;
                float2 _5832 = float2((_722.x * 34.0) + (_722.y * 11.0), (_722.y * 34.0) - (_722.x * 11.0));
                float2 _5833 = floor(_5832);
                float2 _5834 = _5833 + float2(8.80000019073486328125, 3.400000095367431640625);
                float _5838 = floor((_5834.x * 10.0) + 0.5);
                float _5843 = _5838 - (floor((_5838 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5847 = floor((_5834.y * 10.0) + 0.5);
                float _5855 = ((34.0 * _5843) + 1.0) * _5843;
                float _5861 = (_5855 - (floor((_5855 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_5847 - (floor((_5847 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _5866 = _5861 - (floor((_5861 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5869 = ((34.0 * _5866) + 1.0) * _5866;
                float _5875 = (_5869 - (floor((_5869 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5843;
                float _5880 = _5875 - (floor((_5875 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5883 = ((34.0 * _5880) + 1.0) * _5880;
                float _5890 = 0.0599999986588954925537109375 + ((_5883 - (floor((_5883 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.000553633202798664569854736328125);
                float _5895 = floor((_5833.x * 10.0) + 0.5);
                float _5900 = _5895 - (floor((_5895 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5904 = floor((_5833.y * 10.0) + 0.5);
                float _5912 = ((34.0 * _5900) + 1.0) * _5900;
                float _5918 = (_5912 - (floor((_5912 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_5904 - (floor((_5904 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _5923 = _5918 - (floor((_5918 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5926 = ((34.0 * _5923) + 1.0) * _5923;
                float _5932 = (_5926 - (floor((_5926 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5900;
                float _5937 = _5932 - (floor((_5932 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5940 = ((34.0 * _5937) + 1.0) * _5937;
                float2 _5948 = _5833 + float2(5.099999904632568359375, 9.19999980926513671875);
                float _5952 = floor((_5948.x * 10.0) + 0.5);
                float _5957 = _5952 - (floor((_5952 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5961 = floor((_5948.y * 10.0) + 0.5);
                float _5969 = ((34.0 * _5957) + 1.0) * _5957;
                float _5975 = (_5969 - (floor((_5969 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_5961 - (floor((_5961 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _5980 = _5975 - (floor((_5975 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5983 = ((34.0 * _5980) + 1.0) * _5980;
                float _5989 = (_5983 - (floor((_5983 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _5957;
                float _5994 = _5989 - (floor((_5989 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _5997 = ((34.0 * _5994) + 1.0) * _5994;
                float2 _6006 = fract(_5832) - float2(0.25 + ((_5940 - (floor((_5940 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.001730103860609233379364013671875), 0.25 + ((_5997 - (floor((_5997 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.001730103860609233379364013671875));
                float2 _6007 = _5833 + float2(2.7000000476837158203125, 1.2999999523162841796875);
                float _6011 = floor((_6007.x * 10.0) + 0.5);
                float _6016 = _6011 - (floor((_6011 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6020 = floor((_6007.y * 10.0) + 0.5);
                float _6028 = ((34.0 * _6016) + 1.0) * _6016;
                float _6034 = (_6028 - (floor((_6028 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6020 - (floor((_6020 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6039 = _6034 - (floor((_6034 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6042 = ((34.0 * _6039) + 1.0) * _6039;
                float _6048 = (_6042 - (floor((_6042 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6016;
                float _6053 = _6048 - (floor((_6048 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6056 = ((34.0 * _6053) + 1.0) * _6053;
                float _6074;
                if (((_6056 - (floor((_6056 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375) < (Material.lookData[50].y * 0.449999988079071044921875))
                {
                    _6074 = fast::clamp(1.0 - (length(_6006) / _5890), 0.0, 1.0);
                }
                else
                {
                    _6074 = 0.0;
                }
                _6094 = _5801 + (float3(1.0) * ((((((precise::min(0.0026567080058157444000244140625 / ((_5809 * _5809) * precise::max(0.100000001490116119384765625, _5806 * _5806)), 24.0) * fast::clamp(_1196 * 2.0, 0.0, 1.0)) * 0.25) + (powr(1.00010001659393310546875 - _918, 4.0) * 0.3499999940395355224609375)) + (((_6074 * 0.3499999940395355224609375) + (smoothstep(0.3499999940395355224609375, 0.60000002384185791015625, _6074) * fast::clamp(1.0 - (length(_6006 - float2(-0.02999999932944774627685546875, -0.039999999105930328369140625)) / (_5890 * 0.5)), 0.0, 1.0))) * (0.3499999940395355224609375 + (0.64999997615814208984375 * _3566)))) * Material.lookData[50].x) * _733.x));
            }
            else
            {
                _6094 = _5801;
            }
            float3 _6489;
            if (Material.lookData[57].y > 0.0)
            {
                float2 _6102 = _722 * Material.lookData[59].x;
                float2 _6103 = floor(_6102);
                float _6107 = floor((_6103.x * 10.0) + 0.5);
                float _6112 = _6107 - (floor((_6107 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6116 = floor((_6103.y * 10.0) + 0.5);
                float _6124 = ((34.0 * _6112) + 1.0) * _6112;
                float _6130 = (_6124 - (floor((_6124 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6116 - (floor((_6116 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6135 = _6130 - (floor((_6130 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6138 = ((34.0 * _6135) + 1.0) * _6135;
                float _6144 = (_6138 - (floor((_6138 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6112;
                float _6149 = _6144 - (floor((_6144 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6152 = ((34.0 * _6149) + 1.0) * _6149;
                float2 _6159 = _6103 + float2(3.099999904632568359375, 8.69999980926513671875);
                float _6163 = floor((_6159.x * 10.0) + 0.5);
                float _6168 = _6163 - (floor((_6163 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6172 = floor((_6159.y * 10.0) + 0.5);
                float _6180 = ((34.0 * _6168) + 1.0) * _6168;
                float _6186 = (_6180 - (floor((_6180 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6172 - (floor((_6172 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6191 = _6186 - (floor((_6186 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6194 = ((34.0 * _6191) + 1.0) * _6191;
)msl")
        + std::string(R"msl(                float _6200 = (_6194 - (floor((_6194 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6168;
                float _6205 = _6200 - (floor((_6200 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6208 = ((34.0 * _6205) + 1.0) * _6205;
                float2 _6215 = _6103 + float2(7.69999980926513671875, 1.89999997615814208984375);
                float _6219 = floor((_6215.x * 10.0) + 0.5);
                float _6224 = _6219 - (floor((_6219 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6228 = floor((_6215.y * 10.0) + 0.5);
                float _6236 = ((34.0 * _6224) + 1.0) * _6224;
                float _6242 = (_6236 - (floor((_6236 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6228 - (floor((_6228 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6247 = _6242 - (floor((_6242 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6250 = ((34.0 * _6247) + 1.0) * _6247;
                float _6256 = (_6250 - (floor((_6250 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6224;
                float _6261 = _6256 - (floor((_6256 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6264 = ((34.0 * _6261) + 1.0) * _6261;
                float3 _6273 = (float3((_6152 - (floor((_6152 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_6208 - (floor((_6208 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, (_6264 - (floor((_6264 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375) * 2.0) - float3(1.0);
                float2 _6275 = _6103 + float2(1.7000000476837158203125, 6.099999904632568359375);
                float _6279 = floor((_6275.x * 10.0) + 0.5);
                float _6284 = _6279 - (floor((_6279 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6288 = floor((_6275.y * 10.0) + 0.5);
                float _6296 = ((34.0 * _6284) + 1.0) * _6284;
                float _6302 = (_6296 - (floor((_6296 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6288 - (floor((_6288 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6307 = _6302 - (floor((_6302 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6310 = ((34.0 * _6307) + 1.0) * _6307;
                float _6316 = (_6310 - (floor((_6310 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6284;
                float _6321 = _6316 - (floor((_6316 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6324 = ((34.0 * _6321) + 1.0) * _6321;
                float2 _6332 = _6103 + float2(9.19999980926513671875, 2.2999999523162841796875);
                float _6336 = floor((_6332.x * 10.0) + 0.5);
                float _6341 = _6336 - (floor((_6336 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6345 = floor((_6332.y * 10.0) + 0.5);
                float _6353 = ((34.0 * _6341) + 1.0) * _6341;
                float _6359 = (_6353 - (floor((_6353 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6345 - (floor((_6345 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6364 = _6359 - (floor((_6359 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6367 = ((34.0 * _6364) + 1.0) * _6364;
                float _6373 = (_6367 - (floor((_6367 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6341;
                float _6378 = _6373 - (floor((_6373 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6381 = ((34.0 * _6378) + 1.0) * _6378;
                float2 _6390 = fract(_6102) - float2(0.3499999940395355224609375 + ((_6324 - (floor((_6324 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.001038062386214733123779296875), 0.3499999940395355224609375 + ((_6381 - (floor((_6381 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.001038062386214733123779296875));
                float2 _6391 = _6103 + float2(11.30000019073486328125, 4.19999980926513671875);
                float _6395 = floor((_6391.x * 10.0) + 0.5);
                float _6400 = _6395 - (floor((_6395 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6404 = floor((_6391.y * 10.0) + 0.5);
                float _6412 = ((34.0 * _6400) + 1.0) * _6400;
                float _6418 = (_6412 - (floor((_6412 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6404 - (floor((_6404 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6423 = _6418 - (floor((_6418 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6426 = ((34.0 * _6423) + 1.0) * _6423;
                float _6432 = (_6426 - (floor((_6426 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6400;
                float _6437 = _6432 - (floor((_6432 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6440 = ((34.0 * _6437) + 1.0) * _6437;
                _6489 = _6094 + (Material.lookData[58].xyz * ((((((powr(fast::clamp(dot(fast::normalize(_916 + (_6273 * 0.449999988079071044921875)), _4221), 0.0, 1.0) + 9.9999997473787516355514526367188e-05, 60.0) + (0.07999999821186065673828125 * powr(fast::clamp(dot(fast::normalize(_6273 + (_587 * 0.4000000059604644775390625)), _587), 0.0, 1.0) + 9.9999997473787516355514526367188e-05, 24.0))) * float(((_6440 - (floor((_6440 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375) < Material.lookData[59].y)) * fast::clamp(1.0 - (dot(_6390, _6390) * 9.0), 0.0, 1.0)) * fast::clamp(1.5 - precise::max(fwidth(_6102.x), fwidth(_6102.y)), 0.0, 1.0)) * Material.lookData[57].y) * _744.w));
            }
            else
            {
                _6489 = _6094;
            }
            float3 _6601;
            if (Material.lookData[60].x > 0.0)
            {
                float3 _6501 = floor((reflect(-_587, _916) * Material.lookData[62].x) + float3(0.5));
                float _6503 = _6501.z;
                float2 _6507 = _6501.xy + float2(_6503 * 3.7000000476837158203125, _6503 * 1.89999997615814208984375);
                float _6511 = floor((_6507.x * 10.0) + 0.5);
                float _6516 = _6511 - (floor((_6511 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6520 = floor((_6507.y * 10.0) + 0.5);
                float _6528 = ((34.0 * _6516) + 1.0) * _6516;
                float _6534 = (_6528 - (floor((_6528 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + (_6520 - (floor((_6520 + 0.5) * 0.00346020772121846675872802734375) * 289.0));
                float _6539 = _6534 - (floor((_6534 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6542 = ((34.0 * _6539) + 1.0) * _6539;
                float _6548 = (_6542 - (floor((_6542 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) + _6516;
                float _6553 = _6548 - (floor((_6548 + 0.5) * 0.00346020772121846675872802734375) * 289.0);
                float _6556 = ((34.0 * _6553) + 1.0) * _6553;
                float _6569 = fast::clamp(_4222, 0.0, 1.0);
                float _6571 = fast::clamp(dot(_585, _4221), 0.0, 1.0);
                float _6574 = ((_6569 * _6569) * (-0.999792635440826416015625)) + 1.00010001659393310546875;
                _6601 = _6489 + ((((Material.lookData[61].xyz * ((_2761.xyz * 0.699999988079071044921875) + float3(0.300000011920928955078125))) * ((powr((_6556 - (floor((_6556 + 0.5) * 0.00346020772121846675872802734375) * 289.0)) * 0.00346020772121846675872802734375, 5.0) * 1.39999997615814208984375) + (powr(1.00010001659393310546875 - _918, 3.0) * 0.60000002384185791015625))) + float3((precise::min(0.000100777600891888141632080078125 / ((_6574 * _6574) * precise::max(0.100000001490116119384765625, _6571 * _6571)), 24.0) * fast::clamp(_1196 * 2.0, 0.0, 1.0)) * 0.119999997317790985107421875)) * ((Material.lookData[60].x * _744.w) * (0.449999988079071044921875 + (0.550000011920928955078125 * _3566))));
            }
            else
            {
                _6601 = _6489;
            }
            float3 _6706;
            if (Material.lookData[63].x > 0.0)
            {
                float2 _6620 = _722 - float2(Material.lookData[67].x, Material.lookData[67].y);
                float2 _6628;
                if (Material.lookData[67].w > 1.5)
                {
                    _6628 = float2(Material.lookData[68].x, Material.lookData[68].y);
                }
                else
                {
                    _6628 = float2(1.0 - Material.lookData[67].x, Material.lookData[67].y);
                }
                float2 _6629 = _722 - _6628;
                bool _6636;
                if (Material.lookData[67].w > 0.5)
                {
                    _6636 = dot(_6629, _6629) < dot(_6620, _6620);
                }
                else
                {
                    _6636 = false;
                }
                float2 _6640 = select(_6620, _6629, bool2(_6636)) / float2(Material.lookData[67].z);
                float3 _6641 = dfdx(_591);
                float3 _6642 = dfdy(_591);
                float3 _6655 = (cross(_6642, _916) * dfdx(_722).x) + (cross(_916, _6641) * dfdy(_722).x);
                float3 _6662 = dfdx(_591);
                float3 _6663 = dfdy(_591);
                float3 _6676 = (cross(_6663, _916) * dfdx(_722).y) + (cross(_916, _6662) * dfdy(_722).y);
                float2 _6683 = float2(dot(_585, _6655 * (((dot(_916, cross(_6641, _6642)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_6655, _6655) + 9.9999999600419720025001879548654e-13))), dot(_585, _6676 * (((dot(_916, cross(_6662, _6663)) < 0.0) ? (-1.0) : 1.0) / sqrt(dot(_6676, _6676) + 9.9999999600419720025001879548654e-13))));
                float _6684 = length(_6640);
                float _6691 = fast::clamp((-dot(_6640, _6683)) / ((_6684 * length(_6683)) + 0.001000000047497451305389404296875), 0.0, 1.0);
                _6706 = _6601 + ((_2761.xyz * Material.lookData[64].xyz) * (((((_6691 * _6691) * smoothstep(0.1500000059604644775390625, 0.60000002384185791015625, _6684)) * (1.0 - smoothstep(0.800000011920928955078125, 1.0499999523162841796875, _6684))) * Material.lookData[63].x) * 1.5));
            }
            else
            {
                _6706 = _6601;
            }
            float3 _6759;
            if (Material.lookData[65].x > 0.0)
            {
                float2 _6725 = _722 - float2(Material.lookData[67].x, Material.lookData[67].y);
                float2 _6733;
                if (Material.lookData[67].w > 1.5)
                {
                    _6733 = float2(Material.lookData[68].x, Material.lookData[68].y);
                }
                else
                {
                    _6733 = float2(1.0 - Material.lookData[67].x, Material.lookData[67].y);
                }
                float2 _6734 = _722 - _6733;
                bool _6741;
                if (Material.lookData[67].w > 0.5)
                {
                    _6741 = dot(_6734, _6734) < dot(_6725, _6725);
                }
                else
                {
                    _6741 = false;
                }
                float2 _6745 = select(_6725, _6734, bool2(_6741)) / float2(Material.lookData[67].z);
                float _6750 = _6745.x;
                _6759 = _6706 * mix(float3(1.0), Material.lookData[66].xyz, float3(smoothstep(0.0500000007450580596923828125, 0.75, ((0.100000001490116119384765625 * _6750) * _6750) - _6745.y) * Material.lookData[65].x));
            }
            else
            {
                _6759 = _6706;
            }
)msl")
        + std::string(R"msl(            float3 _6775 = _6759 + (Material.rim.xyz * ((smoothstep(1.0 - Material.extra.x, 1.0, 1.0 - _918) * Material.rim.w) * (0.5 + (0.5 * _3566))));
            if (Material.switches.w > 2.5)
            {
                if (_2761.w < 0.0199999995529651641845703125)
                {
                    discard_fragment();
                }
                float _6783 = fast::clamp(_2761.w, 0.0, 1.0);
                _7006 = float4(fast::clamp(_6775, float3(0.0), float3(1.0)) * _6783, _6783);
                break;
            }
            float3 _6820;
            if (Material.through.x > 0.0)
            {
                uint2 _6796 = uint2(throughTexture.get_width(), throughTexture.get_height());
                float4 _6811 = throughTexture.read(uint2(int3(min(int2(gl_FragCoord.xy), (int2(int(_6796.x), int(_6796.y)) - int2(1))), 0).xy), 0);
                _6820 = (fast::clamp(_6775, float3(0.0), float3(1.0)) * (1.0 - (_6811.w * Material.through.x))) + (_6811.xyz * Material.through.x);
            }
            else
            {
                _6820 = _6775;
            }
            if (_2761.w < 0.0039215688593685626983642578125)
            {
                discard_fragment();
            }
            _7006 = float4(_6820, _2761.w);
            break;
        }
        bool _6831 = Material.shadowInfo.x > 0.5;
        float4 _6840;
        if (_6831)
        {
            _6840 = Material.color;
        }
        else
        {
            _6840 = Material.color * _472;
        }
        float4 _6847;
        if (Material.switches.x > 0.5)
        {
            _6847 = _6840 * _468;
        }
        else
        {
            _6847 = _6840;
        }
        float4 _6872;
        if (_477)
        {
            _6872 = _6847 * _481;
        }
        else
        {
            float4 _6870;
            if (Material.switches.y > 1.5)
            {
                _6870 = float4(_6847.xyz + _481.xyz, _6847.w * _481.w);
            }
            else
            {
                float4 _6859;
                if (Material.switches.y > 0.5)
                {
                    _6859 = _6847 * _481;
                }
                else
                {
                    _6859 = _6847;
                }
                _6870 = _6859;
            }
            _6872 = _6870;
        }
        float4 _7001;
        if (_6831)
        {
            float3 _6879 = fast::normalize(in.in_var_TEXCOORD5);
            float3 _6883 = fast::normalize(Material.toLight.xyz);
            float4 _6894 = Material.lightMatrix * float4(Material.eyeTime.xyz - in.in_var_TEXCOORD6, 1.0);
            float4 _6897 = _6894 / float4(_6894.w);
            float2 _6903 = float2(1.0 + _6897.x, 1.0 - _6897.y) * 0.5;
            bool _6906 = any(fast::clamp(_6903, float2(0.0), float2(1.0)) != _6903);
            float _6914;
            if (Material.shadowInfo.x > 1.5)
            {
                _6914 = 8000.0 * _6903.y;
            }
            else
            {
                _6914 = 1500.0;
            }
            float2 _6919 = (_6903 * Material.shadowInfo.z) - float2(0.5);
            float2 _6920 = floor(_6919);
            float2 _6921 = _6919 - _6920;
            int2 _6924 = int2(_6920);
            int2 _6925 = int2(int(Material.shadowInfo.z) - 1);
            int2 _6926 = clamp(_6924, int2(0), _6925);
            int2 _6928 = clamp(_6924 + int2(1), int2(0), _6925);
            int _6929 = _6926.x;
            int _6936 = _6928.x;
            float _6942 = _6921.x;
            bool _6964 = false;
            bool _6965 = true;
            bool _6966 = !_6906;
            float _6979;
            if (_6966)
            {
                _6979 = precise::min(fast::clamp(dot(_6879, _6883) * 3.0, 0.0, 1.0), (Material.shadowInfo.y < 0.5) ? 1.0 : (_6966 ? (1.0 - fast::clamp((precise::max(_6897.z - mix(mix(shadowMap.read(uint2(int3(_6929, _6926.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_6936, _6926.y, 0).xy), 0).x, _6942), mix(shadowMap.read(uint2(int3(_6929, _6928.y, 0).xy), 0).x, shadowMap.read(uint2(int3(_6936, _6928.y, 0).xy), 0).x, _6942), _6921.y), 0.0) * _6914) - 0.300000011920928955078125, 0.0, 1.0)) : 1.0));
            }
            else
            {
                _6979 = 1.0;
            }
            float3 _6999 = (_6872.xyz * mix(_486, float3(1.0), float3(_6979))) + (fast::clamp(Material.specular.xyz * powr(precise::max(dot(_6879, fast::normalize(_6883 + fast::normalize(in.in_var_TEXCOORD6))), 0.0), precise::max(Material.specular.w, 0.100000001490116119384765625)), float3(0.0), float3(1.0)) * _6979);
            _7001 = float4(_6999.x, _6999.y, _6999.z, _6872.w);
        }
        else
        {
            float3 _6877 = _6872.xyz + in.in_var_TEXCOORD4;
            _7001 = float4(_6877.x, _6877.y, _6877.z, _6872.w);
        }
        if (_7001.w < 0.0039215688593685626983642578125)
        {
            discard_fragment();
        }
        _7006 = _7001;
        break;
    } while(false);
    out.out_var_SV_Target0 = _7006;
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
    float3 out_var_TEXCOORD2 [[user(locn2)]];
    float3 out_var_TEXCOORD3 [[user(locn3)]];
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
    float4 _46 = Frame.toScreen * float4(in.in_var_TEXCOORD0, 1.0);
    float _60;
    if (Frame.shiftWorld.w < 0.0)
    {
        _60 = float(dot(in.in_var_TEXCOORD1, Frame.shiftWorld.xyz) > 0.0);
    }
    else
    {
        _60 = Frame.shiftWorld.w;
    }
    float2 _66 = _46.xy + (Frame.shiftClip.xy * _60);
    out.gl_Position = float4(_66.x, _66.y, _46.z, _46.w);
    out.out_var_TEXCOORD0 = _46.zw;
    out.out_var_TEXCOORD1 = in.in_var_TEXCOORD2;
    out.out_var_TEXCOORD2 = in.in_var_TEXCOORD1;
    out.out_var_TEXCOORD3 = in.in_var_TEXCOORD0;
    return out;
}

)msl");
    return text.c_str();
}

// fake.frag.hlsl
inline const char* FakeFragmentMsl() {
    static const std::string text =
        std::string(R"msl(#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

// Implementation of the GLSL radians() function
template<typename T>
inline T radians(T d)
{
    return d * T(0.01745329251);
}

struct type_Material
{
    float4 cut;
    float4 light;
    float4 sdfA;
    float4 sdfB;
    float4 front;
    float4 up;
    float4 right;
    float4 center;
    float4 plate;
};

struct main0_out
{
    float out_var_SV_Target0 [[color(0)]];
};

struct main0_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float2 in_var_TEXCOORD1 [[user(locn1)]];
    float3 in_var_TEXCOORD2 [[user(locn2)]];
    float3 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment main0_out main0(main0_in in [[stage_in]], constant type_Material& Material [[buffer(0)]], texture2d<float> baseTexture [[texture(0)]], texture2d<float> sdfTexture [[texture(1)]], sampler baseSampler [[sampler(0)]], sampler sdfSampler [[sampler(1)]])
{
    main0_out out = {};
    float _84;
    if (Material.cut.y > 0.5)
    {
        float4 _76 = baseTexture.sample(baseSampler, in.in_var_TEXCOORD1);
        float _77 = _76.w;
        if (_77 < Material.cut.w)
        {
            discard_fragment();
        }
        _84 = Material.cut.x * _77;
    }
    else
    {
        _84 = Material.cut.x;
    }
    if (_84 < Material.cut.z)
    {
        discard_fragment();
    }
    if (Material.light.w > 0.5)
    {
        bool _99 = Material.front.w > 0.5;
        float4 _107;
        if (_99)
        {
            _107 = sdfTexture.sample(sdfSampler, in.in_var_TEXCOORD1, level(0.0));
        }
        else
        {
            _107 = float4(0.0);
        }
        float4 _119;
        if (_99)
        {
            _119 = sdfTexture.sample(sdfSampler, float2(1.0 - in.in_var_TEXCOORD1.x, in.in_var_TEXCOORD1.y), level(0.0));
        }
        else
        {
            _119 = float4(0.0);
        }
        float3 _123 = fast::normalize(Material.light.xyz);
        float _321;
        do
        {
            float3 _145 = _123 - (Material.up.xyz * dot(_123, Material.up.xyz));
            if (Material.plate.x > 0.5)
            {
                _321 = float((((dot(in.in_var_TEXCOORD3 - Material.center.xyz, Material.right.xyz) >= 0.0) ? 1.0 : (-1.0)) * dot(_145, Material.right.xyz)) < (-sin(radians(Material.plate.y))));
                break;
            }
            float _162 = length(_145);
            if (_162 < 0.17000000178813934326171875)
            {
                _321 = 0.0;
                break;
            }
            float _168 = (dot(fast::normalize(in.in_var_TEXCOORD2), _123) * 0.5) + 0.5;
            float _317;
            if (_99)
            {
                float _176 = fast::clamp(((dot(_123, Material.right.xyz) / Material.sdfA.w) * 0.5) + 0.5, 0.0, 1.0);
                float _182;
                if (Material.sdfA.z > 0.5)
                {
                    _182 = 1.0 - _176;
                }
                else
                {
                    _182 = _176;
                }
                float _185 = precise::max(_107.x, _107.y);
                float _234;
                float _235;
                float _236;
                if (Material.sdfA.x > 4.5)
                {
                    _234 = precise::max(_185, precise::max(_119.x, _119.y));
                    _235 = (_119.x + _119.y) * 0.5;
                    _236 = (_107.x + _107.y) * 0.5;
                }
                else
                {
                    float _231;
                    float _232;
                    float _233;
                    if (Material.sdfA.x > 3.5)
                    {
                        _231 = precise::max(_107.w, _119.w);
                        _232 = _119.w;
                        _233 = _107.w;
                    }
                    else
                    {
                        float _228;
                        float _229;
                        float _230;
                        if (Material.sdfA.x > 2.5)
                        {
                            float _214 = fast::clamp((dot(in.in_var_TEXCOORD3 - Material.center.xyz, Material.right.xyz) * 20.0) + 0.5, 0.0, 1.0);
                            _228 = _185;
                            _229 = mix(_107.y, _107.x, _214);
                            _230 = mix(_107.x, _107.y, _214);
                        }
                        else
                        {
                            bool _221;
                            if (Material.sdfA.x > 0.5)
                            {
                                _221 = Material.sdfA.x < 1.5;
                            }
                            else
                            {
                                _221 = false;
                            }
                            float _226;
                            float _227;
                            if (_221)
                            {
                                _226 = precise::max(_107.x, _119.x);
                                _227 = _119.x;
                            }
                            else
                            {
                                _226 = _185;
                                _227 = _107.y;
                            }
                            _228 = _226;
                            _229 = _227;
                            _230 = _107.x;
                        }
                        _231 = _228;
                        _232 = _229;
                        _233 = _230;
                    }
                    _234 = _231;
                    _235 = _232;
                    _236 = _233;
                }
                bool _238 = Material.sdfA.y > 1.5;
                float _256;
                if (_238)
                {
                    _256 = acos(fast::clamp((2.0 * _236) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                }
                else
                {
                    float _255;
                    if (Material.sdfA.y > 0.5)
                    {
                        _255 = acos(fast::clamp(1.0 - (2.0 * _236), -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        _255 = _236;
                    }
                    _256 = _255;
                }
                float _257 = _256 * 40.0;
                float _283;
                if (_238)
                {
                    _283 = acos(fast::clamp((2.0 * _235) - 1.0, -1.0, 1.0)) * 0.3183098733425140380859375;
                }
                else
                {
                    float _282;
                    if (Material.sdfA.y > 0.5)
                    {
                        _282 = acos(fast::clamp(1.0 - (2.0 * _235), -1.0, 1.0)) * 0.3183098733425140380859375;
                    }
                    else
                    {
                        _282 = _235;
                    }
                    _283 = _282;
                }
                float _284 = _283 * 40.0;
                float _314;
                if (Material.sdfB.z > 0.5)
                {
                    _314 = Material.sdfB.y * fast::clamp(_234 * 40.0, 0.0, 1.0);
                }
                else
                {
                    _314 = Material.sdfB.y;
                }
                _317 = mix(_168, 0.5 + ((mix((_256 + (0.5 * fast::clamp(_257 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _257, 0.0, 1.0)), (_283 + (0.5 * fast::clamp(_284 - 39.0, 0.0, 1.0))) - (0.5 * fast::clamp(1.0 - _284, 0.0, 1.0)), _182) - ((acos(fast::clamp(dot(_145, Material.front.xyz) / precise::max(_162, 9.9999997473787516355514526367188e-05), -1.0, 1.0)) * 0.3183098733425140380859375) * fast::clamp(_162 * 20.0, 0.0, 1.0))) - Material.sdfB.x), _314);
            }
            else
            {
                _317 = _168;
            }
            _321 = float(_317 < Material.sdfB.w);
            break;
        } while(false);
        if (_321 < 0.5)
        {
            discard_fragment();
        }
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

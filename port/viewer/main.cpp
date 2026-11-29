// ===========================================================================
// mds_viewer_min: SDL3＋SDL_GPU＋Dear ImGui の最小の窓
// ===========================================================================
// 描画なしのコア（SimSession）が作った頂点を、SDL_GPU で描く。Windows では
// D3D12、Mac では Metal が選ばれる（どちらも同じこのコード）。
//
//   mds_viewer_min <model.pmx> [motion.vmd] [--screenshot out.bmp] [--frames N]
//
// --screenshot を付けると、N フレーム進めた絵を 1 枚保存して終わる
// （画面を見なくても描画を確かめられるようにするため）。
//
// 絵はいったん自前のテクスチャに描き、それを窓へ写す。保存はそのテクスチャを読む。
// ===========================================================================
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h> // GetCurrentProcessId（記録に残すだけ）
#else
#include <unistd.h>
#endif

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlgpu3.h"

#include "bone_gizmo.hpp"
#include "card_dock.hpp"
#include "file_watch.hpp"
#include "frame_profile.hpp"
#include "fx_export.hpp"
#include "light_rig.hpp"
#include "palette.hpp"
#include "pmx_names.hpp"
#include "effect_paths.hpp"
#include "preferences.hpp"
#include "ray_pmm.hpp"
#include "ray_env.hpp"
#include "value_edit.hpp"
#include "ray_look.hpp"
#include "shader_look.hpp"
#include "self_shadow.hpp"
#include "shading_panel.hpp"
#include "theme_store.hpp"
#include "ui_settings.hpp"
#include "hang_watch.hpp"
#include "ortho_grid.hpp"
#include "sim_session.hpp"
#include "texture_cache.hpp"
#include "ui_theme.hpp"
#include "view_tools.hpp"
#include "vmd_list.hpp"

#include "shaders/msl_gen.hpp" // Mac（Metal）用。HLSL から tools/gen_msl.py で作る
#if defined(MDS_VIEWER_HAS_DXIL)
#include "cast.frag.dxil.h"
#include "cast.vert.dxil.h"
#include "fake.frag.dxil.h"
#include "fake.vert.dxil.h"
#include "ray.frag.dxil.h"
#include "alt.frag.dxil.h"
#include "alt_cast.frag.dxil.h"
#include "alt_cast.vert.dxil.h"
#include "alt_drop.frag.dxil.h"
#include "alt_depth.frag.dxil.h"
#include "alt_ao.frag.dxil.h"
#include "alt_edge.vert.dxil.h"
#include "sky.frag.dxil.h"
#include "sky.vert.dxil.h"
#include "edge.frag.dxil.h"
#include "edge.vert.dxil.h"
#include "model.frag.dxil.h"
#include "shadow.frag.dxil.h"
#include "model.vert.dxil.h"
#include "wire.frag.dxil.h"
#include "weight.vert.dxil.h"
#include "weight.frag.dxil.h"
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace {

// ---- D3D 式（左手系・行ベクトル）の小さな行列 --------------------------------
struct Matrix {
    float m[4][4];
};
Matrix Multiply(const Matrix& a, const Matrix& b) {
    Matrix r{};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            for (int k = 0; k < 4; ++k)
                r.m[i][j] += a.m[i][k] * b.m[k][j];
    return r;
}
struct Vec3 {
    float x, y, z;
};
Vec3 Sub(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 Cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
float Dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 Normalize(Vec3 a) {
    const float n = std::sqrt(Dot(a, a));
    return n > 0 ? Vec3{a.x / n, a.y / n, a.z / n} : a;
}
Matrix LookAtLH(Vec3 eye, Vec3 at, Vec3 up) {
    const Vec3 z = Normalize(Sub(at, eye));
    const Vec3 x = Normalize(Cross(up, z));
    const Vec3 y = Cross(z, x);
    return {{{x.x, y.x, z.x, 0},
             {x.y, y.y, z.y, 0},
             {x.z, y.z, z.z, 0},
             {-Dot(x, eye), -Dot(y, eye), -Dot(z, eye), 1}}};
}
Matrix OrthoLH(float width, float height, float zNear, float zFar) {
    const float q = 1.0f / (zFar - zNear);
    return {{{2.0f / width, 0, 0, 0}, {0, 2.0f / height, 0, 0}, {0, 0, q, 0}, {0, 0, -zNear * q, 1}}};
}
Matrix PerspectiveFovLH(float fovY, float aspect, float zNear, float zFar) {
    const float ys = 1.0f / std::tan(fovY * 0.5f);
    const float q = zFar / (zFar - zNear);
    return {{{ys / aspect, 0, 0, 0}, {0, ys, 0, 0}, {0, 0, q, 1}, {0, 0, -zNear * q, 0}}};
}

// MMD と同じ初期値: 注視点 (0, 10, 0)、距離 45、視野角 30 度。モデルは -Z を向く。
struct OrbitCamera {
    Vec3 target{0, 10, 0};
    float distance = 45.0f;
    float yaw = 0.0f;
    float pitch = 0.0f;
    // 画面の右・上への平行移動（モデルの長さ）。注視点は動かさず、見ている場所だけずらす。
    float panX = 0.0f, panY = 0.0f;
    // 正投影（「パース」を切ったとき、4 画面の上・左・後）。見える高さは、同じ距離の透視投影で
    // 注視点の所に見える高さと同じにしてある（切り替えても大きさが変わらない）。
    bool ortho = false;
    // 顔追従: カメラの向きと位置を、この 3 本の軸（頭の右・上・前）から見た値として扱う。
    bool attached = false;
    Vec3 basisRight{1, 0, 0}, basisUp{0, 1, 0}, basisForward{0, 0, 1};

    // 視野角（縦、度）。MMD のカメラ操作の「視野角」と同じ範囲と初期値。
    static constexpr float kDefaultFov = 30.0f, kMinFov = 1.0f, kMaxFov = 125.0f;
    float fovDegrees = kDefaultFov;
    float FovY() const {
        const float degrees = fovDegrees < kMinFov ? kMinFov : fovDegrees > kMaxFov ? kMaxFov : fovDegrees;
        return degrees * 3.14159265f / 180.0f;
    }
    // 注視点の所で、画面の高さいっぱいに見える長さ。
    float VisibleHeight() const { return 2.0f * distance * std::tan(FovY() * 0.5f); }

    // 比較用: 本家が使った「ワールド × ビュー」の行列をそのまま使う（--modelview）。
    bool fixed = false;
    Matrix fixedModelView{};

    struct View {
        Matrix viewProjection;
        Vec3 eye, right, up;
        float tanHalfFov = 0.0f; // 縦の視野角の半分の tan（正投影では 0）
    };
    View Frame(float aspect) const {
        View view = FrameWithoutFov(aspect);
        view.tanHalfFov = ortho ? 0.0f : std::tan(FovY() * 0.5f);
        return view;
    }
    View FrameWithoutFov(float aspect) const {
        const Matrix projection =
            ortho ? OrthoLH(VisibleHeight() * aspect, VisibleHeight(), -2000.0f, 3000.0f)
                  : PerspectiveFovLH(FovY(), aspect, 0.5f, 5000.0f);
        if (fixed) {
            // 行ベクトル式の [R 0; t 1]。カメラの右・上は R の列、位置は -t × R の転置。
            const Matrix& m = fixedModelView;
            const Vec3 t{m.m[3][0], m.m[3][1], m.m[3][2]};
            const Vec3 eye{-(t.x * m.m[0][0] + t.y * m.m[0][1] + t.z * m.m[0][2]),
                           -(t.x * m.m[1][0] + t.y * m.m[1][1] + t.z * m.m[1][2]),
                           -(t.x * m.m[2][0] + t.y * m.m[2][1] + t.z * m.m[2][2])};
            return {Multiply(m, projection), eye,
                    {m.m[0][0], m.m[1][0], m.m[2][0]},
                    {m.m[0][1], m.m[1][1], m.m[2][1]}};
        }
        const float cp = std::cos(pitch), sp = std::sin(pitch);
        const float cy = std::cos(yaw), sy = std::sin(yaw);
        // 注視点からカメラへの向きと、画面の上の向き（真上・真下から見ても決まる式）。
        const auto world = [&](Vec3 v) {
            if (!attached)
                return v;
            return Vec3{v.x * basisRight.x + v.y * basisUp.x + v.z * basisForward.x,
                        v.x * basisRight.y + v.y * basisUp.y + v.z * basisForward.y,
                        v.x * basisRight.z + v.y * basisUp.z + v.z * basisForward.z};
        };
        const Vec3 back = world({-cp * sy, sp, -cp * cy});
        const Vec3 upHint = world({sp * sy, cp, sp * cy});
        const Vec3 forward{-back.x, -back.y, -back.z};
        const Vec3 right = Normalize(Cross(upHint, forward));
        const Vec3 up = Cross(forward, right);
        const Vec3 shift{right.x * panX + up.x * panY, right.y * panX + up.y * panY,
                         right.z * panX + up.z * panY};
        const Vec3 at{target.x + shift.x, target.y + shift.y, target.z + shift.z};
        const Vec3 eye{at.x + back.x * distance, at.y + back.y * distance, at.z + back.z * distance};
        return {Multiply(LookAtLH(eye, at, upHint), projection), eye, right, up};
    }
};

// ビューアの自由視点のカメラを、MMD のカメラの値（注視点・回転・距離）にする（PMM に書く）。
// 注視点は、画面の横・縦にずらした分も入れる。回転の向きは、MMD で開いて同じ絵になるように合わせてある。
void MmdCameraFromOrbit(const OrbitCamera& camera, float target[3], float rotation[3], float& distance) {
    const OrbitCamera::View view = camera.Frame(1.0f);
    target[0] = camera.target.x + view.right.x * camera.panX + view.up.x * camera.panY;
    target[1] = camera.target.y + view.right.y * camera.panX + view.up.y * camera.panY;
    target[2] = camera.target.z + view.right.z * camera.panX + view.up.z * camera.panY;
    rotation[0] = -camera.pitch;
    rotation[1] = -camera.yaw;
    rotation[2] = 0.0f;
    distance = -camera.distance;
}

// シェーダーへ渡す値（並びは model.vert.hlsl / model.frag.hlsl と同じ）。
struct VertexUniforms {
    Matrix viewProjection;
    float cameraRight[4];
    float cameraUp[4];
    float eyePosition[4];
    float toLight[4];
    float toonHorizontal[4];
    float specular[4];
    float ownEdge[4]; // x: 自前の輪郭線を描く回なら 1、y: 太さ
};
struct FragmentUniforms {
    float color[4];
    float switches[4]; // x 主テクスチャ、y スフィアの方式、z 調整した見た目、w 自前の輪郭線の回
    float toLight[4];
    float specular[4];
    float shade[4];       // 境目の位置、やわらかさ、影の濃さ、影に元の色を重ねる
    float shadowColor[4]; // rgb 影の色、a トゥーンの色を使う
    float shine[4];       // スペキュラの強さ、鋭さの倍率、くっきり、スフィアの強さ
    float rim[4];         // rgb リムの色、a 強さ
    float extra[4];       // リムの幅、フィルライト、法線を光へ寄せる、輪郭線に材質の色
    float edgeColor[4];
    float sss[4];      // 影の縁の色の強さ、幅、元の色の彩度を上げる割合、影の中へにじむ割合
    float sssColor[4];
    float eyeTime[4];     // xyz カメラの位置、w 時刻（秒）
    float cameraRight[4];
    float cameraUp[4];
    float through[4]; // x 眉・目を透かす強さ（髪だけ）、yz 1 / 描く先の大きさ、w 髪の落とす影の画像があるか
    float head[4][4];  // 顔の前・上・キャラの右・頭のボーンの位置（顔の SDF 影）
    Matrix lightMatrix;  // 世界から影の画像へ
    float shadowInfo[4]; // x セルフシャドウのモード（0 なし）、y この材質が受けるか、z 影の画像の一辺
    float look[mdsviewer::kLookDataVectors * 4]; // 質感の値
    float fake[4][4]; // 落とす影: 世界から、顔の正面から見た絵の横・縦・奥行きへ。最後は xyz 顔の前、w 長さから奥行きへの倍率
};

// 見た目の調整の 1 グループを、シェーダーへ渡す並びに詰める。
void FillLook(FragmentUniforms& u, const mdsviewer::LookGroup& g) {
    using namespace mdsviewer;
    const auto f = [&g](int field) { return g.value[field][0]; };
    const auto rgb = [&g](float out[4], int field, float a) {
        out[0] = g.value[field][0];
        out[1] = g.value[field][1];
        out[2] = g.value[field][2];
        out[3] = a;
    };
    u.shade[0] = f(kLookShadePos);
    u.shade[1] = f(kLookShadeSoft);
    u.shade[2] = f(kLookShadowStrength);
    u.shade[3] = f(kLookShadowSelf);
    rgb(u.shadowColor, kLookShadowColor, f(kLookToonMix));
    u.shine[0] = f(kLookSpecScale);
    u.shine[1] = f(kLookSpecPower);
    u.shine[2] = f(kLookSpecToon);
    u.shine[3] = f(kLookSphereScale);
    rgb(u.rim, kLookRimColor, f(kLookRimStrength));
    u.extra[0] = f(kLookRimWidth);
    u.extra[1] = f(kLookFillStrength);
    u.extra[2] = f(kLookNormalFollow);
    u.extra[3] = f(kLookEdgeTrace);
    rgb(u.edgeColor, kLookEdgeColor, 1.0f);
    u.sss[0] = f(kLookSssStrength);
    u.sss[1] = f(kLookSssWidth);
    u.sss[2] = f(kLookSssVivid);
    u.sss[3] = f(kLookSssBleed);
    rgb(u.sssColor, kLookSssColor, 1.0f);
    FillLookData(g, u.look);
}

// MMD の既定の照明の色 154/255（向きは LightRig が持つ）。
constexpr float kLightColor = 154.0f / 255.0f;

// ---- GPU 側の持ち物 ---------------------------------------------------------
struct Renderer {
    SDL_Window* window = nullptr;
    SDL_GPUDevice* device = nullptr;
    SDL_GPUGraphicsPipeline* pipelineCullBack = nullptr;
    SDL_GPUGraphicsPipeline* pipelineCullNone = nullptr;
    SDL_GPUGraphicsPipeline* pipelineOwnEdge = nullptr; // 自前の輪郭線（裏側の面だけ）
    SDL_GPUGraphicsPipeline* pipelineWire = nullptr;    // ワイヤーフレーム（作れなければ、その表示は出ない）
    SDL_GPUGraphicsPipeline* pipelineWeight = nullptr;  // ウェイト表示（作れなければ、その表示は出ない）
    SDL_GPUBuffer* weightBuffer = nullptr;               // 頂点ごとの重みの色（float4）
    SDL_GPUTransferBuffer* weightUpload = nullptr;
    Uint32 weightBytes = 0;
    bool weightReady = false;                            // weightBuffer に、いまの色が入っているか
    SDL_GPUGraphicsPipeline* pipelineMultiply[2] = {nullptr, nullptr}; // 影の板（乗算）。[0] 片面、[1] 両面
    // 髪ごしに眉・目を見せるためのマスク（眉・目だけを描いた画像）と、その描き方。説明は DrawThroughMask。
    SDL_GPUGraphicsPipeline* pipelineMaskShown = nullptr;
    SDL_GPUGraphicsPipeline* pipelineMaskOccluder[2] = {nullptr, nullptr}; // [0] 片面、[1] 両面
    SDL_GPUTexture* white = nullptr; // 画像が無い所に入れる白（持ち主は TextureCache）
    const mdsviewer::MaterialView* materialView = nullptr; // 材質の表示・非表示（隠した材質は、どこにも描かない）
    bool Shown(std::size_t material) const { return materialView == nullptr || materialView->Shown(static_cast<int>(material)); }
    const mdsviewer::Look* hidingLook = nullptr; // 「見せない」を効かせる見た目の調整（使っていないときは無し）
    // 絵に描く材質か（表示していて、「見せない」のグループでもない）。落とす影の形だけは、Shown で決める。
    bool Drawn(std::size_t material) const {
        return Shown(material) &&
               (hidingLook == nullptr || !hidingLook->groups[hidingLook->GroupOf(static_cast<int>(material))].Hidden());
    }
    // セルフシャドウ: 光から見た奥行きの画像（3D ビューごと。要るときに作る）。none は使わないときに繋ぐ 1x1。
    // 0〜3 は MMD の決まりの影、4〜7 は AlternativeFull モードで使う、写っている所に合わせた影。
    SDL_GPUTexture* shadowMaps[8] = {};
    SDL_GPUTexture* shadowDepth = nullptr;
    SDL_GPUTexture* shadowNone = nullptr;
    SDL_GPUGraphicsPipeline* pipelineCast[2] = {nullptr, nullptr}; // [0] 片面、[1] 両面
    SDL_GPUTexture* throughMask = nullptr;
    SDL_GPUTexture* throughMaskMultisampled = nullptr;
    // 落とす影: 影を落とす材質を、顔の下・横へずらして描いた奥行き（3D の絵と同じ大きさ）。説明は DrawFakeCast。
    SDL_GPUTexture* fakeMap = nullptr;
    SDL_GPUTexture* fakeDepth = nullptr;
    SDL_GPUGraphicsPipeline* pipelineFake[2] = {nullptr, nullptr}; // [0] 片面、[1] 両面
    // ray モード（ray-mmd と同じ見え方）。[0] 片面、[1] 両面。作れなければ nullptr で、そのモードは使えない。
    SDL_GPUGraphicsPipeline* pipelineRay[2] = {nullptr, nullptr};
    SDL_GPUGraphicsPipeline* pipelineSky = nullptr;
    // AlternativeFull モード。[0] 片面、[1] 両面。作れなければ nullptr で、そのモードは使えない。
    SDL_GPUGraphicsPipeline* pipelineAlt[2] = {nullptr, nullptr};
    SDL_GPUGraphicsPipeline* pipelineAltEdge = nullptr;
    SDL_GPUGraphicsPipeline* pipelineAltDrop[2] = {nullptr, nullptr};
    SDL_GPUGraphicsPipeline* pipelineAltDepth[2] = {nullptr, nullptr}; // すき間の影用（面の向きと奥行き）
    SDL_GPUGraphicsPipeline* pipelineAltAo = nullptr;                  // すき間の影
    SDL_GPUTexture* altAoMap = nullptr;
    SDL_GPUTexture* altDepthMap = nullptr; // 使うときに作る。3D の絵と同じ大きさ
    SDL_GPUTexture* altDepthBuffer = nullptr;
    SDL_GPUGraphicsPipeline* pipelineAltCast[2] = {nullptr, nullptr};
    SDL_GPUSampler* altBase[5] = {}; // 主テクスチャ: [0] ふつう（縮小版を使わない）、[1〜4] 異方性 2・4・8・16
    SDL_GPUSampler* altImage = nullptr; // 縮小版つき（法線・エッジ）
    SDL_GPUSampler* altFlat = nullptr;  // 縮小版なし（シャドウ・ハイライト・影傾向）
    SDL_GPUSampler* altHint = nullptr;
    SDL_GPUSampler* altWrap = nullptr; // 異方性なし、くり返し（SDF）
    bool AltReady() const {
        return pipelineAlt[0] != nullptr && pipelineAlt[1] != nullptr && pipelineAltEdge != nullptr && pipelineAltDrop[0] != nullptr &&
               pipelineAltDrop[1] != nullptr && pipelineAltCast[0] != nullptr && pipelineAltCast[1] != nullptr;
    }
    SDL_GPUGraphicsPipeline* pipelineEdge = nullptr;
    SDL_GPUGraphicsPipeline* pipelineGroundShadow = nullptr;
    SDL_GPUBuffer* edgeBuffer = nullptr;
    SDL_GPUTransferBuffer* edgeUpload = nullptr;
    Uint32 edgeBytes = 0;
    // 4 画面の方眼（上・左・後のビューの後ろに敷く）。輪郭線のパイプラインで描く。
    SDL_GPUBuffer* gridBuffer = nullptr;
    SDL_GPUTransferBuffer* gridUpload = nullptr;
    // 頂点の数（上・左・後の 3 ビュー × 200 本 × 12 と、自由視点の地面の格子の帯 859 個 × 12）。
    static constexpr Uint32 kGridCapacity = 3 * 200 * 12 + mdsviewer::kGroundGridSegments * 12;
    SDL_GPUTexture* color = nullptr; // 3D の絵を描く先（3D ビューの大きさ）
    SDL_GPUTexture* ui = nullptr;    // 画面全体（3D の絵を貼り、パネルを重ねる）
    Uint32 uiWidth = 0, uiHeight = 0;
    SDL_GPUTexture* depth = nullptr;
    // 縁をなめらかにするための、1 画素を複数の点で描く描画先（マルチサンプル）。
    // 描き終わりに color へまとめる。samples が 1 のときは使わない。
    SDL_GPUTexture* multisampled = nullptr;
    SDL_GPUSampleCount samples = SDL_GPU_SAMPLECOUNT_1;
    SDL_GPUTextureFormat depthFormat = SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT;
    Uint32 width = 0, height = 0;

    SDL_GPUBuffer* vertexBuffer = nullptr;
    SDL_GPUBuffer* indexBuffer = nullptr;
    SDL_GPUTransferBuffer* vertexUpload = nullptr;
    Uint32 vertexBytes = 0;
    Uint32 uploadedRevision = 0xFFFFFFFFu;

    SDL_GPUSampler* sampler = nullptr;      // 繰り返し（主テクスチャ）
    SDL_GPUSampler* clampSampler = nullptr; // 端で止める（トゥーン・スフィア）
    struct MaterialTextures {
        SDL_GPUTexture* toon;
        SDL_GPUTexture* base;
        SDL_GPUTexture* sphere;
    };
    std::vector<MaterialTextures> materialTextures; // 材質ごと（無ければ白）
};

constexpr SDL_GPUTextureFormat kColorFormat = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

bool Fail(const char* what) {
    SDL_Log("%s: %s", what, SDL_GetError());
    return false;
}

// 1 つのシェーダーの、GPU の方式ごとの中身。
struct ShaderSource {
    const Uint8* dxil;
    std::size_t dxilSize;
    const char* msl;
    Uint32 samplers;
    Uint32 uniformBuffers;
    Uint32 storageTextures = 0;
};

SDL_GPUShader* MakeShader(SDL_GPUDevice* device, SDL_GPUShaderStage stage,
                          const ShaderSource& source) {
    const SDL_GPUShaderFormat formats = SDL_GetGPUShaderFormats(device);
    SDL_GPUShaderCreateInfo info{};
    info.stage = stage;
    info.num_uniform_buffers = source.uniformBuffers;
    info.num_samplers = source.samplers;
    info.num_storage_textures = source.storageTextures;
    if ((formats & SDL_GPU_SHADERFORMAT_DXIL) && source.dxil != nullptr) {
        info.format = SDL_GPU_SHADERFORMAT_DXIL;
        info.code = source.dxil;
        info.code_size = source.dxilSize;
        info.entrypoint = "main";
        return SDL_CreateGPUShader(device, &info);
    }
    if ((formats & SDL_GPU_SHADERFORMAT_MSL) && source.msl != nullptr) {
        info.format = SDL_GPU_SHADERFORMAT_MSL;
        info.code = reinterpret_cast<const Uint8*>(source.msl);
        info.code_size = std::strlen(source.msl);
        info.entrypoint = "main0";
        return SDL_CreateGPUShader(device, &info);
    }
    SDL_SetError("この GPU の方式に合うシェーダーが入っていない");
    return nullptr;
}

#if defined(MDS_VIEWER_HAS_DXIL)
#define MDS_DXIL(name) name, sizeof name
#else
#define MDS_DXIL(name) nullptr, 0
#endif
// サンプラーは、モデルのピクセル側がトゥーン・主テクスチャ・スフィア・髪ごしのマスクの 4 つ。
const ShaderSource kModelVertex{MDS_DXIL(model_vert_dxil), mdsviewer::ModelVertexMsl(), 0, 1};
// 画像の枠の外（16・17 番）で読むのは、セルフシャドウ用の奥行きと、髪の落とす影の奥行き。
// サンプラーつきの画像: トゥーン・主・スフィアと、質感の画像（明暗のヒント画像のほか）。
// サンプラーなしで読む画像: 髪ごしのマスク・影・落とす影・明暗のヒント画像。
const ShaderSource kModelFragment{MDS_DXIL(model_frag_dxil), mdsviewer::ModelFragmentMsl(), 3 + mdsviewer::kLookImageCount - 1, 1, 4};
const ShaderSource kEdgeVertex{MDS_DXIL(edge_vert_dxil), mdsviewer::EdgeVertexMsl(), 0, 1};
const ShaderSource kEdgeFragment{MDS_DXIL(edge_frag_dxil), mdsviewer::EdgeFragmentMsl(), 0, 0};
const ShaderSource kCastVertex{MDS_DXIL(cast_vert_dxil), mdsviewer::CastVertexMsl(), 0, 1};
const ShaderSource kFakeVertex{MDS_DXIL(fake_vert_dxil), mdsviewer::FakeVertexMsl(), 0, 1};
// 落とす影の形: 主テクスチャのアルファで抜く。
// 照明を受ける影の板は、グループの SDF の画像も読む。
const ShaderSource kFakeFragment{MDS_DXIL(fake_frag_dxil), mdsviewer::FakeFragmentMsl(), 2, 1};
const ShaderSource kCastFragment{MDS_DXIL(cast_frag_dxil), mdsviewer::CastFragmentMsl(), 0, 0};
const ShaderSource kShadowFragment{MDS_DXIL(shadow_frag_dxil), mdsviewer::ShadowFragmentMsl(), 0, 0};
// ray モード。
// モデル: 主テクスチャ・空の明かり・空の映り込み・映り込みの表の 4 つと、セルフシャドウ用の奥行き。
const ShaderSource kRayFragment{MDS_DXIL(ray_frag_dxil), mdsviewer::RayFragmentMsl(), 4 + mdsviewer::kRayMapCount, 1, 1};
const ShaderSource kSkyVertex{MDS_DXIL(sky_vert_dxil), mdsviewer::SkyVertexMsl(), 0, 0};
const ShaderSource kSkyFragment{MDS_DXIL(sky_frag_dxil), mdsviewer::SkyFragmentMsl(), 1, 1};
// AlternativeFull モード。
constexpr Uint32 kAltSamplers = 10;
const ShaderSource kAltFragment{MDS_DXIL(alt_frag_dxil), mdsviewer::AltFragmentMsl(), kAltSamplers, 1, 5};
const ShaderSource kAltAoFragment{MDS_DXIL(alt_ao_frag_dxil), mdsviewer::AltAoFragmentMsl(), 0, 1, 1};
const ShaderSource kAltDepthFragment{MDS_DXIL(alt_depth_frag_dxil), mdsviewer::AltDepthFragmentMsl(), 1, 1};
const ShaderSource kAltEdgeVertex{MDS_DXIL(alt_edge_vert_dxil), mdsviewer::AltEdgeVertexMsl(), 1, 1};
const ShaderSource kAltDropFragment{MDS_DXIL(alt_drop_frag_dxil), mdsviewer::AltDropFragmentMsl(), 1, 1};
const ShaderSource kAltCastVertex{MDS_DXIL(alt_cast_vert_dxil), mdsviewer::AltCastVertexMsl(), 0, 1};
const ShaderSource kAltCastFragment{MDS_DXIL(alt_cast_frag_dxil), mdsviewer::AltCastFragmentMsl(), 1, 0};
// ワイヤーフレーム: 頂点側はモデルと同じ。ピクセル側は線の色だけ。
const ShaderSource kWireFragment{MDS_DXIL(wire_frag_dxil), mdsviewer::WireFragmentMsl(), 0, 1};
// ウェイト表示: モデルの頂点と、重みの色（2 つめの頂点のバッファ）。
const ShaderSource kWeightVertex{MDS_DXIL(weight_vert_dxil), mdsviewer::WeightVertexMsl(), 0, 1};
const ShaderSource kWeightFragment{MDS_DXIL(weight_frag_dxil), mdsviewer::WeightFragmentMsl(), 0, 0};

// 輪郭線: 膨らませた形の裏側の面だけを、頂点の色で描く（本家は CULLMODE=CW、ZFUNC=LESS）。
// groundShadow のときは地面の影用: 面の向きを問わず描き、ステンシルで同じ画素を 1 回だけ塗る
//（本家は STENCILFUNC=GREATER、STENCILREF=2、STENCILPASS=REPLACE）。
SDL_GPUGraphicsPipeline* MakeEdgePipeline(Renderer& r, SDL_GPUShader* vs, SDL_GPUShader* fs,
                                          bool groundShadow = false) {
    SDL_GPUVertexBufferDescription buffer{};
    buffer.slot = 0;
    buffer.pitch = sizeof(mdssim::EdgeVertex);
    buffer.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
    const SDL_GPUVertexAttribute attributes[2] = {
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(mdssim::EdgeVertex, position)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(mdssim::EdgeVertex, bgra)},
    };
    SDL_GPUColorTargetDescription target{};
    target.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    target.blend_state.enable_blend = true;
    target.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
    target.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    target.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
    target.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
    target.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    target.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;

    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vs;
    info.fragment_shader = fs;
    info.vertex_input_state.vertex_buffer_descriptions = &buffer;
    info.vertex_input_state.num_vertex_buffers = 1;
    info.vertex_input_state.vertex_attributes = attributes;
    info.vertex_input_state.num_vertex_attributes = 2;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = groundShadow ? SDL_GPU_CULLMODE_NONE : SDL_GPU_CULLMODE_FRONT;
    info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_CLOCKWISE;
    if (groundShadow) {
        SDL_GPUStencilOpState stencil{};
        stencil.fail_op = SDL_GPU_STENCILOP_KEEP;
        stencil.depth_fail_op = SDL_GPU_STENCILOP_KEEP;
        stencil.pass_op = SDL_GPU_STENCILOP_REPLACE;
        stencil.compare_op = SDL_GPU_COMPAREOP_GREATER; // 基準値 > 書かれている値 のとき通る
        info.depth_stencil_state.front_stencil_state = stencil;
        info.depth_stencil_state.back_stencil_state = stencil;
        info.depth_stencil_state.compare_mask = 0xFF;
        info.depth_stencil_state.write_mask = 0xFF;
        info.depth_stencil_state.enable_stencil_test = true;
    }
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
    info.depth_stencil_state.enable_depth_test = true;
    info.depth_stencil_state.enable_depth_write = true;
    info.target_info.color_target_descriptions = &target;
    info.target_info.num_color_targets = 1;
    info.multisample_state.sample_count = r.samples;
    info.target_info.depth_stencil_format = r.depthFormat;
    info.target_info.has_depth_stencil_target = true;
    return SDL_CreateGPUGraphicsPipeline(r.device, &info);
}

// 色の重ね方。Mask は髪ごしのマスク用（Shown はアルファを掛けた色を重ね、Occluder は上書きする）。
enum class BlendMode { Normal, MaskShown, MaskOccluder, Multiply, Wire };

SDL_GPUGraphicsPipeline* MakePipeline(Renderer& r, SDL_GPUShader* vs, SDL_GPUShader* fs,
                                      Uint32 stride, SDL_GPUCullMode cull,
                                      BlendMode blend = BlendMode::Normal) {
    SDL_GPUVertexBufferDescription buffer{};
    buffer.slot = 0;
    buffer.pitch = stride;
    buffer.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
    // 追加 UV 1（サブテクスチャ用）は頂点の 32 バイト目から。追加 UV の無いモデルでは
    // 代わりに普通の UV を読ませる。
    const bool hasUv1 = stride >= 48;
    const SDL_GPUVertexAttribute attributes[4] = {
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(mdssim::MeshVertex, position)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(mdssim::MeshVertex, normal)},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(mdssim::MeshVertex, uv)},
        {3, 0, hasUv1 ? SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4 : SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
         hasUv1 ? static_cast<Uint32>(sizeof(mdssim::MeshVertex))
                : static_cast<Uint32>(offsetof(mdssim::MeshVertex, uv))},
    };
    // MMD と同じく、材質の順に半透明合成で描く（奥行きは書く）。
    SDL_GPUColorTargetDescription target{};
    target.format = kColorFormat;
    target.blend_state.enable_blend = true;
    target.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
    target.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    target.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
    target.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
    target.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    target.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;

    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vs;
    info.fragment_shader = fs;
    info.vertex_input_state.vertex_buffer_descriptions = &buffer;
    info.vertex_input_state.num_vertex_buffers = 1;
    info.vertex_input_state.vertex_attributes = attributes;
    info.vertex_input_state.num_vertex_attributes = 4;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = cull;
    info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_CLOCKWISE; // MMD（D3D）は時計回りが表
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    info.depth_stencil_state.enable_depth_test = true;
    info.depth_stencil_state.enable_depth_write = true;
    if (blend == BlendMode::MaskShown)
        target.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
    else if (blend == BlendMode::MaskOccluder)
        target.blend_state.enable_blend = false;
    else if (blend == BlendMode::Multiply) {
        // 影の板: 下の色に、描いた色を掛ける。奥行きは書かない（.fx の SrcBlend = DESTCOLOR; DestBlend = ZERO; ZWriteEnable = FALSE）。
        target.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_DST_COLOR;
        target.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        target.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        target.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        info.depth_stencil_state.enable_depth_write = false;
    } else if (blend == BlendMode::Wire) {
        // ワイヤーフレーム: 面の辺を線で描く。描いた面の奥行きより少し手前へ寄せて、見えている辺だけを出す。
        // 奥行きは書かない（線どうしで消し合わない）。
        info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_LINE;
        info.rasterizer_state.enable_depth_bias = true;
        info.rasterizer_state.depth_bias_constant_factor = -2.0f;
        info.rasterizer_state.depth_bias_slope_factor = -1.0f;
        info.depth_stencil_state.enable_depth_write = false;
    }
    info.target_info.color_target_descriptions = &target;
    info.target_info.num_color_targets = 1;
    info.multisample_state.sample_count = r.samples;
    info.target_info.depth_stencil_format = r.depthFormat;
    info.target_info.has_depth_stencil_target = true;
    return SDL_CreateGPUGraphicsPipeline(r.device, &info);
}

// ウェイト表示: モデルの頂点（位置・法線）と、重みの色（頂点ごとの float4。2 つめのバッファ）で描く。両面・不透明。
SDL_GPUGraphicsPipeline* MakeWeightPipeline(Renderer& r, SDL_GPUShader* vs, SDL_GPUShader* fs, Uint32 stride) {
    const SDL_GPUVertexBufferDescription buffers[2] = {
        {0, stride, SDL_GPU_VERTEXINPUTRATE_VERTEX, 0},
        {1, static_cast<Uint32>(4 * sizeof(float)), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0},
    };
    const SDL_GPUVertexAttribute attributes[3] = {
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(mdssim::MeshVertex, position)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(mdssim::MeshVertex, normal)},
        {2, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 0},
    };
    SDL_GPUColorTargetDescription target{};
    target.format = kColorFormat;
    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vs;
    info.fragment_shader = fs;
    info.vertex_input_state.vertex_buffer_descriptions = buffers;
    info.vertex_input_state.num_vertex_buffers = 2;
    info.vertex_input_state.vertex_attributes = attributes;
    info.vertex_input_state.num_vertex_attributes = 3;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_CLOCKWISE;
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    info.depth_stencil_state.enable_depth_test = true;
    info.depth_stencil_state.enable_depth_write = true;
    info.target_info.color_target_descriptions = &target;
    info.target_info.num_color_targets = 1;
    info.multisample_state.sample_count = r.samples;
    info.target_info.depth_stencil_format = r.depthFormat;
    info.target_info.has_depth_stencil_target = true;
    return SDL_CreateGPUGraphicsPipeline(r.device, &info);
}

// ray モードの空（背景）: 画面を覆う三角形 1 枚。奥行きは見ないし、書かない。
// plain なら、奥行きの画像なし・1 画素 1 点で、その形式の画像へ描く。
SDL_GPUGraphicsPipeline* MakeSkyPipeline(Renderer& r, SDL_GPUShader* vs, SDL_GPUShader* fs,
                                         SDL_GPUTextureFormat plain = SDL_GPU_TEXTUREFORMAT_INVALID) {
    SDL_GPUColorTargetDescription target{};
    target.format = plain != SDL_GPU_TEXTUREFORMAT_INVALID ? plain : kColorFormat;
    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vs;
    info.fragment_shader = fs;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_ALWAYS;
    info.target_info.color_target_descriptions = &target;
    info.target_info.num_color_targets = 1;
    if (plain == SDL_GPU_TEXTUREFORMAT_INVALID) {
        info.multisample_state.sample_count = r.samples;
        info.target_info.depth_stencil_format = r.depthFormat;
        info.target_info.has_depth_stencil_target = true;
    }
    return SDL_CreateGPUGraphicsPipeline(r.device, &info);
}

constexpr SDL_GPUTextureFormat kShadowFormat = SDL_GPU_TEXTUREFORMAT_R32_FLOAT;
constexpr SDL_GPUTextureFormat kAltDepthFormat = SDL_GPU_TEXTUREFORMAT_R32G32B32A32_FLOAT;

// セルフシャドウ用の奥行きを描くパイプライン（位置だけを使う）。withNormal なら法線も渡す（落とす影の形を描くとき）。
SDL_GPUGraphicsPipeline* MakeCastPipeline(Renderer& r, SDL_GPUShader* vs, SDL_GPUShader* fs, Uint32 stride,
                                          SDL_GPUCullMode cull, bool withNormal = false, bool withUv = false,
                                          SDL_GPUTextureFormat format = kShadowFormat) {
    SDL_GPUVertexBufferDescription buffer{};
    buffer.slot = 0;
    buffer.pitch = stride;
    buffer.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
    const SDL_GPUVertexAttribute attributes[4] = {
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(mdssim::MeshVertex, position)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(mdssim::MeshVertex, normal)},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(mdssim::MeshVertex, uv)},
        {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(mdssim::MeshVertex, uv)},
    };
    SDL_GPUColorTargetDescription target{};
    target.format = format;
    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vs;
    info.fragment_shader = fs;
    info.vertex_input_state.vertex_buffer_descriptions = &buffer;
    info.vertex_input_state.num_vertex_buffers = 1;
    info.vertex_input_state.vertex_attributes = attributes;
    info.vertex_input_state.num_vertex_attributes = withUv ? 4 : withNormal ? 2 : 1;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = cull;
    info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_CLOCKWISE;
    info.rasterizer_state.enable_depth_clip = true; // 影の範囲の外にある物は写さない（本家と同じ）
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    info.depth_stencil_state.enable_depth_test = true;
    info.depth_stencil_state.enable_depth_write = true;
    info.target_info.color_target_descriptions = &target;
    info.target_info.num_color_targets = 1;
    info.target_info.depth_stencil_format = r.depthFormat;
    info.target_info.has_depth_stencil_target = true;
    return SDL_CreateGPUGraphicsPipeline(r.device, &info);
}

SDL_GPUTexture* MakeShadowTexture(Renderer& r, Uint32 size, bool depth) {
    SDL_GPUTextureCreateInfo info{};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.width = info.height = size;
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    info.format = depth ? r.depthFormat : kShadowFormat;
    info.usage = depth ? SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET
                       : SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_GRAPHICS_STORAGE_READ;
    return SDL_CreateGPUTexture(r.device, &info);
}

bool ResizeTargets(Renderer& r, Uint32 width, Uint32 height) {
    if (width == r.width && height == r.height && r.color != nullptr)
        return true;
    if (r.color != nullptr)
        SDL_ReleaseGPUTexture(r.device, r.color);
    if (r.depth != nullptr)
        SDL_ReleaseGPUTexture(r.device, r.depth);
    for (SDL_GPUTexture** texture : {&r.multisampled, &r.throughMask, &r.throughMaskMultisampled, &r.fakeMap, &r.fakeDepth, &r.altDepthMap, &r.altDepthBuffer, &r.altAoMap}) {
        if (*texture != nullptr)
            SDL_ReleaseGPUTexture(r.device, *texture);
        *texture = nullptr;
    }
    SDL_GPUTextureCreateInfo info{};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.width = width;
    info.height = height;
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    info.format = kColorFormat;
    info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    r.color = SDL_CreateGPUTexture(r.device, &info);
    info.usage |= SDL_GPU_TEXTUREUSAGE_GRAPHICS_STORAGE_READ; // 髪ごしのマスクは、画素をそのまま読む
    r.throughMask = SDL_CreateGPUTexture(r.device, &info);
    info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    info.sample_count = r.samples;
    info.format = r.depthFormat;
    info.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    r.depth = SDL_CreateGPUTexture(r.device, &info);
    if (r.samples != SDL_GPU_SAMPLECOUNT_1) {
        info.format = kColorFormat;
        info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
        r.multisampled = SDL_CreateGPUTexture(r.device, &info);
        r.throughMaskMultisampled = SDL_CreateGPUTexture(r.device, &info);
        if (r.multisampled == nullptr || r.throughMaskMultisampled == nullptr)
            return false;
    }
    // 落とす影の絵（1 画素 1 点。顔の正面から見た絵なので、3D の絵の大きさには関係しない）。
    info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    info.width = info.height = static_cast<Uint32>(mdsviewer::kFakeSize);
    info.format = kShadowFormat;
    info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_GRAPHICS_STORAGE_READ;
    r.fakeMap = SDL_CreateGPUTexture(r.device, &info);
    info.format = r.depthFormat;
    info.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    r.fakeDepth = SDL_CreateGPUTexture(r.device, &info);
    r.width = width;
    r.height = height;
    return r.color != nullptr && r.depth != nullptr && r.throughMask != nullptr && r.fakeMap != nullptr && r.fakeDepth != nullptr;
}

bool ResizeUiTarget(Renderer& r, Uint32 width, Uint32 height) {
    if (width == r.uiWidth && height == r.uiHeight && r.ui != nullptr)
        return true;
    if (r.ui != nullptr)
        SDL_ReleaseGPUTexture(r.device, r.ui);
    SDL_GPUTextureCreateInfo info{};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = kColorFormat;
    info.width = width;
    info.height = height;
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    r.ui = SDL_CreateGPUTexture(r.device, &info);
    r.uiWidth = width;
    r.uiHeight = height;
    return r.ui != nullptr;
}

// モデルごとの GPU の持ち物を捨てる（読み直しの前に呼ぶ）。
void ReleaseModelResources(Renderer& r) {
    SDL_WaitForGPUIdle(r.device);
    for (SDL_GPUGraphicsPipeline** pipeline :
         {&r.pipelineCullBack, &r.pipelineCullNone, &r.pipelineOwnEdge, &r.pipelineWire, &r.pipelineWeight, &r.pipelineEdge,
          &r.pipelineGroundShadow, &r.pipelineMaskShown,
          &r.pipelineMaskOccluder[0], &r.pipelineMaskOccluder[1], &r.pipelineCast[0], &r.pipelineCast[1],
          &r.pipelineAlt[0], &r.pipelineAlt[1], &r.pipelineAltEdge, &r.pipelineAltDrop[0], &r.pipelineAltDrop[1],
          &r.pipelineAltDepth[0], &r.pipelineAltDepth[1], &r.pipelineAltAo, &r.pipelineAltCast[0], &r.pipelineAltCast[1],
          // CreateModelResources が作るものは全部ここで捨てる（漏れると、読み直しのたびにメモリが増える）
          &r.pipelineMultiply[0], &r.pipelineMultiply[1], &r.pipelineRay[0], &r.pipelineRay[1], &r.pipelineSky,
          &r.pipelineFake[0], &r.pipelineFake[1]}) {
        if (*pipeline != nullptr)
            SDL_ReleaseGPUGraphicsPipeline(r.device, *pipeline);
        *pipeline = nullptr;
    }
    for (SDL_GPUBuffer** buffer : {&r.vertexBuffer, &r.indexBuffer, &r.edgeBuffer, &r.gridBuffer, &r.weightBuffer}) {
        if (*buffer != nullptr)
            SDL_ReleaseGPUBuffer(r.device, *buffer);
        *buffer = nullptr;
    }
    r.weightBytes = 0;
    r.weightReady = false;
    for (SDL_GPUTransferBuffer** buffer : {&r.vertexUpload, &r.edgeUpload, &r.gridUpload, &r.weightUpload}) {
        if (*buffer != nullptr)
            SDL_ReleaseGPUTransferBuffer(r.device, *buffer);
        *buffer = nullptr;
    }
    for (SDL_GPUSampler** sampler : {&r.sampler, &r.clampSampler, &r.altBase[0], &r.altBase[1], &r.altBase[2], &r.altBase[3],
                                     &r.altBase[4], &r.altImage, &r.altFlat, &r.altHint, &r.altWrap}) {
        if (*sampler != nullptr)
            SDL_ReleaseGPUSampler(r.device, *sampler);
        *sampler = nullptr;
    }
    r.materialTextures.clear();
    r.vertexBytes = r.edgeBytes = 0;
    r.uploadedRevision = 0xFFFFFFFFu;
}

bool CreateModelResources(Renderer& r, const mdssim::MeshView& mesh,
                          mdsviewer::TextureCache& textures) {
    SDL_GPUSamplerCreateInfo sampler{};
    sampler.min_filter = sampler.mag_filter = SDL_GPU_FILTER_LINEAR;
    sampler.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
    sampler.address_mode_u = sampler.address_mode_v = sampler.address_mode_w =
        SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    sampler.max_anisotropy = 8.0f;
    sampler.enable_anisotropy = true;
    sampler.max_lod = 1000.0f;
    r.sampler = SDL_CreateGPUSampler(r.device, &sampler);
    sampler.address_mode_u = sampler.address_mode_v = sampler.address_mode_w =
        SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    r.clampSampler = SDL_CreateGPUSampler(r.device, &sampler);
    // AlternativeFull モード用。MME では、枚数（MipLevels）を書いていない画像は、縮小版を作らない。
    sampler.enable_anisotropy = false;
    sampler.max_lod = 0.0f;
    r.altHint = SDL_CreateGPUSampler(r.device, &sampler);
    sampler.address_mode_u = sampler.address_mode_v = sampler.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    sampler.max_lod = 0.0f;
    r.altBase[0] = SDL_CreateGPUSampler(r.device, &sampler);
    sampler.max_lod = 1000.0f;
    r.altWrap = SDL_CreateGPUSampler(r.device, &sampler); // SDF は、ぼかすときに縮小版を読む
    sampler.enable_anisotropy = true;
    for (int i = 1; i < 5; ++i) {
        sampler.max_anisotropy = static_cast<float>(1 << i);
        r.altBase[i] = SDL_CreateGPUSampler(r.device, &sampler);
    }
    r.altImage = SDL_CreateGPUSampler(r.device, &sampler);
    sampler.max_lod = 0.0f;
    r.altFlat = SDL_CreateGPUSampler(r.device, &sampler);
    if (r.sampler == nullptr || r.clampSampler == nullptr || r.altHint == nullptr || r.altImage == nullptr)
        return Fail("サンプラー");
    r.white = textures.White();
    // 共有のトゥーン（toon00〜toon10）は、実行ファイルの隣の toon フォルダから読む。
    const char* base = SDL_GetBasePath();
    const std::string toonFolder = std::string(base != nullptr ? base : "") + "toon/";
    for (const mdssim::MeshMaterial& material : mesh.materials) {
        Renderer::MaterialTextures set{};
        if (material.sharedToon >= 0) {
            char name[16];
            SDL_snprintf(name, sizeof name, "toon%02d.png", material.sharedToon);
            set.toon = textures.Get(toonFolder + name);
        } else {
            set.toon = textures.Get(material.toonPath);
        }
        set.base = textures.Get(material.texturePath);
        set.sphere = textures.Get(material.spherePath);
        r.materialTextures.push_back(set);
    }

    SDL_GPUShader* vs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_VERTEX, kModelVertex);
    SDL_GPUShader* fs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kModelFragment);
    if (vs == nullptr || fs == nullptr)
        return Fail("シェーダー");
    const Uint32 stride = static_cast<Uint32>(mesh.vertexStride);
    r.pipelineCullBack = MakePipeline(r, vs, fs, stride, SDL_GPU_CULLMODE_BACK);
    r.pipelineCullNone = MakePipeline(r, vs, fs, stride, SDL_GPU_CULLMODE_NONE);
    r.pipelineOwnEdge = MakePipeline(r, vs, fs, stride, SDL_GPU_CULLMODE_FRONT);
    if (SDL_GPUShader* wireFs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kWireFragment)) {
        r.pipelineWire = MakePipeline(r, vs, wireFs, stride, SDL_GPU_CULLMODE_NONE, BlendMode::Wire);
        SDL_ReleaseGPUShader(r.device, wireFs);
    }
    {
        SDL_GPUShader* weightVs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_VERTEX, kWeightVertex);
        SDL_GPUShader* weightFs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kWeightFragment);
        if (weightVs != nullptr && weightFs != nullptr)
            r.pipelineWeight = MakeWeightPipeline(r, weightVs, weightFs, stride);
        for (SDL_GPUShader* shader : {weightVs, weightFs})
            if (shader != nullptr)
                SDL_ReleaseGPUShader(r.device, shader);
    }
    r.pipelineMultiply[0] = MakePipeline(r, vs, fs, stride, SDL_GPU_CULLMODE_BACK, BlendMode::Multiply);
    r.pipelineMultiply[1] = MakePipeline(r, vs, fs, stride, SDL_GPU_CULLMODE_NONE, BlendMode::Multiply);
    // マスクの「見せる側」は、両面の材質でも表の面だけ（後ろから見たときに、頭の向こうの目を描かないように）。
    r.pipelineMaskShown = MakePipeline(r, vs, fs, stride, SDL_GPU_CULLMODE_BACK, BlendMode::MaskShown);
    for (int side = 0; side < 2; ++side)
        r.pipelineMaskOccluder[side] =
            MakePipeline(r, vs, fs, stride, side == 0 ? SDL_GPU_CULLMODE_BACK : SDL_GPU_CULLMODE_NONE,
                         BlendMode::MaskOccluder);
    // ray モード。シェーダーが作れないときは作らない（そのモードは使えない）。
    if (SDL_GPUShader* rayFs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kRayFragment)) {
        r.pipelineRay[0] = MakePipeline(r, vs, rayFs, stride, SDL_GPU_CULLMODE_BACK);
        r.pipelineRay[1] = MakePipeline(r, vs, rayFs, stride, SDL_GPU_CULLMODE_NONE);
        SDL_ReleaseGPUShader(r.device, rayFs);
        SDL_GPUShader* skyVs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_VERTEX, kSkyVertex);
        SDL_GPUShader* skyFs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kSkyFragment);
        if (skyVs != nullptr && skyFs != nullptr)
            r.pipelineSky = MakeSkyPipeline(r, skyVs, skyFs);
        if (skyVs != nullptr)
            SDL_ReleaseGPUShader(r.device, skyVs);
        if (skyFs != nullptr)
            SDL_ReleaseGPUShader(r.device, skyFs);
    }
    // AlternativeFull モード。
    {
        SDL_GPUShader* altFs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kAltFragment);
        SDL_GPUShader* altEdgeVs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_VERTEX, kAltEdgeVertex);
        SDL_GPUShader* dropFs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kAltDropFragment);
        SDL_GPUShader* aoVs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_VERTEX, kSkyVertex);
        SDL_GPUShader* aoFs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kAltAoFragment);
        if (aoVs != nullptr && aoFs != nullptr)
            r.pipelineAltAo = MakeSkyPipeline(r, aoVs, aoFs, SDL_GPU_TEXTUREFORMAT_R32_FLOAT);
        SDL_GPUShader* depthFs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kAltDepthFragment);
        SDL_GPUShader* castVs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_VERTEX, kAltCastVertex);
        SDL_GPUShader* castFs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kAltCastFragment);
        if (altFs != nullptr && altEdgeVs != nullptr && dropFs != nullptr && depthFs != nullptr && castVs != nullptr && castFs != nullptr) {
            for (int side = 0; side < 2; ++side) {
                const SDL_GPUCullMode cull = side == 0 ? SDL_GPU_CULLMODE_BACK : SDL_GPU_CULLMODE_NONE;
                r.pipelineAlt[side] = MakePipeline(r, vs, altFs, stride, cull);
                r.pipelineAltDrop[side] = MakePipeline(r, vs, dropFs, stride, cull);
                r.pipelineAltDepth[side] = MakeCastPipeline(r, vs, depthFs, stride, cull, true, true, kAltDepthFormat);
                r.pipelineAltCast[side] = MakeCastPipeline(r, castVs, castFs, stride, cull, true, true);
            }
            r.pipelineAltEdge = MakePipeline(r, altEdgeVs, altFs, stride, SDL_GPU_CULLMODE_FRONT);
        }
        for (SDL_GPUShader* shader : {altFs, altEdgeVs, dropFs, depthFs, castVs, castFs, aoVs, aoFs})
            if (shader != nullptr)
                SDL_ReleaseGPUShader(r.device, shader);
    }
    SDL_ReleaseGPUShader(r.device, vs);
    SDL_ReleaseGPUShader(r.device, fs);
    if (r.pipelineCullBack == nullptr || r.pipelineCullNone == nullptr || r.pipelineOwnEdge == nullptr ||
        r.pipelineMaskShown == nullptr || r.pipelineMaskOccluder[0] == nullptr ||
        r.pipelineMaskOccluder[1] == nullptr)
        return Fail("パイプライン");

    {
        SDL_GPUShader* castVs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_VERTEX, kCastVertex);
        SDL_GPUShader* castFs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kCastFragment);
        if (castVs == nullptr || castFs == nullptr)
            return Fail("セルフシャドウのシェーダー");
        for (int side = 0; side < 2; ++side)
            r.pipelineCast[side] = MakeCastPipeline(r, castVs, castFs, stride, side == 0 ? SDL_GPU_CULLMODE_BACK : SDL_GPU_CULLMODE_NONE);
        // 落とす影の形。引き伸ばすと面の表裏が入れ替わる所があるので、いつも両面を描く。
        SDL_GPUShader* fakeVs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_VERTEX, kFakeVertex);
        SDL_GPUShader* fakeFs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kFakeFragment);
        if (fakeVs == nullptr || fakeFs == nullptr)
            return Fail("落とす影のシェーダー");
        for (int side = 0; side < 2; ++side)
            r.pipelineFake[side] = MakeCastPipeline(r, fakeVs, fakeFs, stride, SDL_GPU_CULLMODE_NONE, true, true);
        SDL_ReleaseGPUShader(r.device, fakeVs);
        SDL_ReleaseGPUShader(r.device, fakeFs);
        if (r.pipelineFake[0] == nullptr || r.pipelineFake[1] == nullptr)
            return Fail("落とす影のパイプライン");
        SDL_ReleaseGPUShader(r.device, castVs);
        SDL_ReleaseGPUShader(r.device, castFs);
        if (r.shadowNone == nullptr)
            r.shadowNone = MakeShadowTexture(r, 1, false);
        if (r.pipelineCast[0] == nullptr || r.pipelineCast[1] == nullptr || r.shadowNone == nullptr)
            return Fail("セルフシャドウのパイプライン");
    }
    SDL_GPUShader* edgeVs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_VERTEX, kEdgeVertex);
    SDL_GPUShader* edgeFs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kEdgeFragment);
    if (edgeVs == nullptr || edgeFs == nullptr)
        return Fail("輪郭線のシェーダー");
    r.pipelineEdge = MakeEdgePipeline(r, edgeVs, edgeFs);
    SDL_ReleaseGPUShader(r.device, edgeVs);
    SDL_ReleaseGPUShader(r.device, edgeFs);
    if (r.pipelineEdge == nullptr)
        return Fail("輪郭線のパイプライン");
    {
        SDL_GPUShader* shadowVs = MakeShader(r.device, SDL_GPU_SHADERSTAGE_VERTEX, kEdgeVertex);
        SDL_GPUShader* shadowFs =
            MakeShader(r.device, SDL_GPU_SHADERSTAGE_FRAGMENT, kShadowFragment);
        if (shadowVs == nullptr || shadowFs == nullptr)
            return Fail("地面の影のシェーダー");
        r.pipelineGroundShadow = MakeEdgePipeline(r, shadowVs, shadowFs, true);
        SDL_ReleaseGPUShader(r.device, shadowVs);
        SDL_ReleaseGPUShader(r.device, shadowFs);
        if (r.pipelineGroundShadow == nullptr)
            return Fail("地面の影のパイプライン");
    }
    r.edgeBytes = static_cast<Uint32>(sizeof(mdssim::EdgeVertex) * mesh.vertexCount);
    SDL_GPUBufferCreateInfo eb{};
    eb.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    eb.size = r.edgeBytes;
    r.edgeBuffer = SDL_CreateGPUBuffer(r.device, &eb);
    SDL_GPUTransferBufferCreateInfo et{};
    et.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    et.size = r.edgeBytes;
    r.edgeUpload = SDL_CreateGPUTransferBuffer(r.device, &et);
    if (r.edgeBuffer == nullptr || r.edgeUpload == nullptr)
        return Fail("輪郭線のバッファ");
    SDL_GPUBufferCreateInfo gb{};
    gb.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    gb.size = Renderer::kGridCapacity * sizeof(mdsviewer::GridVertex);
    r.gridBuffer = SDL_CreateGPUBuffer(r.device, &gb);
    SDL_GPUTransferBufferCreateInfo gt{};
    gt.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    gt.size = gb.size;
    r.gridUpload = SDL_CreateGPUTransferBuffer(r.device, &gt);
    if (r.gridBuffer == nullptr || r.gridUpload == nullptr)
        return Fail("方眼のバッファ");

    r.vertexBytes = static_cast<Uint32>(mesh.vertexStride * mesh.vertexCount);
    SDL_GPUBufferCreateInfo vb{};
    vb.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    vb.size = r.vertexBytes;
    r.vertexBuffer = SDL_CreateGPUBuffer(r.device, &vb);
    SDL_GPUTransferBufferCreateInfo tb{};
    tb.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tb.size = r.vertexBytes;
    r.vertexUpload = SDL_CreateGPUTransferBuffer(r.device, &tb);

    // インデックスは読み込み時に 1 回だけ送る。
    const Uint32 indexBytes = static_cast<Uint32>(mesh.indexSize * mesh.indexCount);
    SDL_GPUBufferCreateInfo ib{};
    ib.usage = SDL_GPU_BUFFERUSAGE_INDEX;
    ib.size = indexBytes;
    r.indexBuffer = SDL_CreateGPUBuffer(r.device, &ib);
    tb.size = indexBytes;
    SDL_GPUTransferBuffer* indexUpload = SDL_CreateGPUTransferBuffer(r.device, &tb);
    if (r.vertexBuffer == nullptr || r.vertexUpload == nullptr || r.indexBuffer == nullptr ||
        indexUpload == nullptr)
        return Fail("バッファ");
    std::memcpy(SDL_MapGPUTransferBuffer(r.device, indexUpload, false), mesh.indices, indexBytes);
    SDL_UnmapGPUTransferBuffer(r.device, indexUpload);
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(r.device);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    const SDL_GPUTransferBufferLocation from{indexUpload, 0};
    const SDL_GPUBufferRegion to{r.indexBuffer, 0, indexBytes};
    SDL_UploadToGPUBuffer(copy, &from, &to, false);
    SDL_EndGPUCopyPass(copy);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(r.device, indexUpload);
    return true;
}

// 頂点が書き換わっていたら GPU へ送る。
void UploadVertices(Renderer& r, SDL_GPUCommandBuffer* cmd, const mdssim::MeshView& mesh) {
    if (mesh.vertexRevision == r.uploadedRevision || r.vertexBuffer == nullptr ||
        mesh.vertices == nullptr || mesh.vertexStride * mesh.vertexCount != r.vertexBytes)
        return;
    std::memcpy(SDL_MapGPUTransferBuffer(r.device, r.vertexUpload, true), mesh.vertices,
                r.vertexBytes);
    SDL_UnmapGPUTransferBuffer(r.device, r.vertexUpload);
    if (mesh.edgeVertices != nullptr) {
        std::memcpy(SDL_MapGPUTransferBuffer(r.device, r.edgeUpload, true), mesh.edgeVertices,
                    r.edgeBytes);
        SDL_UnmapGPUTransferBuffer(r.device, r.edgeUpload);
    }
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    const SDL_GPUTransferBufferLocation from{r.vertexUpload, 0};
    const SDL_GPUBufferRegion to{r.vertexBuffer, 0, r.vertexBytes};
    SDL_UploadToGPUBuffer(copy, &from, &to, true);
    if (mesh.edgeVertices != nullptr) {
        const SDL_GPUTransferBufferLocation edgeFrom{r.edgeUpload, 0};
        const SDL_GPUBufferRegion edgeTo{r.edgeBuffer, 0, r.edgeBytes};
        SDL_UploadToGPUBuffer(copy, &edgeFrom, &edgeTo, true);
    }
    SDL_EndGPUCopyPass(copy);
    r.uploadedRevision = mesh.vertexRevision;
}

// ウェイト表示の色（頂点ごとの rgba）を GPU へ送る。ボーンを替えたときだけ呼ぶ。
void UploadWeightColors(Renderer& r, SDL_GPUCommandBuffer* cmd, const std::vector<float>& rgba) {
    const Uint32 bytes = static_cast<Uint32>(rgba.size() * sizeof(float));
    r.weightReady = false;
    if (bytes == 0)
        return;
    if (bytes != r.weightBytes) {
        if (r.weightBuffer != nullptr)
            SDL_ReleaseGPUBuffer(r.device, r.weightBuffer);
        if (r.weightUpload != nullptr)
            SDL_ReleaseGPUTransferBuffer(r.device, r.weightUpload);
        SDL_GPUBufferCreateInfo b{};
        b.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        b.size = bytes;
        r.weightBuffer = SDL_CreateGPUBuffer(r.device, &b);
        SDL_GPUTransferBufferCreateInfo t{};
        t.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        t.size = bytes;
        r.weightUpload = SDL_CreateGPUTransferBuffer(r.device, &t);
        r.weightBytes = r.weightBuffer != nullptr && r.weightUpload != nullptr ? bytes : 0;
        if (r.weightBytes == 0)
            return;
    }
    std::memcpy(SDL_MapGPUTransferBuffer(r.device, r.weightUpload, true), rgba.data(), bytes);
    SDL_UnmapGPUTransferBuffer(r.device, r.weightUpload);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    const SDL_GPUTransferBufferLocation from{r.weightUpload, 0};
    const SDL_GPUBufferRegion to{r.weightBuffer, 0, bytes};
    SDL_UploadToGPUBuffer(copy, &from, &to, true);
    SDL_EndGPUCopyPass(copy);
    r.weightReady = true;
}

// 方眼の頂点を GPU へ送る（4 画面のときだけ。数は多くて数千）。
void UploadGrid(Renderer& r, SDL_GPUCommandBuffer* cmd, const std::vector<mdsviewer::GridVertex>& grid) {
    if (grid.empty() || r.gridBuffer == nullptr || r.gridUpload == nullptr)
        return;
    const Uint32 bytes = static_cast<Uint32>(
        std::min<std::size_t>(grid.size(), Renderer::kGridCapacity) * sizeof(mdsviewer::GridVertex));
    std::memcpy(SDL_MapGPUTransferBuffer(r.device, r.gridUpload, true), grid.data(), bytes);
    SDL_UnmapGPUTransferBuffer(r.device, r.gridUpload);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    const SDL_GPUTransferBufferLocation from{r.gridUpload, 0};
    const SDL_GPUBufferRegion to{r.gridBuffer, 0, bytes};
    SDL_UploadToGPUBuffer(copy, &from, &to, true);
    SDL_EndGPUCopyPass(copy);
}

// シーンのテクスチャの中の 1 つのビュー（4 画面のときは 4 つ）。位置と大きさは画素。
struct SceneView {
    float x, y, w, h;
    OrbitCamera::View view;
    Uint32 gridFirst = 0, gridCount = 0; // このビューの方眼（gridBuffer の中の頂点の範囲）
};

// 1 グループを描くのに要るもの: 質感の画像（並びは LookText の画像の順。無い所は白）と、
// 顔の向き（前・上・キャラの右・頭のボーンの位置。顔の SDF 影だけが使う）。
struct LookResources {
    std::array<SDL_GPUTexture*, mdsviewer::kLookImageCount> textures{};
    float head[4][4] = {{0.0f, 0.0f, -1.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f, 0.0f}, {}};
    float blush = 1.0f; // 「赤みを動かすモーフ」の、いまの値（モーフを決めていなければ 1。モデルに無ければ、MMD と同じ 0）
};
using LookImages = std::vector<LookResources>;

// 頭のボーンの、いまの向き。MMD のモデルは -Z を向いていて、左手が +X にある。
void ReadHead(const mdssim::SimSession& session, const std::vector<std::string>& boneNames, const std::string& name,
              float head[4][4]) {
    const auto found = std::find(boneNames.begin(), boneNames.end(), name);
    float axes[3][3], at[3];
    const int index = static_cast<int>(found - boneNames.begin());
    if (found == boneNames.end() || !session.BoneAxes(index, axes) || !session.BonePosition(index, at))
        return;
    for (int c = 0; c < 3; ++c) {
        head[0][c] = -axes[2][c];
        head[1][c] = axes[1][c];
        head[2][c] = -axes[0][c];
        head[3][c] = at[c];
    }
}

LookImages LoadLookImages(const mdsviewer::Look& look, const mdssim::SimSession& session,
                          const std::vector<std::string>& boneNames, const std::vector<std::string>& morphNames,
                          mdsviewer::TextureCache& textures) {
    const std::string modelPath = session.ModelPath();
    LookImages images(look.groups.size());
    for (std::size_t g = 0; g < look.groups.size(); ++g) {
        const std::string bone = look.enabled ? mdsviewer::HeadBone(look.groups[g]) : std::string();
        if (!bone.empty())
            ReadHead(session, boneNames, bone, images[g].head);
        const std::string& morph = look.groups[g].text[mdsviewer::kTextBlushMorph];
        if (!morph.empty()) {
            const auto found = std::find(morphNames.begin(), morphNames.end(), morph);
            images[g].blush = found == morphNames.end() ? 0.0f : session.MorphValue(static_cast<int>(found - morphNames.begin()));
        }
        int at = 0;
        for (int i = 0; i < mdsviewer::kLookTextCount; ++i)
            if (mdsviewer::LookTextAt(i).image)
                images[g].textures[at++] = look.enabled ? textures.Get(mdsviewer::LookImagePath(modelPath, look.groups[g].text[i]))
                                               : textures.White();
    }
    return images;
}

// グループの持ち物を、シェーダーへ渡す値に入れる。読めなかった画像は、入っていないものとして描く
//（白のまま使うと、ノーマルなどで絵が壊れる）。
void ApplyResources(FragmentUniforms& uniforms, SDL_GPUTexture* white, const LookResources& resources) {
    std::memcpy(uniforms.head, resources.head, sizeof uniforms.head);
    uniforms.look[mdsviewer::LookFieldAt(mdsviewer::kLookBlushStrength).slot] *= resources.blush;
    const auto& images = resources.textures;
    int at = 0;
    for (int i = 0; i < mdsviewer::kLookTextCount; ++i)
        if (mdsviewer::LookTextAt(i).image && images[at++] == white)
            uniforms.look[mdsviewer::LookTextAt(i).slot] = 0.0f;
}

// ピクセルシェーダーの画像を全部つなぐ（トゥーン・主・スフィア・マスク・質感の画像）。
void BindImages(Renderer& r, SDL_GPURenderPass* pass, const Renderer::MaterialTextures& set, SDL_GPUTexture* mask,
                const std::array<SDL_GPUTexture*, mdsviewer::kLookImageCount>& images, SDL_GPUTexture* shadow,
                SDL_GPUTexture* fake = nullptr) {
    SDL_GPUTexture* hint = r.white;
    SDL_GPUTextureSamplerBinding bindings[3 + mdsviewer::kLookImageCount - 1] = {
        {set.toon, r.clampSampler}, {set.base, r.sampler}, {set.sphere, r.clampSampler}};
    int at = 0, bound = 3;
    for (int i = 0; i < mdsviewer::kLookTextCount; ++i)
        if (mdsviewer::LookTextAt(i).image) {
            if (i == mdsviewer::kTextHintTexture)
                hint = images[at];
            else if (i == mdsviewer::kTextRampTexture)
                // ランプ画像は、MME と同じく縮小版を使わない（.fx は MipFilter NONE）。横長（1024x8 など）の画像の縮小版では、
                // 境目の微分が大きい所で黒い点を拾う。
                bindings[bound++] = {images[at], mdsviewer::LookTextAt(i).repeat ? r.altBase[0] : r.altHint};
            else
                bindings[bound++] = {images[at], mdsviewer::LookTextAt(i).repeat ? r.sampler : r.clampSampler};
            ++at;
        }
    SDL_BindGPUFragmentSamplers(pass, 0, bindings, static_cast<Uint32>(bound));
    // サンプラーなしで読む画像: 髪ごしのマスク・影・落とす影・明暗のヒント画像。使わないときは 1x1 を繋ぐ。
    SDL_GPUTexture* read[4] = {mask != nullptr ? mask : r.shadowNone, shadow, fake != nullptr ? fake : r.shadowNone, hint};
    SDL_BindGPUFragmentStorageTextures(pass, 0, read, 4);
}

// 1 つのビューの、頂点シェーダーへ渡す値（材質ごとのスペキュラは MaterialUniforms が入れる）。
VertexUniforms FrameUniforms(const OrbitCamera::View& view, Vec3 lightDirection) {
    // トゥーンの横軸は本家の BuildToonTransform と同じ作り。
    const Vec3 toLight = Normalize({-lightDirection.x, -lightDirection.y, -lightDirection.z});
    const bool straightDown = toLight.x == 0.0f && toLight.z == 0.0f;
    const Vec3 vertical{0.0f, straightDown ? 0.0f : 1.0f, straightDown ? -1.0f : 0.0f};
    const Vec3 toonHorizontal = Normalize(Cross(vertical, toLight));
    VertexUniforms frame{};
    frame.viewProjection = view.viewProjection;
    const auto put = [](float out[4], Vec3 v) {
        out[0] = v.x;
        out[1] = v.y;
        out[2] = v.z;
    };
    put(frame.cameraRight, view.right);
    put(frame.cameraUp, view.up);
    put(frame.eyePosition, view.eye);
    put(frame.toLight, toLight);
    put(frame.toonHorizontal, toonHorizontal);
    return frame;
}

// 1 つの材質の、ピクセルシェーダーへ渡す値。頂点側のスペキュラ（frame.specular）もここで入れる。
FragmentUniforms MaterialUniforms(const mdssim::MeshMaterial& material, int number,
                                  const mdsviewer::Look& look, VertexUniforms& frame, float seconds) {
    // 頂点の色は固定機能の照明と同じ: 環境色 + 拡散色 × 照明の色（1 で頭打ち）。
    FragmentUniforms uniforms{};
    for (int i = 0; i < 3; ++i) {
        uniforms.color[i] = std::min(material.ambient[i] + material.diffuse[i] * kLightColor, 1.0f);
        frame.specular[i] = material.specular[i] * kLightColor;
    }
    uniforms.color[3] = material.diffuse[3];
    uniforms.switches[0] = material.texturePath.empty() ? 0.0f : 1.0f;
    uniforms.switches[1] = static_cast<float>(material.sphereMode);
    frame.specular[3] = material.specularPower;
    // 光とカメラは、標準の見た目でもセルフシャドウで使う。
    std::memcpy(uniforms.toLight, frame.toLight, sizeof uniforms.toLight);
    std::memcpy(uniforms.specular, frame.specular, sizeof uniforms.specular);
    std::memcpy(uniforms.eyeTime, frame.eyePosition, sizeof uniforms.eyeTime);
    if (look.enabled) {
        uniforms.switches[2] = 1.0f;
        uniforms.eyeTime[3] = seconds;
        std::memcpy(uniforms.cameraRight, frame.cameraRight, sizeof uniforms.cameraRight);
        std::memcpy(uniforms.cameraUp, frame.cameraUp, sizeof uniforms.cameraUp);
        const mdsviewer::LookGroup& group = look.groups[look.GroupOf(number)];
        FillLook(uniforms, group);
        if (group.value[mdsviewer::kLookSpecOwn][0] > 0.5f) {
            // 自分で決めた色のハイライト（材質のスペキュラの代わり。.fx の specColor・specPower と同じ）。
            for (int i = 0; i < 3; ++i)
                uniforms.specular[i] = group.value[mdsviewer::kLookSpecColor][i] * kLightColor;
            uniforms.specular[3] = 20.0f;
        }
    }
    return uniforms;
}

// セルフシャドウの値を入れる（mode 0 なら影なし）。
void ApplyShadow(FragmentUniforms& uniforms, const mdssim::MeshMaterial& material, int mode, const Matrix& lightMatrix) {
    uniforms.lightMatrix = lightMatrix;
    uniforms.shadowInfo[0] = static_cast<float>(mode);
    uniforms.shadowInfo[1] = material.receiveShadow ? 1.0f : 0.0f;
    uniforms.shadowInfo[2] = static_cast<float>(mdsviewer::SelfShadow::kImageSize);
}

// 髪ごしに眉・目を見せるためのマスクを描く。眉・目（見せる側）だけを
// 別の画像に描いておき、髪のシェーダーがそれを混ぜる。髪は描かない。ほかの材質（顔・手など）は、
// 手前に来た所のマスクを消す。だから横や後ろから見ても、顔の向こうの目は透けない。
// 材質の並び順に左右されず、毛束が何枚重なっても同じ濃さになる。.fx の through_mask.fx と同じ作り
//（MME の描く先ではステンシルが使えないので、両方ともマスクの方式にしてある）。
void DrawThroughMask(Renderer& r, SDL_GPUCommandBuffer* cmd, const mdssim::MeshView& mesh,
                     const SceneView* views, int viewCount, const mdsviewer::Look& look, const LookImages& images, float seconds, Vec3 lightDirection,
                     int shadowMode, const Matrix* lightMatrices) {
    SDL_GPUColorTargetInfo color{};
    color.load_op = SDL_GPU_LOADOP_CLEAR; // 透明な黒
    if (r.throughMaskMultisampled != nullptr) {
        color.texture = r.throughMaskMultisampled;
        color.resolve_texture = r.throughMask;
        color.store_op = SDL_GPU_STOREOP_RESOLVE;
    } else {
        color.texture = r.throughMask;
        color.store_op = SDL_GPU_STOREOP_STORE;
    }
    SDL_GPUDepthStencilTargetInfo depth{};
    depth.texture = r.depth; // 本体を描く前なので、同じ奥行きの画像を借りる（本体の頭で消される）
    depth.clear_depth = 1.0f;
    depth.load_op = SDL_GPU_LOADOP_CLEAR;
    depth.store_op = SDL_GPU_STOREOP_DONT_CARE;
    depth.stencil_load_op = SDL_GPU_LOADOP_CLEAR;
    depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color, 1, &depth);
    const SDL_GPUBufferBinding vertexBinding{r.vertexBuffer, 0};
    const SDL_GPUBufferBinding indexBinding{r.indexBuffer, 0};
    for (int viewIndex = 0; viewIndex < viewCount; ++viewIndex) {
        const SceneView& pane = views[viewIndex];
        const SDL_GPUViewport viewport{pane.x, pane.y, pane.w, pane.h, 0.0f, 1.0f};
        const SDL_Rect scissor{static_cast<int>(pane.x), static_cast<int>(pane.y),
                               static_cast<int>(pane.w), static_cast<int>(pane.h)};
        SDL_SetGPUViewport(pass, &viewport);
        SDL_SetGPUScissor(pass, &scissor);
        VertexUniforms frame = FrameUniforms(pane.view, lightDirection);
        Uint32 first = 0;
        for (std::size_t i = 0; i < mesh.materials.size(); ++i) {
            const mdssim::MeshMaterial& material = mesh.materials[i];
            const Uint32 start = first;
            first += material.indexCount;
            const mdsviewer::ThroughRole role = look.RoleOf(static_cast<int>(i));
            if (role == mdsviewer::ThroughRole::Hair || material.indexCount == 0 || !r.Drawn(i) ||
                start + material.indexCount > mesh.indexCount)
                continue;
            const bool shown = role == mdsviewer::ThroughRole::Shown;
            SDL_BindGPUGraphicsPipeline(pass, shown ? r.pipelineMaskShown
                                                    : r.pipelineMaskOccluder[material.doubleSided ? 1 : 0]);
            SDL_BindGPUVertexBuffers(pass, 0, &vertexBinding, 1);
            SDL_BindGPUIndexBuffer(pass, &indexBinding,
                                   mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT
                                                       : SDL_GPU_INDEXELEMENTSIZE_16BIT);
            FragmentUniforms uniforms = MaterialUniforms(material, static_cast<int>(i), look, frame, seconds);
            ApplyResources(uniforms, r.white, images[look.GroupOf(static_cast<int>(i))]);
            uniforms.switches[3] = shown ? 3.0f : 2.0f;
            ApplyShadow(uniforms, material, shadowMode, lightMatrices[viewIndex]);
            SDL_PushGPUVertexUniformData(cmd, 0, &frame, sizeof frame);
            SDL_PushGPUFragmentUniformData(cmd, 0, &uniforms, sizeof uniforms);
            // マスク自身は描く先なので読めない。使わないので、1x1 を代わりに入れておく。
            const Renderer::MaterialTextures& set = r.materialTextures[i];
            BindImages(r, pass, set, nullptr, images[look.GroupOf(static_cast<int>(i))].textures,
                       shadowMode != 0 ? r.shadowMaps[viewIndex] : r.shadowNone);
            SDL_DrawGPUIndexedPrimitives(pass, material.indexCount, 1, start, 0, 0);
        }
    }
    SDL_EndGPURenderPass(pass);
}

// 髪の落とす影の画像を描く。影を落とす側（髪）の材質を、顔の下・横へ
// 少しずらして、カメラからの距離だけを描く。受ける側（顔）は、自分の画素の所でこれを読み、ずらした髪が自分より
// 決めた距離（fake_gap）以上手前にあれば影にする。距離はずらす前のものなので、後ろ髪は顔より奥のままで、
// 顔には落ちない。画像に入れる値は 1 - 0.25 / 距離（遠いほど 1 に近い。何も無い所は 1）。
// 形は 3 回描く: 引き伸ばしたもの（ずらす向きを向いた頂点だけを動かす。もとの形とずらした先の間が埋まり、
// 生え際のすぐ下にも影がつながる）、全体をずらしたもの、半分だけずらしたもの（板 1 枚の髪は引き伸ばせないので）。
// ずらす向きは、顔の下と横（頭のボーンが基準）。照明の向きは使わない。ずらす量は、影を落とすグループごとに持つ。
// 絵は、カメラからではなく、顔の正面から平行に見たもの（頭のボーンのまわり ±kFakeRange）。カメラを回しても、
// 影を落とす物も影の場所も変わらない。.fx の fake_mask.fx と同じ作り。head は基準の頭の向き、rows は受ける側へ渡す値。
void DrawFakeCast(Renderer& r, SDL_GPUCommandBuffer* cmd, const mdssim::MeshView& mesh, const mdsviewer::Look& look,
                    const float head[4][4], float rows[4][4], const LookImages& images, Vec3 lightDirection) {
    SDL_GPUColorTargetInfo color{};
    color.texture = r.fakeMap;
    color.clear_color = {1.0f, 1.0f, 1.0f, 1.0f}; // いちばん奥
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    color.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPUDepthStencilTargetInfo depth{};
    depth.texture = r.fakeDepth;
    depth.clear_depth = 1.0f;
    depth.load_op = SDL_GPU_LOADOP_CLEAR;
    depth.store_op = SDL_GPU_STOREOP_DONT_CARE;
    depth.stencil_load_op = SDL_GPU_LOADOP_CLEAR;
    depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color, 1, &depth);
    const SDL_GPUBufferBinding vertexBinding{r.vertexBuffer, 0};
    const SDL_GPUBufferBinding indexBinding{r.indexBuffer, 0};
    const float size = static_cast<float>(mdsviewer::kFakeSize), range = mdsviewer::kFakeRange;
    const SDL_GPUViewport viewport{0.0f, 0.0f, size, size, 0.0f, 1.0f};
    const SDL_Rect scissor{0, 0, mdsviewer::kFakeSize, mdsviewer::kFakeSize};
    SDL_SetGPUViewport(pass, &viewport);
    SDL_SetGPUScissor(pass, &scissor);
    // 顔の前・上・キャラの右・頭のボーンの位置。
    const float* front = head[0];
    const float* up = head[1];
    const float* right = head[2];
    const float* center = head[3];
    const auto dot = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
    // 世界から、顔の正面から見た絵へ: 横 = 右 / 範囲、縦 = 上 / 範囲、奥行き = 0.5 - 前 / (範囲 × 2)。
    struct {
        Matrix toScreen;
        float shiftClip[4];
        float shiftWorld[4];
    } frame{};
    Matrix& matrix = frame.toScreen;
    for (int axis = 0; axis < 3; ++axis) {
        matrix.m[axis][0] = right[axis] / range;
        matrix.m[axis][1] = up[axis] / range;
        matrix.m[axis][2] = -front[axis] / (2.0f * range);
    }
    matrix.m[3][0] = -dot(center, right) / range;
    matrix.m[3][1] = -dot(center, up) / range;
    matrix.m[3][2] = 0.5f + dot(center, front) / (2.0f * range);
    matrix.m[3][3] = 1.0f;
    // 受ける側が、自分の場所をこの絵の中の場所へ直すための値（model.frag.hlsl の fakeU・fakeV・fakeD・fakeFront）。
    for (int axis = 0; axis < 3; ++axis) {
        rows[0][axis] = right[axis] / (2.0f * range);
        rows[1][axis] = -up[axis] / (2.0f * range);
        rows[2][axis] = -front[axis] / (2.0f * range);
        rows[3][axis] = front[axis];
    }
    rows[0][3] = 0.5f - dot(center, right) / (2.0f * range);
    rows[1][3] = 0.5f + dot(center, up) / (2.0f * range);
    rows[2][3] = 0.5f + dot(center, front) / (2.0f * range);
    rows[3][3] = 1.0f / (2.0f * range);
    SDL_BindGPUGraphicsPipeline(pass, r.pipelineFake[0]);
    SDL_BindGPUVertexBuffers(pass, 0, &vertexBinding, 1);
    SDL_BindGPUIndexBuffer(pass, &indexBinding,
                           mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT : SDL_GPU_INDEXELEMENTSIZE_16BIT);
    for (float part : {-1.0f, 1.0f, 0.5f}) { // 引き伸ばす、全体、半分
        frame.shiftWorld[3] = part;
        Uint32 first = 0;
        int pushed = -1; // いま送ってあるずらす量の、グループ
        for (std::size_t i = 0; i < mesh.materials.size(); ++i) {
            const mdssim::MeshMaterial& material = mesh.materials[i];
            const Uint32 start = first;
            first += material.indexCount;
            const int index = look.GroupOf(static_cast<int>(i));
            const mdsviewer::LookGroup& group = look.groups[index];
            if (material.indexCount == 0 || !r.Shown(i) || first > mesh.indexCount ||
                !group.Casts())
                continue;
            if (index != pushed) {
                // ずらす量は、影を落とすグループごと: 顔の下へ・横へ。照明もカメラも使わない。
                const float down = group.value[mdsviewer::kLookFakeOffset][0], sideways = group.value[mdsviewer::kLookFakeX][0];
                for (int axis = 0; axis < 3; ++axis)
                    frame.shiftWorld[axis] = -up[axis] * down - right[axis] * sideways;
                frame.shiftClip[0] = -sideways / range;
                frame.shiftClip[1] = -down / range;
                // 見せない材質（影の板）の形は、少し手前に置く（.fx の near と同じ）。
                matrix.m[3][2] = 0.5f + (dot(center, front) - (group.Hidden() ? mdsviewer::kFakeNear : 0.0f)) / (2.0f * range);
                SDL_PushGPUVertexUniformData(cmd, 0, &frame, sizeof frame);
                pushed = index;
            }
            // 画像のアルファで形を抜く（.fx の FakePS と同じ。見せない材質は、薄い板でも形が出るように 0.01 から）。
            // 照明を受ける影の板は、グループの明暗で光の当たる所も抜く（.fx の Gn_FakeLightPS と同じ）。
            struct {
                float cut[4], light[4], sdfA[4], sdfB[4], front[4], up[4], right[4], center[4], plate[4];
            } u{};
            u.plate[0] = group.value[mdsviewer::kLookFakeLightMode][0];
            u.plate[1] = group.value[mdsviewer::kLookFakeLightAngle][0];
            u.cut[0] = material.diffuse[3];
            u.cut[1] = material.texturePath.empty() ? 0.0f : 1.0f;
            u.cut[2] = group.Hidden() ? mdsviewer::kFakeLimitHidden : mdsviewer::kFakeLimit;
            u.cut[3] = group.Hidden() ? group.value[mdsviewer::kLookFakeAlpha][0] : 0.0f;
            const Vec3 toLight = Normalize({-lightDirection.x, -lightDirection.y, -lightDirection.z});
            u.light[0] = toLight.x;
            u.light[1] = toLight.y;
            u.light[2] = toLight.z;
            u.light[3] = group.value[mdsviewer::kLookFakeLight][0] > 0.5f ? 1.0f : 0.0f;
            const float sdfA[4] = {group.value[mdsviewer::kLookSdfMode][0], group.value[mdsviewer::kLookSdfValue][0],
                                   group.value[mdsviewer::kLookSdfFlip][0] > 0.5f ? 1.0f : 0.0f, group.value[mdsviewer::kLookSdfSide][0]};
            const float sdfB[4] = {group.value[mdsviewer::kLookSdfOffset][0], group.value[mdsviewer::kLookSdfStrength][0],
                                   group.value[mdsviewer::kLookSdfBlank][0] > 0.5f ? 1.0f : 0.0f,
                                   group.value[mdsviewer::kLookShadePos][0] + group.value[mdsviewer::kLookFakeLightShift][0]};
            std::memcpy(u.sdfA, sdfA, sizeof sdfA);
            std::memcpy(u.sdfB, sdfB, sizeof sdfB);
            SDL_GPUTexture* sdf = r.white;
            if (static_cast<std::size_t>(index) < images.size()) {
                const LookResources& own = images[static_cast<std::size_t>(index)];
                int sdfAt = 0;
                for (int t = 0; t < mdsviewer::kTextSdfTexture; ++t)
                    if (mdsviewer::LookTextAt(t).image)
                        ++sdfAt;
                if (own.textures[static_cast<std::size_t>(sdfAt)] != nullptr)
                    sdf = own.textures[static_cast<std::size_t>(sdfAt)];
                for (int c = 0; c < 3; ++c) {
                    u.front[c] = own.head[0][c];
                    u.up[c] = own.head[1][c];
                    u.right[c] = own.head[2][c];
                    u.center[c] = own.head[3][c];
                }
            }
            u.front[3] = !group.text[mdsviewer::kTextSdfTexture].empty() && group.value[mdsviewer::kLookSdfStrength][0] > 0.0f &&
                                 sdf != r.white
                             ? 1.0f
                             : 0.0f;
            SDL_PushGPUFragmentUniformData(cmd, 0, &u, sizeof u);
            SDL_GPUTexture* base = i < r.materialTextures.size() ? r.materialTextures[i].base : nullptr;
            const SDL_GPUTextureSamplerBinding bound[2] = {{base != nullptr ? base : r.white, r.sampler}, {sdf, r.altBase[0]}};
            SDL_BindGPUFragmentSamplers(pass, 0, bound, 2);
            SDL_DrawGPUIndexedPrimitives(pass, material.indexCount, 1, start, 0, 0);
        }
    }
    SDL_EndGPURenderPass(pass);
}

// セルフシャドウの影の画像を描く（本家の RenderShadowMap と同じ）。matrix には、世界から影の画像への行列が入る。
bool DrawSelfShadow(Renderer& r, SDL_GPUCommandBuffer* cmd, const mdssim::MeshView& mesh, const OrbitCamera::View& view,
                    int viewIndex, const mdsviewer::SelfShadow& shadow, Vec3 light, Matrix& matrix,
                    const SceneView* fitTo = nullptr, float* fitGain = nullptr, const std::vector<bool>* casts = nullptr,
                    const std::vector<SDL_GPUTexture*>* clips = nullptr) {
    SDL_GPUTexture*& image = r.shadowMaps[viewIndex];
    if (image == nullptr)
        image = MakeShadowTexture(r, mdsviewer::SelfShadow::kImageSize, false);
    if (r.shadowDepth == nullptr)
        r.shadowDepth = MakeShadowTexture(r, mdsviewer::SelfShadow::kImageSize, true);
    if (image == nullptr || r.shadowDepth == nullptr)
        return false;
    const Vec3 forward = Cross(view.right, view.up);
    const float lightWay[3] = {light.x, light.y, light.z}, eye[3] = {view.eye.x, view.eye.y, view.eye.z},
                way[3] = {forward.x, forward.y, forward.z};
    mdsviewer::SelfShadowMatrix(shadow, lightWay, eye, way, matrix.m);
    if (fitGain != nullptr)
        *fitGain = 0.0f;
    if (fitTo != nullptr && fitGain != nullptr) {
        // ray モード: 写っている所に合わせる（パースのないビューでは、モデル全体に合わせる）。
        const Matrix& vp = view.viewProjection;
        const bool perspective = !(vp.m[0][3] == 0.0f && vp.m[1][3] == 0.0f && vp.m[2][3] == 0.0f);
        const float tanY = perspective ? view.tanHalfFov : 0.0f;
        const mdsviewer::ShadowCamera camera{{eye[0], eye[1], eye[2]},
                                             {view.right.x, view.right.y, view.right.z},
                                             {view.up.x, view.up.y, view.up.z},
                                             {way[0], way[1], way[2]},
                                             tanY * fitTo->w / std::max(fitTo->h, 1.0f),
                                             tanY};
        Matrix fitted{};
        const float perUnit = mdsviewer::FitShadowMatrix(lightWay, mesh.vertices, mesh.vertexStride, mesh.vertexCount, camera, fitted.m);
        if (perUnit > 0.0f) {
            matrix = fitted;
            // 影の濃さ: 遮る物が 0.04 離れた所で影が始まり、0.3 でいっぱいになる（世界の長さ。ray.frag の start と組）。
            *fitGain = 3.85f / perUnit;
        }
    }
    SDL_GPUColorTargetInfo color{};
    color.texture = image;
    color.clear_color = {1.0f, 1.0f, 1.0f, 1.0f};
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    color.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPUDepthStencilTargetInfo depth{};
    depth.texture = r.shadowDepth;
    depth.clear_depth = 1.0f;
    depth.load_op = SDL_GPU_LOADOP_CLEAR;
    depth.store_op = SDL_GPU_STOREOP_DONT_CARE;
    depth.stencil_load_op = SDL_GPU_LOADOP_CLEAR;
    depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color, 1, &depth);
    const SDL_GPUBufferBinding vertexBinding{r.vertexBuffer, 0};
    const SDL_GPUBufferBinding indexBinding{r.indexBuffer, 0};
    SDL_PushGPUVertexUniformData(cmd, 0, &matrix, sizeof matrix);
    SDL_GPUGraphicsPipeline* bound = nullptr;
    Uint32 first = 0;
    std::size_t number = 0;
    for (const mdssim::MeshMaterial& material : mesh.materials) {
        const Uint32 start = first;
        first += material.indexCount;
        const std::size_t index = number++;
        if (!material.castShadow || material.indexCount == 0 || !r.Drawn(index) || first > mesh.indexCount)
            continue;
        // ray モードで「影を落とす」を切ったグループの材質は、影の画像に描かない。
        if (casts != nullptr && index < casts->size() && !(*casts)[index])
            continue;
        // clips に画像がある材質は、その透明な所を切り抜く（AlternativeFull モード）。
        SDL_GPUTexture* clip = clips != nullptr && index < clips->size() ? (*clips)[index] : nullptr;
        SDL_GPUGraphicsPipeline* wanted = (clip != nullptr ? r.pipelineAltCast : r.pipelineCast)[material.castDoubleSided ? 1 : 0];
        if (clip != nullptr) {
            const SDL_GPUTextureSamplerBinding image{clip, r.altBase[0]};
            SDL_BindGPUFragmentSamplers(pass, 0, &image, 1);
        }
        if (wanted != bound) {
            SDL_BindGPUGraphicsPipeline(pass, wanted);
            SDL_BindGPUVertexBuffers(pass, 0, &vertexBinding, 1);
            SDL_BindGPUIndexBuffer(pass, &indexBinding,
                                   mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT : SDL_GPU_INDEXELEMENTSIZE_16BIT);
            bound = wanted;
        }
        SDL_DrawGPUIndexedPrimitives(pass, material.indexCount, 1, start, 0, 0);
    }
    SDL_EndGPURenderPass(pass);
    return true;
}

// ray モードで描くときの持ち物（空の画像と、場面・材質の値）。
struct RayDraw {
    const mdsviewer::RayEnv* env = nullptr;
    mdsviewer::RayScene scene;
    // 材質の値: グループごと（groups と、材質からグループを引く look）。fixed があれば、全部の材質にその値（確認用）。
    const mdsviewer::RayLook* groups = nullptr;
    const mdsviewer::Look* look = nullptr;
    const mdsviewer::RayMaterial* fixed = nullptr;
    // 材質の画像を読む。
    mdsviewer::TextureCache* textures = nullptr;
    std::string modelPath;
    // 顔の前・上・キャラの右・頭のボーンの位置（顔の SDF 影）。
    float head[4][4] = {{0.0f, 0.0f, -1.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f, 0.0f}, {}};
};

// ray モードの、ピクセルシェーダーへ渡す値（shaders/ray.frag.hlsl の Material と同じ並び）。
struct RayUniforms {
    float diffuse[4];
    float switches[4];
    float toLight[4];
    float sun[4];
    float eye[4];
    float surface[4];
    float custom[4];
    float emissive[4];
    float albedoScale[4];
    float env[4];
    Matrix lightMatrix;
    float shadowInfo[4];
    float shadowColor[4];
    float cameraRight[4];
    float cameraUp[4];
    float cameraForward[4];
    float mapOn[4];
    float mapOn2[4];
    float mapLoop[4];
    float mapLoop2[4];
    float sdfInfo[4];
    float headFront[4];
    float headUp[4];
    float headRight[4];
};

// 1 つのビューを ray モードで描く: 空、材質の順。輪郭線・地面の影・方眼は描かない。
void DrawRayView(Renderer& r, SDL_GPUCommandBuffer* cmd, SDL_GPURenderPass* pass, const mdssim::MeshView& mesh,
                 const SceneView& pane, const RayDraw& ray, Vec3 lightDirection, int shadowMode, const Matrix& lightMatrix,
                 SDL_GPUTexture* shadowImage, float shadowGain) {
    const OrbitCamera::View& view = pane.view;
    const Matrix& vp = view.viewProjection;
    const bool perspective = !(vp.m[0][3] == 0.0f && vp.m[1][3] == 0.0f && vp.m[2][3] == 0.0f);
    if (perspective && r.pipelineSky != nullptr) {
        // 画面の点から、見ている向きを出す: 前 + 右 × 横 + 上 × 縦。
        const Vec3 forward = Normalize({view.right.y * view.up.z - view.right.z * view.up.y,
                                        view.right.z * view.up.x - view.right.x * view.up.z,
                                        view.right.x * view.up.y - view.right.y * view.up.x});
        const float tanY = view.tanHalfFov, tanX = tanY * pane.w / std::max(pane.h, 1.0f);
        const float sky[12] = {forward.x, forward.y, forward.z, ray.scene.exposure,
                               view.right.x * tanX, view.right.y * tanX, view.right.z * tanX, ray.env->skyRgbt ? 1.0f : 0.0f,
                               view.up.x * tanY, view.up.y * tanY, view.up.z * tanY, 0.0f};
        SDL_BindGPUGraphicsPipeline(pass, r.pipelineSky);
        const SDL_GPUTextureSamplerBinding image{ray.env->skybox, r.clampSampler};
        SDL_BindGPUFragmentSamplers(pass, 0, &image, 1);
        SDL_PushGPUFragmentUniformData(cmd, 0, sky, sizeof sky);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    }
    VertexUniforms frame = FrameUniforms(view, lightDirection);
    const SDL_GPUBufferBinding vertexBinding{r.vertexBuffer, 0};
    const SDL_GPUBufferBinding indexBinding{r.indexBuffer, 0};
    SDL_GPUGraphicsPipeline* bound = nullptr;
    Uint32 first = 0;
    std::size_t index = 0;
    for (const mdssim::MeshMaterial& material : mesh.materials) {
        const Renderer::MaterialTextures& set = r.materialTextures[index++];
        SDL_GPUGraphicsPipeline* wanted = r.pipelineRay[material.doubleSided ? 1 : 0];
        if (wanted != bound) {
            SDL_BindGPUGraphicsPipeline(pass, wanted);
            SDL_BindGPUVertexBuffers(pass, 0, &vertexBinding, 1);
            SDL_BindGPUIndexBuffer(pass, &indexBinding,
                                   mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT : SDL_GPU_INDEXELEMENTSIZE_16BIT);
            bound = wanted;
        }
        const mdsviewer::RayMaterial m = ray.fixed != nullptr ? *ray.fixed
                                         : ray.groups != nullptr && ray.look != nullptr
                                               ? ray.groups->Get(ray.look->GroupOf(static_cast<int>(index - 1)))
                                               : mdsviewer::RayMaterial();
        RayUniforms u{};
        std::memcpy(u.diffuse, material.diffuse, sizeof u.diffuse);
        u.switches[0] = material.texturePath.empty() ? 0.0f : 1.0f;
        std::memcpy(u.toLight, frame.toLight, sizeof u.toLight);
        // ray-mmd の SunColor は MMD の照明の色（既定 154/255）。
        for (int c = 0; c < 3; ++c)
            u.sun[c] = kLightColor * ray.scene.sunIntensity;
        u.sun[3] = ray.scene.exposure;
        std::memcpy(u.eye, frame.eyePosition, sizeof u.eye);
        u.surface[0] = m.smoothness;
        u.surface[1] = m.metalness;
        u.surface[2] = m.specular;
        u.surface[3] = static_cast<float>(m.kind);
        u.custom[0] = m.customA;
        std::memcpy(u.custom + 1, m.customB, sizeof m.customB);
        std::memcpy(u.emissive, m.emissive, sizeof m.emissive);
        u.emissive[3] = m.emissiveIntensity;
        std::memcpy(u.albedoScale, m.albedo, sizeof m.albedo);
        u.env[0] = static_cast<float>(ray.env->specularLevels - 1);
        u.env[1] = ray.scene.envDiffuse;
        u.env[2] = ray.scene.envSpecular;
        u.env[3] = ray.scene.envSss;
        u.lightMatrix = lightMatrix;
        u.shadowInfo[0] = static_cast<float>(shadowMode);
        u.shadowInfo[1] = material.receiveShadow ? 1.0f : 0.0f;
        u.shadowInfo[2] = static_cast<float>(mdsviewer::SelfShadow::kImageSize);
        u.shadowInfo[3] = shadowGain; // 0 なら、MMD の影の決まり
        for (int c = 0; c < 3; ++c) // ray.fx の mColorShadowSunP は、モーフの値の 2 乗
            u.shadowColor[c] = ray.scene.shadowColor[c] * ray.scene.shadowColor[c];
        const Vec3 ahead = Normalize({view.right.y * view.up.z - view.right.z * view.up.y,
                                      view.right.z * view.up.x - view.right.x * view.up.z,
                                      view.right.x * view.up.y - view.right.y * view.up.x});
        const float axes[3][3] = {{view.right.x, view.right.y, view.right.z}, {view.up.x, view.up.y, view.up.z}, {ahead.x, ahead.y, ahead.z}};
        std::memcpy(u.cameraRight, axes[0], sizeof axes[0]);
        std::memcpy(u.cameraUp, axes[1], sizeof axes[1]);
        std::memcpy(u.cameraForward, axes[2], sizeof axes[2]);
        SDL_PushGPUVertexUniformData(cmd, 0, &frame, sizeof frame);
        SDL_PushGPUFragmentUniformData(cmd, 0, &u, sizeof u);
        SDL_GPUTextureSamplerBinding bindings[4 + mdsviewer::kRayMapCount] = {{set.base, r.sampler},
                                                                              {ray.env->diffuse, r.clampSampler},
                                                                              {ray.env->specular, r.clampSampler},
                                                                              {ray.env->brdf, r.clampSampler}};
        // 材質の画像。読めなかった画像（白が返る）は、使わないものとして描く。
        bool on[mdsviewer::kRayMapCount] = {};
        for (int i = 0; i < mdsviewer::kRayMapCount; ++i) {
            SDL_GPUTexture* image = r.white;
            if (!m.map[i].empty() && ray.textures != nullptr) {
                image = ray.textures->Get(mdsviewer::LookImagePath(ray.modelPath, m.map[i]));
                on[i] = image != nullptr && image != r.white;
            }
            bindings[4 + i] = {on[i] ? image : r.white, r.sampler};
        }
        u.mapOn[0] = on[mdsviewer::kRayMapNormal] ? 1.0f : 0.0f;
        u.mapOn[1] = on[mdsviewer::kRayMapNormalSub] ? 1.0f : 0.0f;
        u.mapOn[2] = on[mdsviewer::kRayMapSmoothness] ? 1.0f : 0.0f;
        u.mapOn[3] = on[mdsviewer::kRayMapMetalness] ? 1.0f : 0.0f;
        u.mapOn2[0] = on[mdsviewer::kRayMapOcclusion] ? 1.0f : 0.0f;
        u.mapOn2[1] = on[mdsviewer::kRayMapEmissive] ? 1.0f : 0.0f;
        u.mapOn2[2] = static_cast<float>(m.smoothnessMapType);
        u.mapLoop[0] = m.mapLoop[mdsviewer::kRayMapNormal];
        u.mapLoop[1] = m.mapLoop[mdsviewer::kRayMapNormalSub];
        u.mapLoop[2] = m.mapLoop[mdsviewer::kRayMapSmoothness];
        u.mapLoop[3] = m.mapLoop[mdsviewer::kRayMapMetalness];
        u.mapLoop2[0] = m.mapLoop[mdsviewer::kRayMapOcclusion];
        u.mapLoop2[1] = m.mapLoop[mdsviewer::kRayMapEmissive];
        u.mapLoop2[2] = m.normalScale[0];
        u.mapLoop2[3] = m.normalScale[1];
        u.sdfInfo[0] = on[mdsviewer::kRayMapSdf] ? 1.0f : 0.0f;
        u.sdfInfo[1] = std::max(m.sdfSoft, 0.0005f);
        u.sdfInfo[2] = m.sdfFlip ? 1.0f : 0.0f;
        u.sdfInfo[3] = static_cast<float>(m.sdfType);
        std::memcpy(u.headFront, ray.head[0], sizeof u.headFront);
        std::memcpy(u.headUp, ray.head[1], sizeof u.headUp);
        std::memcpy(u.headRight, ray.head[2], sizeof u.headRight);
        SDL_PushGPUFragmentUniformData(cmd, 0, &u, sizeof u);
        SDL_BindGPUFragmentSamplers(pass, 0, bindings, 4 + mdsviewer::kRayMapCount);
        SDL_BindGPUFragmentStorageTextures(pass, 0, &shadowImage, 1);
        if (material.indexCount != 0 && r.Shown(index - 1) && first + material.indexCount <= mesh.indexCount)
            SDL_DrawGPUIndexedPrimitives(pass, material.indexCount, 1, first, 0, 0);
        first += material.indexCount;
    }
}

// AlternativeFull モードで描くときの持ち物。
struct AltDraw {
    const mdsviewer::AltLook* alt = nullptr;
    const mdsviewer::Look* look = nullptr; // 材質からグループを引く
    mdsviewer::TextureCache* textures = nullptr;
    std::string modelPath;
    LookImages heads; // グループごとの、顔の向き（head だけを使う）
    float dropBone[3] = {}; // ボーン DSOffset の位置（無ければ 0）

    const mdsviewer::AltMaterial& Of(std::size_t material) const {
        static const mdsviewer::AltMaterial none;
        const std::size_t group = static_cast<std::size_t>(look->GroupOf(static_cast<int>(material)));
        return group < alt->groups.size() ? alt->groups[group] : none;
    }
    // 画像。無い・読めないときは nullptr。
    SDL_GPUTexture* Image(const mdsviewer::AltMaterial& m, int text) const {
        std::string path = m.text[text];
        if (path.empty() && text == mdsviewer::kAltHint)
            path = mdsviewer::AltDefaultHint(alt->root);
        if (path.empty())
            return nullptr;
        SDL_GPUTexture* image = textures->Get(mdsviewer::LookImagePath(modelPath, path));
        return image != textures->White() ? image : nullptr;
    }
};

// AlternativeFull モードの、ピクセルシェーダーへ渡す値（shaders/alt.frag.hlsl の Material と同じ並び）。
struct AltUniforms {
    float color[4], toLight[4], eye[4], specular[4], cameraRight[4], cameraUp[4], shadowTint[4];
    Matrix lightMatrix;
    float shadowInfo[4], base[4], highlight[4], selfMul[4], reflection[4], images[4], normalInfo[4], edge[4], shadowUse[4],
        lighting[4], fills[4], fillOn[4], sdfA[4], sdfB[4], sdfC[4];
    Matrix mmdMatrix;
    float esInfo[4], mmdLight[4], aoInfo[4], pane[4], head[4][4];
};

// 2D ドロップシャドウのマスク: 影の元の材質を、光の向きと DropHair.x の位置の分だけずらして白で、ほかの物を黒で描く。
// 描く先は、髪ごしのマスクの画像（AlternativeFull モードでは使わない）を借りる。
void DrawAltDrop(Renderer& r, SDL_GPUCommandBuffer* cmd, const mdssim::MeshView& mesh, const SceneView* views, int viewCount,
                 const AltDraw& alt, Vec3 lightDirection) {
    SDL_GPUColorTargetInfo color{};
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    if (r.throughMaskMultisampled != nullptr) {
        color.texture = r.throughMaskMultisampled;
        color.resolve_texture = r.throughMask;
        color.store_op = SDL_GPU_STOREOP_RESOLVE;
    } else {
        color.texture = r.throughMask;
        color.store_op = SDL_GPU_STOREOP_STORE;
    }
    SDL_GPUDepthStencilTargetInfo depth{};
    depth.texture = r.depth;
    depth.clear_depth = 1.0f;
    depth.load_op = SDL_GPU_LOADOP_CLEAR;
    depth.store_op = SDL_GPU_STOREOP_DONT_CARE;
    depth.stencil_load_op = SDL_GPU_LOADOP_CLEAR;
    depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color, 1, &depth);
    const SDL_GPUBufferBinding vertexBinding{r.vertexBuffer, 0};
    const SDL_GPUBufferBinding indexBinding{r.indexBuffer, 0};
    const Vec3 light = Normalize(lightDirection);
    const mdsviewer::AltLook& set = *alt.alt;
    for (int viewIndex = 0; viewIndex < viewCount; ++viewIndex) {
        const SceneView& pane = views[viewIndex];
        const SDL_GPUViewport viewport{pane.x, pane.y, pane.w, pane.h, 0.0f, 1.0f};
        const SDL_Rect scissor{static_cast<int>(pane.x), static_cast<int>(pane.y), static_cast<int>(pane.w), static_cast<int>(pane.h)};
        SDL_SetGPUViewport(pass, &viewport);
        SDL_SetGPUScissor(pass, &scissor);
        const OrbitCamera::View& view = pane.view;
        const float lightX = light.x * view.right.x + light.y * view.right.y + light.z * view.right.z,
                    lightY = light.x * view.up.x + light.y * view.up.y + light.z * view.up.z;
        const Vec3 deep = Cross(view.right, view.up);
        const float shift = set.dropLight ? set.dropRate * 0.5f : 0.0f;
        Uint32 first = 0;
        for (std::size_t i = 0; i < mesh.materials.size(); ++i) {
            const mdssim::MeshMaterial& material = mesh.materials[i];
            const Uint32 start = first;
            first += material.indexCount;
            if (material.indexCount == 0 || !r.Drawn(i) || first > mesh.indexCount)
                continue;
            const bool source = set.DropsShadow(static_cast<int>(i), alt.look->GroupOf(static_cast<int>(i)));
            SDL_BindGPUGraphicsPipeline(pass, r.pipelineAltDrop[material.doubleSided ? 1 : 0]);
            SDL_BindGPUVertexBuffers(pass, 0, &vertexBinding, 1);
            SDL_BindGPUIndexBuffer(pass, &indexBinding, mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT : SDL_GPU_INDEXELEMENTSIZE_16BIT);
            const float info[4] = {source ? 1.0f : 0.0f, material.texturePath.empty() ? 0.0f : 1.0f, material.diffuse[3], 0.0f};
            SDL_PushGPUFragmentUniformData(cmd, 0, info, sizeof info);
            const SDL_GPUTextureSamplerBinding image{r.materialTextures[i].base, r.altBase[0]};
            SDL_BindGPUFragmentSamplers(pass, 0, &image, 1);
            // ほかの物は、元の場所と、DropHair.x の位置の分だけずらした場所の 2 回描く。
            for (int turn = 0; turn < (source ? 1 : 2); ++turn) {
                Matrix move{};
                for (int c = 0; c < 4; ++c)
                    move.m[c][c] = 1.0f;
                const bool shifted = source || turn == 1;
                float off[3] = {};
                for (int c = 0; c < 3; ++c)
                    off[c] = (shifted ? set.dropOffset[c] : 0.0f) + (source ? alt.dropBone[c] : 0.0f);
                off[0] += source ? lightX * shift : 0.0f;
                off[1] += source ? lightY * shift : 0.0f;
                if (set.dropSpace == 1) { // カメラから見た横・縦・奥
                    const float world[3] = {off[0] * view.right.x + off[1] * view.up.x + off[2] * deep.x,
                                            off[0] * view.right.y + off[1] * view.up.y + off[2] * deep.y,
                                            off[0] * view.right.z + off[1] * view.up.z + off[2] * deep.z};
                    std::memcpy(off, world, sizeof off);
                }
                for (int c = 0; c < 3; ++c)
                    move.m[3][c] = off[c];
                VertexUniforms frame = FrameUniforms(view, lightDirection);
                frame.viewProjection = Multiply(move, view.viewProjection);
                SDL_PushGPUVertexUniformData(cmd, 0, &frame, sizeof frame);
                SDL_DrawGPUIndexedPrimitives(pass, material.indexCount, 1, start, 0, 0);
            }
        }
    }
    SDL_EndGPURenderPass(pass);
}

// すき間の影用に、面の向きと奥行きを描く。描けたら true。
bool DrawAltDepth(Renderer& r, SDL_GPUCommandBuffer* cmd, const mdssim::MeshView& mesh, const SceneView* views, int viewCount, Vec3 lightDirection, const mdsviewer::AltLook& set) {
    if (r.altDepthMap == nullptr) {
        SDL_GPUTextureCreateInfo info{};
        info.type = SDL_GPU_TEXTURETYPE_2D;
        info.width = r.width;
        info.height = r.height;
        info.layer_count_or_depth = 1;
        info.num_levels = 1;
        info.sample_count = SDL_GPU_SAMPLECOUNT_1;
        info.format = kAltDepthFormat;
        info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_GRAPHICS_STORAGE_READ;
        r.altDepthMap = SDL_CreateGPUTexture(r.device, &info);
        info.format = kShadowFormat;
        r.altAoMap = SDL_CreateGPUTexture(r.device, &info);
        info.format = r.depthFormat;
        info.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        r.altDepthBuffer = SDL_CreateGPUTexture(r.device, &info);
    }
    if (r.altDepthMap == nullptr || r.altDepthBuffer == nullptr || r.altAoMap == nullptr || r.pipelineAltAo == nullptr || r.pipelineAltDepth[0] == nullptr || r.pipelineAltDepth[1] == nullptr)
        return false;
    SDL_GPUColorTargetInfo color{};
    color.texture = r.altDepthMap;
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    color.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPUDepthStencilTargetInfo depth{};
    depth.texture = r.altDepthBuffer;
    depth.clear_depth = 1.0f;
    depth.load_op = SDL_GPU_LOADOP_CLEAR;
    depth.store_op = SDL_GPU_STOREOP_DONT_CARE;
    depth.stencil_load_op = SDL_GPU_LOADOP_CLEAR;
    depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color, 1, &depth);
    const SDL_GPUBufferBinding vertexBinding{r.vertexBuffer, 0};
    const SDL_GPUBufferBinding indexBinding{r.indexBuffer, 0};
    for (int viewIndex = 0; viewIndex < viewCount; ++viewIndex) {
        const SceneView& pane = views[viewIndex];
        const SDL_GPUViewport viewport{pane.x, pane.y, pane.w, pane.h, 0.0f, 1.0f};
        const SDL_Rect scissor{static_cast<int>(pane.x), static_cast<int>(pane.y), static_cast<int>(pane.w), static_cast<int>(pane.h)};
        SDL_SetGPUViewport(pass, &viewport);
        SDL_SetGPUScissor(pass, &scissor);
        const VertexUniforms frame = FrameUniforms(pane.view, lightDirection);
        SDL_PushGPUVertexUniformData(cmd, 0, &frame, sizeof frame);
        const Vec3 forward = Cross(pane.view.right, pane.view.up);
        Uint32 first = 0;
        for (std::size_t i = 0; i < mesh.materials.size(); ++i) {
            const mdssim::MeshMaterial& material = mesh.materials[i];
            const Uint32 start = first;
            first += material.indexCount;
            if (material.indexCount == 0 || !r.Drawn(i) || first > mesh.indexCount)
                continue;
            SDL_BindGPUGraphicsPipeline(pass, r.pipelineAltDepth[material.doubleSided ? 1 : 0]);
            SDL_BindGPUVertexBuffers(pass, 0, &vertexBinding, 1);
            SDL_BindGPUIndexBuffer(pass, &indexBinding, mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT : SDL_GPU_INDEXELEMENTSIZE_16BIT);
            const float info[8] = {material.texturePath.empty() ? 0.0f : 1.0f, material.diffuse[3], 0.0f, 0.0f, forward.x, forward.y, forward.z, 0.0f};
            SDL_PushGPUFragmentUniformData(cmd, 0, info, sizeof info);
            const SDL_GPUTextureSamplerBinding image{r.materialTextures[i].base, r.altBase[0]};
            SDL_BindGPUFragmentSamplers(pass, 0, &image, 1);
            SDL_DrawGPUIndexedPrimitives(pass, material.indexCount, 1, start, 0, 0);
        }
    }
    SDL_EndGPURenderPass(pass);
    // その画像から、すき間の影を 1 画素ずつ求める（材質を描くときに、ならして読む）。
    SDL_GPUColorTargetInfo target{};
    target.texture = r.altAoMap;
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.store_op = SDL_GPU_STOREOP_STORE;
    pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
    SDL_BindGPUGraphicsPipeline(pass, r.pipelineAltAo);
    SDL_BindGPUFragmentStorageTextures(pass, 0, &r.altDepthMap, 1);
    for (int viewIndex = 0; viewIndex < viewCount; ++viewIndex) {
        const SceneView& pane = views[viewIndex];
        const SDL_GPUViewport viewport{pane.x, pane.y, pane.w, pane.h, 0.0f, 1.0f};
        const SDL_Rect scissor{static_cast<int>(pane.x), static_cast<int>(pane.y), static_cast<int>(pane.w), static_cast<int>(pane.h)};
        SDL_SetGPUViewport(pass, &viewport);
        SDL_SetGPUScissor(pass, &scissor);
        const float info[8] = {set.ssaoSize, 1.0f + set.ssaoOffset[0], 1.0f + set.ssaoOffset[1], 0.0f, pane.x, pane.y, pane.w, pane.h};
        SDL_PushGPUFragmentUniformData(cmd, 0, info, sizeof info);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    }
    SDL_EndGPURenderPass(pass);
    return true;
}

// 1 つのビューの材質を、AlternativeFull モードで描く（独自エッジは、その材質のすぐ後に描く）。
void DrawAltMaterials(Renderer& r, SDL_GPUCommandBuffer* cmd, SDL_GPURenderPass* pass, const mdssim::MeshView& mesh,
                      const SceneView& pane, int viewIndex, const AltDraw& alt, Vec3 lightDirection, int shadowMode,
                      const Matrix* lightMatrices, const float* shadowGains, bool drawEdges, bool drop, bool crevice) {
    const OrbitCamera::View& view = pane.view;
    const SDL_GPUBufferBinding vertexBinding{r.vertexBuffer, 0};
    const SDL_GPUBufferBinding indexBinding{r.indexBuffer, 0};
    VertexUniforms frame = FrameUniforms(view, lightDirection);
    Uint32 first = 0;
    for (std::size_t i = 0; i < mesh.materials.size(); ++i) {
        const mdssim::MeshMaterial& material = mesh.materials[i];
        const Uint32 start = first;
        first += material.indexCount;
        if (material.indexCount == 0 || !r.Drawn(i) || first > mesh.indexCount)
            continue;
        const mdsviewer::AltMaterial& m = alt.Of(i);
        const auto value = [&m](int field) { return m.value[field][0]; };
        const auto on = [&m](int field) { return m.On(field) ? 1.0f : 0.0f; };
        const Renderer::MaterialTextures& set = r.materialTextures[i];
        const int kind = static_cast<int>(value(mdsviewer::kAltShadowKind) + 0.5f);
        const int mapIndex = viewIndex + (kind == 0 ? 0 : 4);
        const bool casting = shadowMode != 0; // 影を受けない材質でも、MMD はセルフシャドウありの計算で描く（実物で確認）
        AltUniforms u{};
        for (int c = 0; c < 3; ++c) {
            u.color[c] = std::min(material.ambient[c] + material.diffuse[c] * kLightColor, 1.0f);
            u.specular[c] = material.specular[c] * kLightColor;
            u.shadowTint[c] = m.value[mdsviewer::kAltShadowColor][c];
        }
        u.color[3] = material.diffuse[3];
        u.specular[3] = material.specularPower;
        u.shadowTint[3] = kLightColor;
        std::memcpy(u.toLight, frame.toLight, sizeof u.toLight);
        std::memcpy(u.mmdLight, frame.toLight, sizeof u.mmdLight);
        const bool es = kind == 2 || kind == 3;
        if (kind == 3) // 拡張ExcellentShadow: 照明は、ExcellentShadow.x の角度
            mdsviewer::AltSecondLight(alt.alt->esRotation, u.toLight);
        // AlternativeFull に付いている ExcellentShadow は、ぼかしが 6 倍、トゥーンの影の効き方が 1 倍（ふつうのものは 3 倍）、MMD標準の影も重ねる。
        const bool bundled = kind == 3 || alt.alt->esBundled;
        u.esInfo[0] = std::max(0.0f, 1.0f + alt.alt->esRotation[0] * 0.01f) * (bundled ? 6.0f : 1.0f);
        u.esInfo[3] = bundled ? 1.0f : 3.0f;
        u.esInfo[1] = std::max(alt.alt->esSize, 0.05f);
        const bool withMmd = casting && es && bundled && r.shadowMaps[viewIndex] != nullptr;
        u.esInfo[2] = withMmd ? 1.0f : 0.0f;
        u.mmdMatrix = lightMatrices[viewIndex];
        u.aoInfo[0] = crevice && es && casting ? alt.alt->ssaoSize : 0.0f;
        u.aoInfo[1] = 1.0f + alt.alt->ssaoOffset[0];
        u.aoInfo[2] = 1.0f + alt.alt->ssaoOffset[1];
        u.pane[0] = pane.x;
        u.pane[1] = pane.y;
        u.pane[2] = pane.w;
        u.pane[3] = pane.h;
        std::memcpy(u.eye, frame.eyePosition, sizeof u.eye);
        std::memcpy(u.cameraRight, frame.cameraRight, sizeof u.cameraRight);
        std::memcpy(u.cameraUp, frame.cameraUp, sizeof u.cameraUp);
        u.lightMatrix = lightMatrices[mapIndex];
        u.shadowInfo[0] = casting ? static_cast<float>(shadowMode) : 0.0f;
        u.shadowInfo[1] = static_cast<float>(kind);
        u.shadowInfo[2] = static_cast<float>(mdsviewer::SelfShadow::kImageSize);
        u.shadowInfo[3] = shadowGains[mapIndex];
        u.base[0] = material.texturePath.empty() ? 0.0f : 1.0f;
        u.base[1] = material.sphereMode == mdssim::SphereMode::None ? 0.0f : material.sphereMode == mdssim::SphereMode::Add ? 2.0f : 1.0f;
        u.base[2] = drop && m.On(mdsviewer::kAltDrop2D) ? 1.0f : 0.0f;
        u.base[3] = on(mdsviewer::kAltAdaptive);
        u.highlight[0] = on(mdsviewer::kAltHighlight);
        u.highlight[1] = value(mdsviewer::kAltHighlightType);
        u.highlight[2] = value(mdsviewer::kAltHighlightPower);
        u.selfMul[0] = on(mdsviewer::kAltSelfMul);
        u.selfMul[1] = value(mdsviewer::kAltSelfMulPower);
        u.selfMul[2] = on(mdsviewer::kAltSelfMulIgnore);
        u.selfMul[3] = on(mdsviewer::kAltAntiLuminous);
        u.reflection[0] = on(mdsviewer::kAltSpecular);
        u.reflection[1] = value(mdsviewer::kAltSpecularKind);
        u.reflection[2] = value(mdsviewer::kAltSpecularBoost);
        u.reflection[3] = m.On(mdsviewer::kAltSphere) ? value(mdsviewer::kAltSphereBoost) : 0.0f;
        // 倍率 0 でも「スフィアを使う」は変わらない（乗算なら黒、加算なら無し）。0 は「スフィアなし」の印なので、避ける。
        if (m.On(mdsviewer::kAltSphere))
            u.reflection[3] = std::max(u.reflection[3], 0.00001f);
        u.normalInfo[0] = value(mdsviewer::kAltNormalScale);
        u.normalInfo[1] = m.On(mdsviewer::kAltParallax) ? std::max(value(mdsviewer::kAltParallaxRate) * 0.001f, 0.0000001f) : 0.0f;
        u.normalInfo[2] = 1.0f - alt.alt->biasGain;
        u.normalInfo[3] = m.On(mdsviewer::kAltFixNormal) ? alt.alt->fixNormal : 0.0f;
        u.edge[1] = value(mdsviewer::kAltEdgePower);
        u.edge[2] = value(mdsviewer::kAltEdgeDark);
        u.shadowUse[0] = value(mdsviewer::kAltShadowPower);
        u.shadowUse[1] = m.On(mdsviewer::kAltSoft) ? value(mdsviewer::kAltSoftPower) : 0.0f;
        u.shadowUse[2] = on(mdsviewer::kAltAfterShading);
        u.lighting[0] = value(mdsviewer::kAltLightKind);
        u.lighting[1] = value(mdsviewer::kAltLambert);
        u.lighting[2] = on(mdsviewer::kAltExtend);
        u.lighting[3] = on(mdsviewer::kAltRim);
        u.fills[0] = value(mdsviewer::kAltFill1Power);
        u.fills[1] = value(mdsviewer::kAltFill2Power);
        u.fills[2] = value(mdsviewer::kAltRimPower);
        u.fills[3] = value(mdsviewer::kAltRimSharp);
        u.fillOn[0] = on(mdsviewer::kAltFill1);
        u.fillOn[1] = on(mdsviewer::kAltFill2);
        u.sdfA[1] = value(mdsviewer::kAltSdfMode);
        u.sdfA[2] = value(mdsviewer::kAltSdfValue);
        u.sdfA[3] = on(mdsviewer::kAltSdfFlip);
        u.sdfB[0] = value(mdsviewer::kAltSdfOffset);
        u.sdfB[1] = std::max(value(mdsviewer::kAltSdfSide), 0.005f);
        u.sdfB[2] = value(mdsviewer::kAltSdfVert);
        u.sdfB[3] = on(mdsviewer::kAltSdfBlank);
        u.sdfC[0] = std::max(value(mdsviewer::kAltSdfSoft), 0.0005f);
        u.sdfC[1] = on(mdsviewer::kAltSdfOnly);
        u.sdfC[2] = drop && alt.alt->dropShow ? 1.0f : 0.0f;
        const std::size_t group = static_cast<std::size_t>(alt.look->GroupOf(static_cast<int>(i)));
        const LookResources front;
        std::memcpy(u.head, group < alt.heads.size() ? alt.heads[group].head : front.head, sizeof u.head);
        float sdfOn = 0.0f;
        const auto image = [&](int text, float& flag) {
            SDL_GPUTexture* found = alt.Image(m, text);
            flag = found != nullptr ? 1.0f : 0.0f;
            return found != nullptr ? found : r.white;
        };
        SDL_GPUSampler* baseSampler =
            m.On(mdsviewer::kAltAniso) ? r.altBase[1 + std::clamp(static_cast<int>(value(mdsviewer::kAltAnisoSamples) + 0.5f), 0, 3)]
                                       : r.altBase[0];
        const SDL_GPUTextureSamplerBinding bindings[kAltSamplers] = {
            {set.base, baseSampler},
            {set.toon, r.clampSampler},
            {set.sphere, r.sampler},
            {image(mdsviewer::kAltHint, u.images[3]), r.altHint},
            {image(mdsviewer::kAltShadowTexture, u.images[0]), r.altFlat},
            {image(mdsviewer::kAltHighlightTexture, u.highlight[3]), r.altFlat},
            {image(mdsviewer::kAltBiasTexture, u.images[1]), r.altFlat},
            {image(mdsviewer::kAltNormal, u.images[2]), r.altImage},
            {image(mdsviewer::kAltEdgeTexture, u.edge[3]), r.altImage},
            {image(mdsviewer::kAltSdf, sdfOn), r.altWrap},
        };
        u.sdfA[0] = sdfOn * value(mdsviewer::kAltSdfStrength);
        SDL_GPUTexture* shadow = casting && r.shadowMaps[mapIndex] != nullptr ? r.shadowMaps[mapIndex] : r.shadowNone;
        SDL_GPUTexture* read[5] = {shadow, drop ? r.throughMask : r.shadowNone, crevice ? r.altDepthMap : r.shadowNone,
                                   withMmd ? r.shadowMaps[viewIndex] : r.shadowNone, crevice ? r.altAoMap : r.shadowNone};
        const auto bind = [&](SDL_GPUGraphicsPipeline* pipeline) {
            SDL_BindGPUGraphicsPipeline(pass, pipeline);
            SDL_BindGPUVertexBuffers(pass, 0, &vertexBinding, 1);
            SDL_BindGPUIndexBuffer(pass, &indexBinding, mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT : SDL_GPU_INDEXELEMENTSIZE_16BIT);
            SDL_BindGPUFragmentSamplers(pass, 0, bindings, kAltSamplers);
            SDL_BindGPUFragmentStorageTextures(pass, 0, read, 5);
        };
        bind(r.pipelineAlt[material.doubleSided ? 1 : 0]);
        SDL_PushGPUVertexUniformData(cmd, 0, &frame, sizeof frame);
        SDL_PushGPUFragmentUniformData(cmd, 0, &u, sizeof u);
        SDL_DrawGPUIndexedPrimitives(pass, material.indexCount, 1, start, 0, 0);
        if (!drawEdges || !m.On(mdsviewer::kAltEdge))
            continue;
        float scaled = 0.0f;
        SDL_GPUTexture* scale = image(mdsviewer::kAltEdgeScaleTexture, scaled);
        bind(r.pipelineAltEdge);
        const SDL_GPUTextureSamplerBinding scaleBinding{scale, r.altImage};
        SDL_BindGPUVertexSamplers(pass, 0, &scaleBinding, 1);
        frame.ownEdge[0] = casting ? 1.0f : 2.0f;
        frame.ownEdge[1] = value(mdsviewer::kAltEdgeWidth) * 0.001f;
        frame.ownEdge[2] = scaled > 0.5f ? value(mdsviewer::kAltEdgeScale) : 0.0f;
        frame.ownEdge[3] = casting ? u.normalInfo[3] : 0.0f;
        u.edge[0] = 1.0f;
        u.base[2] = 0.0f; // AlternativeFull のエッジは、ドロップシャドウを受けない
        if (!casting)
            u.normalInfo[3] = 0.0f;
        SDL_PushGPUVertexUniformData(cmd, 0, &frame, sizeof frame);
        SDL_PushGPUFragmentUniformData(cmd, 0, &u, sizeof u);
        SDL_DrawGPUIndexedPrimitives(pass, material.indexCount, 1, start, 0, 0);
        std::fill(frame.ownEdge, frame.ownEdge + 4, 0.0f);
    }
}

void DrawModel(Renderer& r, SDL_GPUCommandBuffer* cmd, const mdssim::MeshView& mesh,
               const SceneView* views, int viewCount, const float background[3], bool drawEdges,
               bool drawGroundShadow, const mdsviewer::Look& look, const LookImages& images, float seconds, Vec3 lightDirection,
               const mdsviewer::SelfShadow& selfShadow, Vec3 shadowLight, const RayDraw* ray = nullptr, const AltDraw* alt = nullptr,
               const float* wireColor = nullptr, bool weightView = false) {
    // ウェイト表示: 材質の代わりに、重みの色で描く（色が送ってあるときだけ）。
    const bool weight = weightView && r.pipelineWeight != nullptr && r.weightReady &&
                        r.weightBytes == static_cast<Uint32>(mesh.vertexCount * 4 * sizeof(float));
    if (weight)
        ray = nullptr, alt = nullptr;
    if (ray != nullptr && (ray->env == nullptr || !ray->env->Ready() || r.pipelineRay[0] == nullptr || r.pipelineRay[1] == nullptr))
        ray = nullptr; // 空の画像かシェーダーが無い: ふつうの見た目で描く
    if (ray != nullptr || !r.AltReady())
        alt = nullptr;
    const bool ownLook = !weight && ray == nullptr && alt == nullptr && look.enabled; // 調整した見た目で描くか
    r.hidingLook = ownLook ? &look : nullptr;
    // 影の画像は視点で変わるので、3D ビューごとに描いておく。
    // ray モードでは、いつも影を落とす（ray-mmd は、MMD のセルフ影の入切に関係なく影を描く）。
    mdsviewer::SelfShadow shadowUse = selfShadow;
    if (ray != nullptr && shadowUse.mode == 0)
        shadowUse.mode = 1;
    int shadowMode = mesh.vertexCount != 0 && r.vertexBuffer != nullptr ? shadowUse.mode : 0;
    Matrix lightMatrices[8]{};
    float shadowGains[8]{};
    // ray モード: 材質ごとの「影を落とす」（グループの設定）。
    std::vector<bool> casts;
    if (ray != nullptr)
        for (std::size_t i = 0; i < mesh.materials.size(); ++i)
            casts.push_back(ray->fixed != nullptr ? ray->fixed->castShadow
                            : ray->groups != nullptr && ray->look != nullptr
                                  ? ray->groups->Get(ray->look->GroupOf(static_cast<int>(i))).castShadow
                                  : true);
    if (alt != nullptr && shadowMode != 0) {
        // 影の画像は、使われている種類の分だけ描く（MMD標準と、それ以外）。
        bool used[2] = {false, false};
        std::vector<SDL_GPUTexture*> clips(mesh.materials.size(), nullptr);
        for (std::size_t i = 0; i < mesh.materials.size(); ++i) {
            const mdsviewer::AltMaterial& m = alt->Of(i);
            const int kind = static_cast<int>(m.value[mdsviewer::kAltShadowKind][0] + 0.5f);
            used[kind == 0 ? 0 : 1] = true;
            used[0] = used[0] || kind == 3 || (kind == 2 && alt->alt->esBundled); // ExcellentShadow に、MMD標準の影も重ねる
            if (m.On(mdsviewer::kAltAlphaClip) && !mesh.materials[i].texturePath.empty())
                clips[i] = r.materialTextures[i].base;
        }
        for (int i = 0; i < viewCount && shadowMode != 0; ++i)
            for (int kind = 0; kind < 2; ++kind)
                if (used[kind] && !DrawSelfShadow(r, cmd, mesh, views[i].view, i + kind * 4, shadowUse, shadowLight, lightMatrices[i + kind * 4],
                                                  kind == 1 ? &views[i] : nullptr, &shadowGains[i + kind * 4], nullptr, &clips))
                    shadowMode = 0;
    }
    for (int i = 0; i < viewCount && shadowMode != 0 && alt == nullptr; ++i)
        if (!DrawSelfShadow(r, cmd, mesh, views[i].view, i, shadowUse, shadowLight, lightMatrices[i],
                            ray != nullptr ? &views[i] : nullptr, &shadowGains[i], ray != nullptr ? &casts : nullptr))
            shadowMode = 0;
    // 材質が、自前の輪郭線を描くグループに入っているか（調整した見た目を使うときだけ）。
    const auto ownEdgeOf = [&look, alt, ownLook](std::size_t material) {
        if (alt != nullptr)
            return alt->Of(material).On(mdsviewer::kAltEdge);
        return ownLook &&
               look.groups[look.GroupOf(static_cast<int>(material))].value[mdsviewer::kLookEdgeOwn][0] > 0.5f;
    };
    const bool usesThrough = ownLook && mesh.vertexCount != 0 && r.vertexBuffer != nullptr &&
                             look.UsesThrough(static_cast<int>(mesh.materials.size()));
    if (usesThrough)
        DrawThroughMask(r, cmd, mesh, views, viewCount, look, images, seconds, lightDirection, shadowMode, lightMatrices);
    int fakeSource = ownLook && mesh.vertexCount != 0 && r.vertexBuffer != nullptr && r.fakeMap != nullptr
                         ? look.FakeSource(static_cast<int>(mesh.materials.size()))
                         : -1;
    const int fakeFrame = fakeSource >= 0 ? look.FakeFrame(static_cast<int>(mesh.materials.size())) : -1;
    float fakeRows[4][4] = {};
    if (fakeFrame >= 0)
        DrawFakeCast(r, cmd, mesh, look, images[static_cast<std::size_t>(fakeFrame)].head, fakeRows, images, lightDirection);
    else
        fakeSource = -1;
    bool altDrop = false, altCrevice = false;
    if (alt != nullptr && mesh.vertexCount != 0 && r.vertexBuffer != nullptr) {
        bool casters = false, receivers = false;
        for (std::size_t i = 0; i < mesh.materials.size(); ++i) {
            casters = casters || alt->alt->DropsShadow(static_cast<int>(i), alt->look->GroupOf(static_cast<int>(i)));
            receivers = receivers || alt->Of(i).On(mdsviewer::kAltDrop2D);
        }
        altDrop = casters && (receivers || alt->alt->dropShow);
        if (altDrop)
            DrawAltDrop(r, cmd, mesh, views, viewCount, *alt, lightDirection);
        altCrevice = alt->alt->ssao && alt->alt->ssaoSize > 0.0f && DrawAltDepth(r, cmd, mesh, views, viewCount, lightDirection, *alt->alt);
    }
    SDL_GPUColorTargetInfo color{};
    color.clear_color = {background[0], background[1], background[2], 1.0f};
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    if (r.multisampled != nullptr) {
        color.texture = r.multisampled;
        color.resolve_texture = r.color; // 描き終わりに 1 画素 1 色へまとめる
        color.store_op = SDL_GPU_STOREOP_RESOLVE;
    } else {
        color.texture = r.color;
        color.store_op = SDL_GPU_STOREOP_STORE;
    }
    SDL_GPUDepthStencilTargetInfo depth{};
    depth.texture = r.depth;
    depth.clear_depth = 1.0f;
    depth.load_op = SDL_GPU_LOADOP_CLEAR;
    depth.store_op = SDL_GPU_STOREOP_DONT_CARE;
    depth.clear_stencil = 0;
    depth.stencil_load_op = SDL_GPU_LOADOP_CLEAR;
    depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color, 1, &depth);

    for (int viewIndex = 0;
         viewIndex < viewCount && mesh.vertexCount != 0 && r.vertexBuffer != nullptr; ++viewIndex) {
        const SceneView& pane = views[viewIndex];
        const OrbitCamera::View& view = pane.view;
        const SDL_GPUViewport viewport{pane.x, pane.y, pane.w, pane.h, 0.0f, 1.0f};
        const SDL_Rect scissor{static_cast<int>(pane.x), static_cast<int>(pane.y),
                               static_cast<int>(pane.w), static_cast<int>(pane.h)};
        SDL_SetGPUViewport(pass, &viewport);
        SDL_SetGPUScissor(pass, &scissor);
        // ワイヤーフレーム: 表示している材質の、面の辺を全部（モデルを描いたあとに重ねる）。
        const auto drawWire = [&]() {
            if (wireColor == nullptr || r.pipelineWire == nullptr)
                return;
            SDL_BindGPUGraphicsPipeline(pass, r.pipelineWire);
            const SDL_GPUBufferBinding vertices{r.vertexBuffer, 0};
            const SDL_GPUBufferBinding indices{r.indexBuffer, 0};
            SDL_BindGPUVertexBuffers(pass, 0, &vertices, 1);
            SDL_BindGPUIndexBuffer(pass, &indices, mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT : SDL_GPU_INDEXELEMENTSIZE_16BIT);
            const VertexUniforms wireFrame = FrameUniforms(view, lightDirection);
            SDL_PushGPUVertexUniformData(cmd, 0, &wireFrame, sizeof wireFrame);
            SDL_PushGPUFragmentUniformData(cmd, 0, wireColor, 4 * sizeof(float));
            Uint32 start = 0;
            for (std::size_t i = 0; i < mesh.materials.size(); ++i) {
                const Uint32 count = mesh.materials[i].indexCount;
                if (count != 0 && r.Drawn(i) && start + count <= mesh.indexCount)
                    SDL_DrawGPUIndexedPrimitives(pass, count, 1, start, 0, 0);
                start += count;
            }
        };
        if (ray != nullptr) {
            DrawRayView(r, cmd, pass, mesh, pane, *ray, lightDirection, shadowMode, lightMatrices[viewIndex],
                        shadowMode != 0 ? r.shadowMaps[viewIndex] : r.shadowNone, shadowGains[viewIndex]);
            drawWire();
            continue;
        }
        // 方眼。モデルより先に描く（300 奥に置いてあるので、モデルの後ろに回る）。
        if (pane.gridCount != 0 && r.gridBuffer != nullptr && r.pipelineEdge != nullptr) {
            SDL_BindGPUGraphicsPipeline(pass, r.pipelineEdge);
            const SDL_GPUBufferBinding gridBinding{r.gridBuffer, 0};
            SDL_BindGPUVertexBuffers(pass, 0, &gridBinding, 1);
            SDL_PushGPUVertexUniformData(cmd, 0, &view.viewProjection, sizeof view.viewProjection);
            SDL_DrawGPUPrimitives(pass, pane.gridCount, 1, pane.gridFirst, 0);
        }
        VertexUniforms frame = FrameUniforms(view, lightDirection);
        const SDL_GPUBufferBinding vertexBinding{r.vertexBuffer, 0};
        const SDL_GPUBufferBinding indexBinding{r.indexBuffer, 0};

        // 地面の影。本家と同じく本体より先に描く。光の向きに沿って y = 0.1 の面へつぶす行列
        //（本家の BeginProjectedGroundShadow と同じ並び）を、カメラの行列の前に掛ける。
        if (drawGroundShadow && mesh.edgeVertices != nullptr && lightDirection.y < -0.05f) { // 水平に近い光では影が伸びすぎる
            Matrix flatten{};
            flatten.m[0][0] = 1.0f;
            flatten.m[1][0] = -lightDirection.x / lightDirection.y;
            flatten.m[1][2] = -lightDirection.z / lightDirection.y;
            flatten.m[2][2] = 1.0f;
            flatten.m[3][1] = 0.10000000149011612f;
            flatten.m[3][3] = 1.0f;
            const Matrix shadowMatrix = Multiply(flatten, view.viewProjection);
            SDL_BindGPUGraphicsPipeline(pass, r.pipelineGroundShadow);
            SDL_SetGPUStencilReference(pass, 2);
            const SDL_GPUBufferBinding edgeBinding{r.edgeBuffer, 0};
            SDL_BindGPUVertexBuffers(pass, 0, &edgeBinding, 1);
            SDL_BindGPUIndexBuffer(pass, &indexBinding,
                                   mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT
                                                       : SDL_GPU_INDEXELEMENTSIZE_16BIT);
            SDL_PushGPUVertexUniformData(cmd, 0, &shadowMatrix, sizeof shadowMatrix);
            Uint32 start = 0;
            std::size_t number = 0;
            for (const mdssim::MeshMaterial& material : mesh.materials) {
                if (r.Drawn(number++) && material.groundShadow && material.indexCount != 0 &&
                    start + material.indexCount <= mesh.indexCount)
                    SDL_DrawGPUIndexedPrimitives(pass, material.indexCount, 1, start, 0, 0);
                start += material.indexCount;
            }
        }
        if (weight) {
            struct {
                Matrix viewProjection;
                float eye[4];
            } weightFrame{view.viewProjection, {frame.eyePosition[0], frame.eyePosition[1], frame.eyePosition[2], 1.0f}};
            SDL_BindGPUGraphicsPipeline(pass, r.pipelineWeight);
            const SDL_GPUBufferBinding buffers[2] = {{r.vertexBuffer, 0}, {r.weightBuffer, 0}};
            SDL_BindGPUVertexBuffers(pass, 0, buffers, 2);
            SDL_BindGPUIndexBuffer(pass, &indexBinding, mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT : SDL_GPU_INDEXELEMENTSIZE_16BIT);
            SDL_PushGPUVertexUniformData(cmd, 0, &weightFrame, sizeof weightFrame);
            Uint32 start = 0;
            for (std::size_t i = 0; i < mesh.materials.size(); ++i) {
                const Uint32 count = mesh.materials[i].indexCount;
                if (count != 0 && r.Drawn(i) && start + count <= mesh.indexCount)
                    SDL_DrawGPUIndexedPrimitives(pass, count, 1, start, 0, 0);
                start += count;
            }
            drawWire();
            continue;
        }
        SDL_GPUGraphicsPipeline* bound = nullptr;
        Uint32 first = 0;
        std::size_t index = 0;
        if (alt != nullptr)
            DrawAltMaterials(r, cmd, pass, mesh, pane, viewIndex, *alt, lightDirection, shadowMode, lightMatrices, shadowGains, drawEdges,
                             altDrop, altCrevice);
        for (const mdssim::MeshMaterial& material : mesh.materials) {
            if (alt != nullptr)
                break; // もう描いた
            const Renderer::MaterialTextures& set = r.materialTextures[index++];
            SDL_GPUGraphicsPipeline* wanted =
                material.doubleSided ? r.pipelineCullNone : r.pipelineCullBack;
            // 影の板のグループは、乗算で重ねる（見せないグループは、どのみち捨てるので普通のまま）。
            const mdsviewer::LookGroup& lookGroup = look.groups[look.GroupOf(static_cast<int>(index - 1))];
            if (look.enabled && lookGroup.value[mdsviewer::kLookPlaneShadow][0] > 0.5f &&
                lookGroup.value[mdsviewer::kLookFakeHide][0] <= 0.5f && r.pipelineMultiply[0] != nullptr &&
                r.pipelineMultiply[1] != nullptr)
                wanted = r.pipelineMultiply[material.doubleSided ? 1 : 0];
            if (wanted != bound) {
                SDL_BindGPUGraphicsPipeline(pass, wanted);
                SDL_BindGPUVertexBuffers(pass, 0, &vertexBinding, 1);
                SDL_BindGPUIndexBuffer(pass, &indexBinding,
                                       mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT
                                                           : SDL_GPU_INDEXELEMENTSIZE_16BIT);
                bound = wanted;
            }
            const int number = static_cast<int>(index - 1);
            FragmentUniforms uniforms = MaterialUniforms(material, number, look, frame, seconds);
            ApplyResources(uniforms, r.white, images[look.GroupOf(number)]);
            if (usesThrough && look.RoleOf(number) == mdsviewer::ThroughRole::Hair) {
                uniforms.through[0] = look.groups[look.GroupOf(number)].value[mdsviewer::kLookThroughHair][0];
                uniforms.through[1] = 1.0f / static_cast<float>(r.width);
                uniforms.through[2] = 1.0f / static_cast<float>(r.height);
            }
            uniforms.through[3] = fakeSource >= 0 ? 1.0f : 0.0f;
            std::memcpy(uniforms.fake, fakeRows, sizeof uniforms.fake);
            ApplyShadow(uniforms, material, shadowMode, lightMatrices[viewIndex]);
            SDL_PushGPUVertexUniformData(cmd, 0, &frame, sizeof frame);
            SDL_PushGPUFragmentUniformData(cmd, 0, &uniforms, sizeof uniforms);
            BindImages(r, pass, set, r.throughMask, images[look.GroupOf(number)].textures,
                       shadowMode != 0 ? r.shadowMaps[viewIndex] : r.shadowNone, fakeSource >= 0 ? r.fakeMap : nullptr);
            if (material.indexCount != 0 && r.Drawn(index - 1) && first + material.indexCount <= mesh.indexCount)
                SDL_DrawGPUIndexedPrimitives(pass, material.indexCount, 1, first, 0, 0);
            first += material.indexCount;
        }

        // 自前の輪郭線（見た目の調整で入れたグループの材質だけ）。本体と同じ頂点を、シェーダーの中で
        // 法線の向きに膨らませて、裏側の面だけ描く。.fx の DrawOwnEdge と同じ作り。
        if (drawEdges && ownLook && r.pipelineOwnEdge != nullptr) {
            bool any = false;
            first = 0;
            for (std::size_t i = 0; i < mesh.materials.size(); ++i) {
                const mdssim::MeshMaterial& material = mesh.materials[i];
                if (ownEdgeOf(i) && material.indexCount != 0 && r.Drawn(i) &&
                    first + material.indexCount <= mesh.indexCount) {
                    if (!any) {
                        SDL_BindGPUGraphicsPipeline(pass, r.pipelineOwnEdge);
                        SDL_BindGPUVertexBuffers(pass, 0, &vertexBinding, 1);
                        SDL_BindGPUIndexBuffer(pass, &indexBinding,
                                               mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT
                                                                   : SDL_GPU_INDEXELEMENTSIZE_16BIT);
                        any = true;
                    }
                    const mdsviewer::LookGroup& group = look.groups[look.GroupOf(static_cast<int>(i))];
                    const Renderer::MaterialTextures& set = r.materialTextures[i];
                    FragmentUniforms uniforms{};
                    for (int c = 0; c < 3; ++c)
                        uniforms.color[c] =
                            std::min(material.ambient[c] + material.diffuse[c] * kLightColor, 1.0f);
                    uniforms.color[3] = material.diffuse[3];
                    uniforms.switches[0] = material.texturePath.empty() ? 0.0f : 1.0f;
                    uniforms.switches[3] = 1.0f;
                    FillLook(uniforms, group);
                    frame.ownEdge[0] = 1.0f;
                    frame.ownEdge[1] = group.value[mdsviewer::kLookEdgeWidth][0];
                    SDL_PushGPUVertexUniformData(cmd, 0, &frame, sizeof frame);
                    SDL_PushGPUFragmentUniformData(cmd, 0, &uniforms, sizeof uniforms);
                    BindImages(r, pass, set, r.throughMask, images[look.GroupOf(static_cast<int>(i))].textures, r.shadowNone);
                    SDL_DrawGPUIndexedPrimitives(pass, material.indexCount, 1, first, 0, 0);
                }
                first += material.indexCount;
            }
            frame.ownEdge[0] = 0.0f;
        }

        // 輪郭線。本体を全部描いたあとに、輪郭線ありの材質だけ描く。
        if (drawEdges && mesh.edgeVertices != nullptr) {
            SDL_BindGPUGraphicsPipeline(pass, r.pipelineEdge);
            const SDL_GPUBufferBinding edgeBinding{r.edgeBuffer, 0};
            SDL_BindGPUVertexBuffers(pass, 0, &edgeBinding, 1);
            SDL_BindGPUIndexBuffer(pass, &indexBinding,
                                   mesh.indexSize == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT
                                                       : SDL_GPU_INDEXELEMENTSIZE_16BIT);
            SDL_PushGPUVertexUniformData(cmd, 0, &view.viewProjection,
                                         sizeof view.viewProjection);
            first = 0;
            for (std::size_t i = 0; i < mesh.materials.size(); ++i) {
                const mdssim::MeshMaterial& material = mesh.materials[i];
                // 自前の輪郭線を描いた材質では、コアの輪郭線は描かない。
                if (material.drawEdge && !ownEdgeOf(i) && material.indexCount != 0 && r.Drawn(i) &&
                    first + material.indexCount <= mesh.indexCount)
                    SDL_DrawGPUIndexedPrimitives(pass, material.indexCount, 1, first, 0, 0);
                first += material.indexCount;
            }
        }
        drawWire();
    }
    SDL_EndGPURenderPass(pass);
}

void DrawGui(Renderer& r, SDL_GPUCommandBuffer* cmd) {
    ImDrawData* data = ImGui::GetDrawData();
    ImGui_ImplSDLGPU3_PrepareDrawData(data, cmd);
    const ImVec4 page = ImGui::ColorConvertU32ToFloat4(mdsui::color::kPage);
    SDL_GPUColorTargetInfo color{};
    color.texture = r.ui;
    color.clear_color = {page.x, page.y, page.z, 1.0f};
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    color.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color, 1, nullptr);
    ImGui_ImplSDLGPU3_RenderDrawData(data, cmd, pass);
    SDL_EndGPURenderPass(pass);
}

// 描いたテクスチャを読み戻して BMP に保存する。
bool SaveScreenshot(Renderer& r, const std::string& path, SDL_GPUTexture* texture, Uint32 width,
                    Uint32 height) {
    const Uint32 bytes = width * height * 4;
    SDL_GPUTransferBufferCreateInfo tb{};
    tb.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    tb.size = bytes;
    SDL_GPUTransferBuffer* download = SDL_CreateGPUTransferBuffer(r.device, &tb);
    if (download == nullptr)
        return Fail("読み戻し用のバッファ");
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(r.device);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureRegion region{};
    region.texture = texture;
    region.w = width;
    region.h = height;
    region.d = 1;
    SDL_GPUTextureTransferInfo destination{};
    destination.transfer_buffer = download;
    SDL_DownloadFromGPUTexture(copy, &region, &destination);
    SDL_EndGPUCopyPass(copy);
    SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
    SDL_WaitForGPUFences(r.device, true, &fence, 1);
    SDL_ReleaseGPUFence(r.device, fence);

    void* pixels = SDL_MapGPUTransferBuffer(r.device, download, false);
    SDL_Surface* surface =
        SDL_CreateSurfaceFrom(static_cast<int>(width), static_cast<int>(height),
                              SDL_PIXELFORMAT_RGBA32, pixels, static_cast<int>(width * 4));
    const bool ok = surface != nullptr && SDL_SaveBMP(surface, path.c_str());
    SDL_DestroySurface(surface);
    SDL_UnmapGPUTransferBuffer(r.device, download);
    SDL_ReleaseGPUTransferBuffer(r.device, download);
    return ok ? true : Fail("画像の保存");
}

// 日本語が出るフォントを、OS ごとの決まった場所から探す。無ければ ImGui の既定のまま。
void LoadJapaneseFont() {
    const char* candidates[] = {
        "C:/Windows/Fonts/YuGothM.ttc",
        "C:/Windows/Fonts/meiryo.ttc",
        "/System/Library/Fonts/ヒラギノ角ゴシック W4.ttc",
        "/System/Library/Fonts/Hiragino Sans GB.ttc",
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
    };
    for (const char* path : candidates) {
        SDL_PathInfo info{};
        if (SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE) {
            ImGui::GetIO().Fonts->AddFontFromFileTTF(path, 18.0f);
            return;
        }
    }
}

// 「追加...」で選ばれたファイル。SDL の窓は結果を別のスレッドから返すことがあるので、
// いったんここに溜めて、毎フレーム取り出す。
struct PickedFiles {
    std::mutex lock;
    std::vector<std::string> paths;
    std::string savePath; // 「保存」で選ばれた書き出し先
    std::string modelPath; // 「モデルを開く」で選ばれたモデル
    std::string fxPath;    // .emd と .fx を書き出す先（モデルか .emd）
    std::string imagePath; // 「質感の画像」で選ばれた画像
    std::string rayFxPath; // ray モードで、値を読み込む材質の .fx
    std::string rayMapPath; // ray モードで選ばれた、材質の画像
    std::string altFxPath;     // AlternativeFull モードで、値を読み込む .fx
    std::string altImagePath;  // AlternativeFull モードで選ばれた画像
    std::string altRootPath;   // AlternativeFull のフォルダ（AlternativeFull.fxsub を選ぶ）
};
void SDLCALL OnModelPicked(void* userdata, const char* const* files, int) {
    auto* picked = static_cast<PickedFiles*>(userdata);
    if (files == nullptr || files[0] == nullptr)
        return; // エラーか、取り消し
    std::lock_guard<std::mutex> guard(picked->lock);
    picked->modelPath = files[0];
}
void SDLCALL OnImagePicked(void* userdata, const char* const* files, int) {
    auto* picked = static_cast<PickedFiles*>(userdata);
    if (files == nullptr || files[0] == nullptr)
        return; // エラーか、取り消し
    std::lock_guard<std::mutex> guard(picked->lock);
    picked->imagePath = files[0];
}
void SDLCALL OnRayMapPicked(void* userdata, const char* const* files, int) {
    auto* picked = static_cast<PickedFiles*>(userdata);
    if (files == nullptr || files[0] == nullptr)
        return; // エラーか、取り消し
    std::lock_guard<std::mutex> guard(picked->lock);
    picked->rayMapPath = files[0];
}
void SDLCALL OnAltFxPicked(void* userdata, const char* const* files, int) {
    auto* picked = static_cast<PickedFiles*>(userdata);
    if (files == nullptr || files[0] == nullptr)
        return; // エラーか、取り消し
    std::lock_guard<std::mutex> guard(picked->lock);
    picked->altFxPath = files[0];
}
void SDLCALL OnAltImagePicked(void* userdata, const char* const* files, int) {
    auto* picked = static_cast<PickedFiles*>(userdata);
    if (files == nullptr || files[0] == nullptr)
        return; // エラーか、取り消し
    std::lock_guard<std::mutex> guard(picked->lock);
    picked->altImagePath = files[0];
}
void SDLCALL OnAltRootPicked(void* userdata, const char* const* files, int) {
    auto* picked = static_cast<PickedFiles*>(userdata);
    if (files == nullptr || files[0] == nullptr)
        return; // エラーか、取り消し
    std::lock_guard<std::mutex> guard(picked->lock);
    picked->altRootPath = files[0];
}
void SDLCALL OnRayFxPicked(void* userdata, const char* const* files, int) {
    auto* picked = static_cast<PickedFiles*>(userdata);
    if (files == nullptr || files[0] == nullptr)
        return; // エラーか、取り消し
    std::lock_guard<std::mutex> guard(picked->lock);
    picked->rayFxPath = files[0];
}
void SDLCALL OnFxPicked(void* userdata, const char* const* files, int) {
    auto* picked = static_cast<PickedFiles*>(userdata);
    if (files == nullptr || files[0] == nullptr)
        return; // エラーか、取り消し
    std::lock_guard<std::mutex> guard(picked->lock);
    picked->fxPath = files[0];
}
void SDLCALL OnSavePicked(void* userdata, const char* const* files, int) {
    auto* picked = static_cast<PickedFiles*>(userdata);
    if (files == nullptr || files[0] == nullptr)
        return; // エラーか、取り消し
    std::lock_guard<std::mutex> guard(picked->lock);
    picked->savePath = files[0];
}
void SDLCALL OnFilesPicked(void* userdata, const char* const* files, int) {
    auto* picked = static_cast<PickedFiles*>(userdata);
    if (files == nullptr)
        return; // エラー。何もしない
    std::lock_guard<std::mutex> guard(picked->lock);
    for (; *files != nullptr; ++files)
        picked->paths.emplace_back(*files);
}

// 記録（SDL_Log）を、ふだんの出力に加えてファイルにも書く。アプリとして起動したときは
// コンソールが無いので、ここが唯一の手がかりになる。置き場所は設定のフォルダの
// viewer_sdl_log.txt（起動のたびに作り直す）。環境変数 MDS_VIEWER_LOG で別の場所にできる。
struct LogFile {
    SDL_LogOutputFunction previous = nullptr;
    void* previousData = nullptr;
    SDL_IOStream* file = nullptr;
    std::string path;
    std::mutex lock; // SDL_Log はどのスレッドからも呼ばれうる
};
LogFile g_log;
// ファイルへ 1 行書く。ファイルを先に書く（標準エラーへの出力が詰まっても、ファイルには残る）。
#if defined(_WIN32)
// 記録のファイルの「ファイルの番号」（ボリュームとファイルの番号）。開いたときと同じかを見る。
std::uint64_t g_logFileId = 0;
std::uint64_t FileIdOf(SDL_IOStream* stream, std::string* nowPath) {
    HANDLE handle = static_cast<HANDLE>(SDL_GetPointerProperty(
        SDL_GetIOProperties(stream), SDL_PROP_IOSTREAM_WINDOWS_HANDLE_POINTER, nullptr));
    BY_HANDLE_FILE_INFORMATION info{};
    if (handle == nullptr || !GetFileInformationByHandle(handle, &info)) {
        if (nowPath != nullptr)
            *nowPath = "(not a file: error " + std::to_string(GetLastError()) + ")";
        return 0;
    }
    if (nowPath != nullptr) {
        wchar_t wide[1024] = {};
        char utf8[3072] = {};
        if (GetFinalPathNameByHandleW(handle, wide, 1024, 0) > 0)
            WideCharToMultiByte(CP_UTF8, 0, wide, -1, utf8, sizeof utf8, nullptr, nullptr);
        *nowPath = utf8;
    }
    return (static_cast<std::uint64_t>(info.dwVolumeSerialNumber) << 48) ^
           (static_cast<std::uint64_t>(info.nFileIndexHigh) << 32) ^ info.nFileIndexLow;
}
#endif

void WriteLogLine(const char* message) {
    std::lock_guard<std::mutex> guard(g_log.lock);
    if (g_log.file == nullptr)
        return;
    const double seconds = static_cast<double>(SDL_GetTicks()) / 1000.0;
    std::string reason;
#if defined(_WIN32)
    // ほかの処理がこのファイルの取っ手を閉じ、同じ番号が別のファイルに使い回されると、
    // 書き込みは「成功」しても別のファイルに入る。書く前に、まだ同じファイルかを確かめる。
    if (g_logFileId != 0 && FileIdOf(g_log.file, nullptr) != g_logFileId) {
        std::string nowPath;
        FileIdOf(g_log.file, &nowPath);
        reason = "the log's handle now refers to " + nowPath;
    }
#endif
    if (reason.empty() && SDL_IOprintf(g_log.file, "%8.3f %s\n", seconds, message) != 0 &&
        SDL_FlushIO(g_log.file))
        return;
    // 書けなかった: ファイルを開き直して、何が起きたかと一緒に書き直す。
    const bool takenOver = !reason.empty();
    if (reason.empty())
        reason = SDL_GetError();
    // 取っ手がほかのファイルに使い回されているときは、閉じない（閉じると、そのファイルを持つ
    // 処理のほうが壊れる）。入れ物はそのまま手放す。
    if (!takenOver)
        SDL_CloseIO(g_log.file);
    g_log.file = SDL_IOFromFile(g_log.path.c_str(), "a");
#if defined(_WIN32)
    g_logFileId = g_log.file != nullptr ? FileIdOf(g_log.file, nullptr) : 0;
#endif
    if (g_log.file != nullptr) {
        SDL_IOprintf(g_log.file, "%8.3f log: could not write (%s); reopened the log\n", seconds,
                     reason.c_str());
        SDL_IOprintf(g_log.file, "%8.3f %s\n", seconds, message);
        SDL_FlushIO(g_log.file);
    }
}
void SDLCALL WriteLog(void*, int category, SDL_LogPriority priority, const char* message) {
    WriteLogLine(message);
    if (g_log.previous != nullptr)
        g_log.previous(g_log.previousData, category, priority, message);
}
// 設定のフォルダ（Windows は %APPDATA%\MMDSetupStudioViewer\、Mac は ~/Library/Application Support/MMDSetupStudioViewer/）。
// 前の名前（MikuDanceViewer）のフォルダに設定があり、新しいフォルダにまだ何も無ければ、最初の 1 回だけファイルを写す。
// 前のフォルダは作らない（無ければ何もしない）。最後は区切り文字で終わる。取れなければ空。
const char kPrefFolderName[] = "MMDSetupStudioViewer";
const char kOldPrefFolderName[] = "MikuDanceViewer";
SDL_EnumerationResult SDLCALL CountEntry(void* userdata, const char*, const char*) {
    ++*static_cast<int*>(userdata);
    return SDL_ENUM_CONTINUE;
}
struct PrefCopy {
    std::string from, to;
};
SDL_EnumerationResult SDLCALL CopyPrefFile(void* userdata, const char*, const char* fname) {
    const PrefCopy& c = *static_cast<const PrefCopy*>(userdata);
    SDL_PathInfo info{};
    const std::string src = c.from + fname;
    if (SDL_GetPathInfo(src.c_str(), &info) && info.type == SDL_PATHTYPE_FILE)
        SDL_CopyFile(src.c_str(), (c.to + fname).c_str());
    return SDL_ENUM_CONTINUE;
}
const std::string& PrefFolder() {
    static std::string folder;
    static bool done = false;
    if (done)
        return folder;
    done = true;
    char* made = SDL_GetPrefPath("", kPrefFolderName);
    if (made == nullptr)
        return folder;
    folder = made;
    SDL_free(made);
    const std::size_t nameLen = sizeof(kPrefFolderName) - 1;
    if (folder.size() <= nameLen + 1)
        return folder;
    const char sep = folder.back();
    const std::string old = folder.substr(0, folder.size() - nameLen - 1) + kOldPrefFolderName + sep;
    int entries = 0;
    SDL_EnumerateDirectory(folder.c_str(), CountEntry, &entries);
    SDL_PathInfo info{};
    if (entries == 0 && SDL_GetPathInfo(old.c_str(), &info) && info.type == SDL_PATHTYPE_DIRECTORY) {
        PrefCopy copy{old, folder};
        SDL_EnumerateDirectory(old.c_str(), CopyPrefFile, &copy);
    }
    return folder;
}
void OpenLogFile() {
    std::string path;
    if (const char* chosen = SDL_getenv("MDS_VIEWER_LOG"))
        path = chosen;
    else if (!PrefFolder().empty())
        path = PrefFolder() + "viewer_sdl_log.txt";
    if (path.empty() || (g_log.file = SDL_IOFromFile(path.c_str(), "w")) == nullptr)
        return;
    g_log.path = path;
#if defined(_WIN32)
    g_logFileId = FileIdOf(g_log.file, nullptr);
#endif
    SDL_GetLogOutputFunction(&g_log.previous, &g_log.previousData);
    SDL_SetLogOutputFunction(WriteLog, nullptr);
}

struct Options {
    std::string model, motion, screenshot;
    int frames = 60;
    int quitAfter = 0; // 0 でなければ、窓に N 回映したら終わる（動作確認用）
    // 以下は本家の絵と突き合わせるためのもの。
    int width = 0, height = 0; // 0 なら既定（1400x860 に画面の倍率を掛ける）
    bool showUi = true;
    std::string dockFile; // 配置の保存先（空なら既定の場所）
    std::string vmdListFile; // VMD の一覧の保存先（空なら既定の場所）
    std::string paletteFile; // 配色の保存先（空なら既定の場所。Win32 版と同じ palette.txt）
    std::string palette;     // 確認用: この配色で始める（palette.txt より先。key の名前）
    std::string settingsDir; // 確認用: 配色・自作の配色・UI の設定のファイルを置くフォルダ
    bool openPreferences = false; // 確認用: プリファレンスを開いて始める
    int preferencesPage = 0;      // そのときの項目（0 = テーマ、1 = 大きさ・文字）
    int selectBone = -1;     // 確認用: 始めからこの番号のボーンを選んでおく
    bool watch = false;   // モデルのファイルを見張って、書き換わったら読み直す
    int testReloads = 0;  // 確認用: 起動後にこの回数だけ読み直してから描く
    int watchIntervalMs = mdsviewer::FileWatch::kDefaultIntervalMs;
    // 確認用: 1 フレームに 1 つずつ再生するマウスの操作（x, y は画素、down は左ボタン）。
    // "t:文字" は文字の入力、"k:enter" は Enter キー（マウスは前の位置のまま）。
    struct MouseStep {
        float x, y;
        bool down;
        std::string text; // 空でなければ、この文字を打つ
        bool enter = false;
        int ctrlKey = 0; // 0 でなければ、Ctrl を押しながらこのキー（'z'・'y'）
        bool middle = false; // down が中ボタンのこと（"m:x,y,down"）
        bool right = false;  // down が右ボタンのこと（"r:x,y,down"）
        bool lightKey = false; // L を押したまま（"l:x,y,down"。照明を回す操作）
        float wheel = 0.0f;  // ホイールの段数（"w:x,y,段数"）
    };
    std::vector<MouseStep> mouseScript;
    bool edges = true;
    // ray モード（確認用）: ray-mmd のフォルダ、その Skybox の中のフォルダの名前、材質の値。
    std::string rayRoot, raySky = "Helipad GoldenHour";
    // Blender のアドオンの設定で決めた、ray-mmd と AlternativeFull のフォルダ（環境変数で受け取る）。
    // 空でなければ、モデルごとに覚えている場所より、こちらを使う。
    std::string rayRootSetting, altRootSetting;
    float raySurface[4] = {0.0f, 0.0f, 0.5f, 0.0f}; // なめらかさ、金属、反射、種類
    float rayCustom[4] = {0.0f, 0.0f, 0.0f, 0.0f};  // 値 A、値 B の rgb
    float rayEmissive[4] = {0.0f, 0.0f, 0.0f, 1.0f}; // 光る色、強さ
    float rayAlbedo[3] = {1.0f, 1.0f, 1.0f};
    float rayExposure = 2.0f;
    bool rayMaterialGiven = false; // --ray-material があれば、全部の材質にその値
    bool groundGrid = true; // --no-ground-grid で切る（本家との絵の比較用）
    bool iconSheet = false; // 確認用: 全部のアイコンをバーに並べる
    bool shading = false;   // 確認用: 「シェーディング」の画面で始める
    bool hasLight = false;  // 確認用: 始めの照明（横・高さの角度）
    float lightStart[2] = {0.0f, 0.0f};
    std::string exportFx;   // 確認用: 始まったら、このパスの隣へ .emd と .fx を書き出す
    std::vector<int> hideMaterials; // 確認用: 始めから隠しておく材質の番号
    std::string exportAlt;  // 確認用: 始まったら、このパスの隣の alt フォルダへ、AlternativeFull の .fx を書き出す
    std::string exportRay;  // 確認用: 始まったら、このパスの隣の ray フォルダへ、ray-mmd 用の材質を書き出す
    std::string exportRayPmm; // 確認用: 始まったら、このパスのモデルとして、ray 用の材質と MMD の場面（.pmm・.emm）を書く
    // 確認用: 始めのカメラ（距離、上への平行移動、横回し・縦回しの角度（度））。顔に寄って撮るときに使う。
    bool hasCamera = false;
    float cameraStart[4] = {45.0f, 0.0f, 0.0f, 0.0f};
    bool groundShadow = true;
    bool wire = false; // --wire: 始めからワイヤーフレームを出す
    float fov = 30.0f; // --fov 度: 始めの視野角
    std::string weightBone; // --weight-bone 名前か番号: 始めからウェイト表示で、そのボーンを選んでおく
    bool hasSelfShadow = false; // 確認用: セルフシャドウのモードと影範囲
    float selfShadow[2] = {0.0f, 8875.0f};
    int maxSamples = 8; // マルチサンプルの上限（1 で切る）
    float background[3] = {0.0f, 0.0f, 0.0f}; // Win32 版のビューアと同じ黒
    bool hasModelView = false;
    float modelView[16] = {};
};

// "a,b,c" を count 個の数に読む。
bool ParseNumbers(const char* text, float* out, int count) {
    for (int i = 0; i < count; ++i) {
        char* end = nullptr;
        out[i] = std::strtof(text, &end);
        if (end == text)
            return false;
        text = end;
        while (*text == ',' || *text == ' ' || *text == 'x')
            ++text;
    }
    return true;
}

bool ParseOptions(int argc, char** argv, Options& o) {
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--screenshot" && i + 1 < argc)
            o.screenshot = argv[++i];
        else if (a == "--frames" && i + 1 < argc)
            o.frames = std::atoi(argv[++i]);
        else if (a == "--quit-after" && i + 1 < argc)
            o.quitAfter = std::atoi(argv[++i]);
        else if (a == "--no-ui")
            o.showUi = false;
        else if (a == "--dock-file" && i + 1 < argc)
            o.dockFile = argv[++i];
        else if (a == "--watch")
            o.watch = true;
        else if (a == "--select-bone" && i + 1 < argc)
            o.selectBone = std::atoi(argv[++i]);
        else if (a == "--vmd-list-file" && i + 1 < argc)
            o.vmdListFile = argv[++i];
        else if (a == "--palette-file" && i + 1 < argc)
            o.paletteFile = argv[++i];
        else if (a == "--palette" && i + 1 < argc)
            o.palette = argv[++i];
        else if (a == "--settings-dir" && i + 1 < argc)
            o.settingsDir = argv[++i];
        else if (a == "--preferences" && i + 1 < argc) {
            o.openPreferences = true;
            o.preferencesPage = std::atoi(argv[++i]);
        }
        else if (a == "--test-reload" && i + 1 < argc)
            o.testReloads = std::atoi(argv[++i]);
        else if (a == "--mouse-script" && i + 1 < argc) {
            // "x,y,down;x,y,down;…" の形
            const char* text = argv[++i];
            while (*text != 0) {
                if ((text[0] == 'm' || text[0] == 'w' || text[0] == 'l' || text[0] == 'r') && text[1] == ':') {
                    float step[3];
                    if (!ParseNumbers(text + 2, step, 3))
                        return false;
                    Options::MouseStep special{step[0], step[1], false, std::string(), false, 0};
                    if (text[0] == 'l') {
                        special.lightKey = true;
                        special.down = step[2] != 0.0f;
                    } else if (text[0] == 'm') {
                        special.middle = true;
                        special.down = step[2] != 0.0f;
                    } else if (text[0] == 'r') {
                        special.right = true;
                        special.down = step[2] != 0.0f;
                    } else {
                        special.wheel = step[2];
                    }
                    o.mouseScript.push_back(special);
                    while (*text != 0 && *text != ';')
                        ++text;
                    if (*text == ';')
                        ++text;
                    continue;
                }
                if ((text[0] == 't' || text[0] == 'k') && text[1] == ':') {
                    const char* end = text + 2;
                    while (*end != 0 && *end != ';')
                        ++end;
                    Options::MouseStep typed{};
                    if (!o.mouseScript.empty())
                        typed = o.mouseScript.back();
                    typed.text = text[0] == 't' ? std::string(text + 2, end) : std::string();
                    const std::string key(text + 2, end);
                    typed.ctrlKey = text[0] != 'k' ? 0 : (key == "undo" ? 'z' : (key == "redo" ? 'y' : (key == "copy" ? 'c' : (key == "paste" ? 'v' : 0))));
                    typed.enter = text[0] == 'k' && typed.ctrlKey == 0;
                    o.mouseScript.push_back(typed);
                    text = *end == ';' ? end + 1 : end;
                    continue;
                }
                float step[3];
                if (!ParseNumbers(text, step, 3))
                    return false;
                o.mouseScript.push_back({step[0], step[1], step[2] != 0.0f, std::string(), false, 0});
                while (*text != 0 && *text != ';')
                    ++text;
                if (*text == ';')
                    ++text;
            }
        }
        else if (a == "--no-edge")
            o.edges = false;
        else if (a == "--wire")
            o.wire = true;
        else if (a == "--fov" && i + 1 < argc) {
            if (!ParseNumbers(argv[++i], &o.fov, 1))
                return false;
        }
        else if (a == "--weight-bone" && i + 1 < argc)
            o.weightBone = argv[++i];
        else if (a == "--icon-sheet")
            o.iconSheet = true;
        else if (a == "--shading")
            o.shading = true;
        else if (a == "--light" && i + 1 < argc) {
            if (!ParseNumbers(argv[++i], o.lightStart, 2))
                return false;
            o.hasLight = true;
        }
        else if (a == "--ray-root" && i + 1 < argc)
            o.rayRoot = argv[++i];
        else if (a == "--ray-sky" && i + 1 < argc)
            o.raySky = argv[++i];
        else if (a == "--ray-material" && i + 1 < argc) {
            if (!ParseNumbers(argv[++i], o.raySurface, 4))
                return false;
            o.rayMaterialGiven = true;
        }
        else if (a == "--ray-custom" && i + 1 < argc) {
            if (!ParseNumbers(argv[++i], o.rayCustom, 4))
                return false;
        }
        else if (a == "--ray-emissive" && i + 1 < argc) {
            if (!ParseNumbers(argv[++i], o.rayEmissive, 4))
                return false;
        }
        else if (a == "--ray-albedo" && i + 1 < argc) {
            if (!ParseNumbers(argv[++i], o.rayAlbedo, 3))
                return false;
        }
        else if (a == "--ray-exposure" && i + 1 < argc) {
            if (!ParseNumbers(argv[++i], &o.rayExposure, 1))
                return false;
        }
        else if (a == "--self-shadow" && i + 1 < argc) { // モード,影範囲
            if (!ParseNumbers(argv[++i], o.selfShadow, 2))
                return false;
            o.hasSelfShadow = true;
        }
        else if (a == "--export-fx" && i + 1 < argc)
            o.exportFx = argv[++i];
        else if (a == "--hide-materials" && i + 1 < argc) {
            for (const char* text = argv[++i]; *text != 0;) {
                char* end = nullptr;
                const long value = std::strtol(text, &end, 10);
                if (end == text)
                    return false;
                o.hideMaterials.push_back(static_cast<int>(value));
                text = *end == ',' ? end + 1 : end;
            }
        }
        else if (a == "--export-alt" && i + 1 < argc)
            o.exportAlt = argv[++i];
        else if (a == "--export-ray" && i + 1 < argc)
            o.exportRay = argv[++i];
        else if (a == "--export-ray-pmm" && i + 1 < argc)
            o.exportRayPmm = argv[++i];
        else if (a == "--camera" && i + 1 < argc) {
            if (!ParseNumbers(argv[++i], o.cameraStart, 4))
                return false;
            o.hasCamera = true;
        }
        else if (a == "--no-ground-grid")
            o.groundGrid = false;
        else if (a == "--no-ground-shadow")
            o.groundShadow = false;
        else if (a == "--samples" && i + 1 < argc)
            o.maxSamples = std::atoi(argv[++i]);
        else if (a == "--size" && i + 1 < argc) {
            float size[2];
            if (!ParseNumbers(argv[++i], size, 2))
                return false;
            o.width = static_cast<int>(size[0]);
            o.height = static_cast<int>(size[1]);
        } else if (a == "--background" && i + 1 < argc) {
            if (!ParseNumbers(argv[++i], o.background, 3))
                return false;
        } else if (a == "--modelview" && i + 1 < argc) {
            if (!ParseNumbers(argv[++i], o.modelView, 16))
                return false;
            o.hasModelView = true;
        }
        else if (o.model.empty())
            o.model = a;
        else if (o.motion.empty())
            o.motion = a;
        else
            return false;
    }
    // モデルの指定が無ければ、Blender のアドオンが渡す環境変数から取る（Win32 版と同じ名前）。
    // このときは見張りも入れる。
    if (o.model.empty()) {
        if (const char* pmx = SDL_getenv("MIKUDANCESTUDIO_LIVE_PMX")) {
            o.model = pmx;
            o.watch = true;
            if (const char* vmd = SDL_getenv("MIKUDANCESTUDIO_LIVE_VMD"))
                o.motion = vmd;
        }
    }
    if (const char* interval = SDL_getenv("MIKUDANCESTUDIO_LIVE_INTERVAL_MS"))
        o.watchIntervalMs = std::atoi(interval);
    if (const char* ray = SDL_getenv("MIKUDANCESTUDIO_RAY_ROOT"))
        o.rayRootSetting = ray;
    if (const char* alt = SDL_getenv("MIKUDANCESTUDIO_ALT_ROOT"))
        o.altRootSetting = alt;
    return true; // モデルの指定が無ければ、起動してから選んでもらう
}

// 配色の一覧（上のバーの「配色」ボタンの下に開く）。各行は 5 色の見本（地・カード・バー・差し色・
// 文字）と名前。いまの配色は太字にして、名前の後ろに「　✓」。自作の配色も並ぶ。最後の行は
// 「プリファレンス...」。選んだ配色の番号を返す（プリファレンスは kOpenPreferences、選ばなければ -1）。
constexpr int kOpenPreferences = -2;
int PaletteMenu(const char* id, ImVec2 position, const mdsviewer::ThemeStore& themes, int current) {
    ImGui::SetNextWindowPos(position, ImGuiCond_Appearing);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(mdsui::Sc(6.0f), mdsui::Sc(6.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, mdsui::Sc(2.0f)));
    ImGui::PushStyleColor(ImGuiCol_Text, mdsui::color::kInk); // バーの上の文字の色を引き継がない
    int picked = -1;
    if (ImGui::BeginPopup(id)) {
        const float chip = mdsui::Sc(12.0f), gap = std::max(1.0f, mdsui::Sc(2.0f));
        const float rowHeight = mdsui::Sc(26.0f);
        float width = 0.0f; // いちばん長い名前に合わせる（太字で測る）
        for (int i = 0; i < themes.Count(); ++i) {
            if (mdsui::TitleFont() != nullptr)
                ImGui::PushFont(mdsui::TitleFont());
            char label[192];
            SDL_snprintf(label, sizeof label, "%s　✓", themes.At(i).name.c_str());
            width = std::max(width, ImGui::CalcTextSize(label).x);
            if (mdsui::TitleFont() != nullptr)
                ImGui::PopFont();
        }
        width += mdsui::Sc(8.0f) + 5.0f * chip + 4.0f * gap + mdsui::Sc(10.0f) + mdsui::Sc(12.0f);
        const char* prefsLabel = "プリファレンス...（色を 1 つずつ・大きさ）";
        width = std::max(width, ImGui::CalcTextSize(prefsLabel).x + mdsui::Sc(20.0f));
        const auto row = [&](const char* rowId) {
            const ImVec2 origin = ImGui::GetCursorScreenPos();
            const bool clicked = ImGui::InvisibleButton(rowId, ImVec2(width, rowHeight));
            if (ImGui::IsItemHovered())
                ImGui::GetWindowDrawList()->AddRectFilled(
                    origin, ImVec2(origin.x + width, origin.y + rowHeight),
                    mdsui::Contrast(mdsui::color::kCard, 0.08f), mdsui::Sc(mdsui::kWellRadius));
            return std::make_pair(clicked, origin);
        };
        for (int i = 0; i < themes.Count(); ++i) {
            const mdsviewer::palette::Colors& p = themes.At(i).colors;
            const bool isCurrent = i == current;
            ImGui::PushID(i);
            const auto [clicked, origin] = row("##row");
            if (clicked)
                picked = i;
            ImDrawList* list = ImGui::GetWindowDrawList();
            const ImU32 colors[5] = {p.page, p.card, p.bar, p.accent, p.ink};
            float x = origin.x + mdsui::Sc(8.0f);
            const float y = origin.y + (rowHeight - chip) * 0.5f;
            for (const ImU32 c : colors) {
                list->AddRectFilled(ImVec2(x, y), ImVec2(x + chip, y + chip), c);
                // メニューの地と同じ色の見本も形が分かるよう、細い縁を付ける。
                list->AddRect(ImVec2(x, y), ImVec2(x + chip, y + chip),
                              mdsui::Contrast(mdsui::color::kCard, 0.15f), 0.0f, 0, 1.0f);
                x += chip + gap;
            }
            char label[192];
            SDL_snprintf(label, sizeof label, isCurrent ? "%s　✓" : "%s", themes.At(i).name.c_str());
            if (isCurrent && mdsui::TitleFont() != nullptr)
                ImGui::PushFont(mdsui::TitleFont());
            const ImVec2 text = ImGui::CalcTextSize(label);
            list->AddText(ImVec2(x - gap + mdsui::Sc(10.0f), origin.y + (rowHeight - text.y) * 0.5f),
                          mdsui::color::kInk, label);
            if (isCurrent && mdsui::TitleFont() != nullptr)
                ImGui::PopFont();
            ImGui::PopID();
        }
        // 区切りの線と「プリファレンス...」。
        const ImVec2 at = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(width, mdsui::Sc(5.0f)));
        ImGui::GetWindowDrawList()->AddLine(ImVec2(at.x + mdsui::Sc(6.0f), at.y + mdsui::Sc(2.0f)),
                                            ImVec2(at.x + width - mdsui::Sc(6.0f), at.y + mdsui::Sc(2.0f)),
                                            mdsui::Contrast(mdsui::color::kCard, 0.15f), 1.0f);
        const auto [prefs, origin] = row("##preferences");
        if (prefs)
            picked = kOpenPreferences;
        const ImVec2 text = ImGui::CalcTextSize(prefsLabel);
        ImGui::GetWindowDrawList()->AddText(ImVec2(origin.x + mdsui::Sc(8.0f), origin.y + (rowHeight - text.y) * 0.5f),
                                            mdsui::color::kInk, prefsLabel);
        if (picked != -1)
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
    return picked;
}

// 窓の題名: 「モデルのファイル名 - MMD Setup Studio Viewer」。
std::string WindowTitle(const std::string& model) {
    const std::string name = mdsviewer::VmdList::BaseName(model);
    return name.empty() ? std::string("MMD Setup Studio Viewer") : name + " - MMD Setup Studio Viewer";
}

// 起動時にモデルの指定が無いとき、OS のファイルを選ぶ窓でモデルを選んでもらう。
// 選ばれなければ空を返す。窓が出る前なので、選び終わるまでここでイベントを回す。
std::string PickModelAtStart() {
    struct Picked {
        std::mutex lock;
        bool done = false;
        std::string path;
    } picked;
    static const SDL_DialogFileFilter filters[] = {{"MMD model (*.pmx, *.pmd)", "pmx;pmd"},
                                                   {"All files", "*"}};
    SDL_ShowOpenFileDialog(
        [](void* data, const char* const* files, int) {
            auto* p = static_cast<Picked*>(data);
            std::lock_guard<std::mutex> guard(p->lock);
            if (files != nullptr && files[0] != nullptr)
                p->path = files[0];
            p->done = true;
        },
        &picked, nullptr, filters, 2, nullptr, false);
    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event))
            if (event.type == SDL_EVENT_QUIT)
                return {};
        {
            std::lock_guard<std::mutex> guard(picked.lock);
            if (picked.done)
                return picked.path;
        }
        SDL_Delay(15);
    }
}

} // namespace

int main(int argc, char** argv) {
    Options options;
    // 確認用: 環境変数 MDS_VIEWER_TEST_ARGS に、追加の引数を「|」区切りで書ける。
    // Blender のアドオンは引数なしでビューアを起動するので、そこから起動されたときにも
    // --mouse-script などを渡せるようにするためのもの（ふだんは使わない）。
    std::vector<std::string> extraArgs;
    std::vector<char*> allArgs(argv, argv + argc);
    if (const char* extra = SDL_getenv("MDS_VIEWER_TEST_ARGS")) {
        std::string text(extra);
        std::size_t start = 0;
        while (start <= text.size()) {
            std::size_t end = text.find('|', start);
            if (end == std::string::npos)
                end = text.size();
            if (end > start)
                extraArgs.push_back(text.substr(start, end - start));
            start = end + 1;
        }
        for (std::string& arg : extraArgs)
            allArgs.push_back(arg.data());
    }
    if (!ParseOptions(static_cast<int>(allArgs.size()), allArgs.data(), options)) {
        std::fprintf(stderr, "usage: mds_viewer_min [model.pmx] [motion.vmd]   (no model: MIKUDANCESTUDIO_LIVE_PMX)\n"
                             "       "
                             "[--screenshot out.bmp] [--frames N] [--quit-after N]\n"
                             "       [--size WxH] [--no-ui] [--watch] [--dock-file path] [--mouse-script x,y,down;...] [--no-edge] [--no-ground-shadow] [--samples N] [--background r,g,b] "
                             "[--modelview m00,m01,...,m33]\n");
        return 64;
    }

    // Windows: 窓のアイコンは、実行ファイルに入れたアイコン（番号 100。app/MMDSetupStudioViewer.rc）。
    // 入っていない実行ファイル（確かめる用）では、SDL の既定のまま。
    SDL_SetHint(SDL_HINT_WINDOWS_INTRESOURCE_ICON, "100");
    SDL_SetHint(SDL_HINT_WINDOWS_INTRESOURCE_ICON_SMALL, "100");
    if (options.model.empty()) {
        // アプリとして（引数なしで）起動された: モデルを選んでもらう。選ばなければ終わる。
        if (!SDL_Init(SDL_INIT_VIDEO))
            return Fail("SDL_Init"), 1;
        options.model = PickModelAtStart();
        if (options.model.empty())
            return 0;
    }

    // 見張りは、読む直前のファイルの状態を「読み込み済み」として覚えさせてから使う。
    mdsviewer::FileWatch watch(options.model, options.watchIntervalMs);
    watch.Acknowledge();
    std::unique_ptr<mdssim::SimSession> session = mdssim::SimSession::Create();
    if (session == nullptr || !session->LoadModel(options.model)) {
        std::fprintf(stderr, "model load failed: %s\n", options.model.c_str());
        // 窓が無いとき（アプリとして起動したとき）でも分かるように、知らせの窓を出す。
        const std::string text = "モデルを読めませんでした。\n" + options.model;
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MMD Setup Studio Viewer", text.c_str(), nullptr);
        return 3;
    }
    if (!options.motion.empty() && !session->LoadMotion(options.motion))
        std::fprintf(stderr, "motion load returned 0: %s\n", options.motion.c_str());

    if (!SDL_Init(SDL_INIT_VIDEO))
        return Fail("SDL_Init"), 1;
    OpenLogFile();
#if defined(_WIN32)
    SDL_Log("process: %lu", static_cast<unsigned long>(GetCurrentProcessId()));
#else
    SDL_Log("process: %ld", static_cast<long>(getpid()));
#endif
    SDL_Log("model: %s%s", options.model.c_str(), options.watch ? "  (watching for changes)" : "");
    // 窓を出さずに 1 枚保存して終わるのは、--screenshot だけのとき。
    // --quit-after と一緒のときは窓を出し、終わるときに保存する。
    const bool capture = !options.screenshot.empty() && options.quitAfter <= 0;
    Renderer r;
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (capture)
        flags |= SDL_WINDOW_HIDDEN;
    float displayScale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    if (!(displayScale > 0.0f))
        displayScale = 1.0f;
    if (options.width <= 0 || options.height <= 0) {
        options.width = static_cast<int>(1400 * displayScale);
        options.height = static_cast<int>(860 * displayScale);
    }
    r.window = SDL_CreateWindow(WindowTitle(options.model).c_str(), options.width, options.height, flags);
    if (r.window == nullptr)
        return Fail("SDL_CreateWindow"), 1;
    r.device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL, false,
                                   nullptr);
    if (r.device == nullptr || !SDL_ClaimWindowForGPUDevice(r.device, r.window))
        return Fail("GPU デバイス"), 1;
    SDL_Log("GPU driver: %s, device: %s", SDL_GetGPUDeviceDriver(r.device),
            SDL_GetStringProperty(SDL_GetGPUDeviceProperties(r.device), SDL_PROP_GPU_DEVICE_NAME_STRING,
                                  "?"));
    // 地面の影がステンシルを使うので、ステンシルつきの奥行き形式を選ぶ。
    r.depthFormat = SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT;
    if (!SDL_GPUTextureSupportsFormat(r.device, r.depthFormat, SDL_GPU_TEXTURETYPE_2D,
                                      SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET))
        r.depthFormat = SDL_GPU_TEXTUREFORMAT_D32_FLOAT_S8_UINT;
    // 本家と同じく 8 → 4 → 2 の順で、色と奥行きの両方が使える段数を選ぶ。
    for (const SDL_GPUSampleCount count :
         {SDL_GPU_SAMPLECOUNT_8, SDL_GPU_SAMPLECOUNT_4, SDL_GPU_SAMPLECOUNT_2}) {
        const int number = 1 << static_cast<int>(count);
        if (number <= options.maxSamples &&
            SDL_GPUTextureSupportsSampleCount(r.device, kColorFormat, count) &&
            SDL_GPUTextureSupportsSampleCount(r.device, r.depthFormat, count)) {
            r.samples = count;
            break;
        }
    }
    SDL_Log("multisample: x%d", 1 << static_cast<int>(r.samples));
    SDL_SetGPUSwapchainParameters(r.device, r.window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR,
                                  SDL_GPU_PRESENTMODE_VSYNC);

    mdssim::MeshView mesh = session->Mesh();
    // GPU デバイスより先に片付ける必要があるので、寿命を自分で決める。
    auto textureCache = std::make_unique<mdsviewer::TextureCache>(r.device);
    mdsviewer::TextureCache& textures = *textureCache;
    if (!CreateModelResources(r, mesh, textures))
        return 1;
    for (const std::string& failure : textures.Failures())
        SDL_Log("texture: %s", failure.c_str());

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_DockingEnable;
    io.IniFilename = nullptr; // 最小の窓では配置を保存しない
    mdsui::Setup(displayScale);
    // 見た目の設定: 選んだ配色（palette.txt に key を 1 語。Win32 版と共有）、自作の配色
    // （themes_sdl.txt）、大きさ・文字など（ui_settings.txt）。どれも設定のフォルダに置く。
    std::string settingsFolder = options.settingsDir;
    if (!settingsFolder.empty() && settingsFolder.back() != '/' && settingsFolder.back() != '\\')
        settingsFolder += '/';
    if (settingsFolder.empty())
        settingsFolder = PrefFolder();
    std::string paletteFile = options.paletteFile;
    if (paletteFile.empty() && !settingsFolder.empty())
        paletteFile = settingsFolder + "palette.txt";
    const std::string themesFile = settingsFolder.empty() ? std::string() : settingsFolder + "themes_sdl.txt";
    const std::string selfShadowFile = settingsFolder.empty() ? std::string() : settingsFolder + "self_shadow_sdl.txt";
    const std::string uiSettingsFile = settingsFolder.empty() ? std::string() : settingsFolder + "ui_settings.txt";
    const auto loadText = [](const std::string& path) {
        std::string text;
        std::size_t size = 0;
        if (void* data = path.empty() ? nullptr : SDL_LoadFile(path.c_str(), &size)) {
            text.assign(static_cast<const char*>(data), size);
            SDL_free(data);
        }
        return text;
    };
    const auto saveText = [](const std::string& path, const std::string& text) {
        if (!path.empty() && !SDL_SaveFile(path.c_str(), text.data(), text.size()))
            SDL_Log("settings: could not save %s", path.c_str());
    };
    mdsviewer::ThemeStore themes;
    themes.ParseUser(loadText(themesFile));
    int currentTheme =
        themes.IndexOf(!options.palette.empty() ? options.palette : mdsviewer::palette::LoadKey(paletteFile));
    if (currentTheme < 0)
        currentTheme = 0;
    mdsui::UseColors(themes.At(currentTheme).colors);
    mdsviewer::UiSettings uiSettings = mdsviewer::ParseUiSettings(loadText(uiSettingsFile));
    mdsui::ApplySettings(uiSettings);
    bool uiSettingsDirty = false; // スライダーを動かし終えたら書く
    mdsviewer::PreferencesWindow preferences;
    if (options.openPreferences)
        preferences.Open(options.preferencesPage);
    const auto useTheme = [&](int index) {
        currentTheme = index;
        mdsui::UseColors(themes.At(currentTheme).colors);
        if (!mdsviewer::palette::SaveKey(paletteFile, themes.At(currentTheme).key))
            SDL_Log("palette: could not save %s", paletteFile.c_str());
        SDL_Log("palette: %s", themes.At(currentTheme).key.c_str());
    };
    SDL_Log("palette: %s", themes.At(currentTheme).key.c_str());
    ImGui_ImplSDL3_InitForSDLGPU(r.window);
    if (!options.mouseScript.empty()) // 確認用の操作では、使っている人のクリップボードを変えない
        mdsui::UsePrivateClipboard();
    ImGui_ImplSDLGPU3_InitInfo init{};
    init.Device = r.device;
    init.ColorTargetFormat = kColorFormat;
    ImGui_ImplSDLGPU3_Init(&init);

    // 0: 自由視点 / 1: 上 / 2: 左 / 3: 後（4 画面のとき。左上から右、下の段へ。Win32 版と同じ並び）。
    OrbitCamera cameras[4];
    OrbitCamera& camera = cameras[0];
    camera.fovDegrees = std::clamp(options.fov, OrbitCamera::kMinFov, OrbitCamera::kMaxFov);
    if (options.hasCamera) {
        camera.distance = options.cameraStart[0];
        camera.panY = options.cameraStart[1];
        camera.yaw = options.cameraStart[2] * 3.14159265f / 180.0f;
        camera.pitch = options.cameraStart[3] * 3.14159265f / 180.0f;
    }
    bool quadView = false;
    int activePane = 0; // マウスで操作しているビュー
    // 上・左・後のビューの、決まった向き。回していない間だけ、その面に平行な方眼を出す。
    constexpr float kHalfPi = 1.5707963f;
    const float kFixedPitch[4] = {0.0f, kHalfPi, 0.0f, 0.0f};
    const float kFixedYaw[4] = {0.0f, 0.0f, -kHalfPi, 2.0f * kHalfPi};
    if (options.hasModelView) {
        camera.fixed = true;
        std::memcpy(&camera.fixedModelView, options.modelView, sizeof options.modelView);
    }
    bool playing = true;
    bool physics = session->PhysicsMode() != 0;
    Uint64 last = SDL_GetTicksNS();
    double pending = 0.0; // まだ進めていない時間（秒）
    int exitCode = 0;
    int capturePasses = 0;
    int forcedReloads = options.testReloads; // 確認用: 見張りを待たずに読み直す回数
    std::size_t scriptStep = 0;
    // ray モード: ray-mmd のフォルダを渡されたら、空の画像を読んで、その見え方で描く。
    mdsviewer::RayEnv rayEnv;
    RayDraw rayDraw;
    mdsviewer::RayMaterial rayFixed;
    if (!options.rayRoot.empty()) {
        rayDraw.fixed = options.rayMaterialGiven ? &rayFixed : nullptr;
        mdsviewer::RayMaterial& m = rayFixed;
        m.smoothness = options.raySurface[0];
        m.metalness = options.raySurface[1];
        m.specular = options.raySurface[2];
        m.kind = static_cast<int>(options.raySurface[3] + 0.5f);
        m.customA = options.rayCustom[0];
        std::copy(options.rayCustom + 1, options.rayCustom + 4, m.customB);
        std::copy(options.rayEmissive, options.rayEmissive + 3, m.emissive);
        m.emissiveIntensity = options.rayEmissive[3];
        std::copy(options.rayAlbedo, options.rayAlbedo + 3, m.albedo);
    }
    bool drawEdges = options.edges;
    bool drawGroundShadow = options.groundShadow;
    // メインの画面の表示モード（PMXE の表示の切り替えと同じ考え）。0 通常、1 ワイヤー、2 ウェイト。
    // ワイヤーとウェイトは、シェーディングの画面では出さない。ウェイトのときも、面の辺を重ねる。
    enum { kViewNormal = 0, kViewWire, kViewWeight, kViewModeCount };
    static const char* const kViewModeNames[kViewModeCount] = {"通常", "ワイヤー", "ウェイト"};
    int viewMode = !options.weightBone.empty() ? kViewWeight : options.wire ? kViewWire : kViewNormal;
    // 重みを見るのは、ボーンの一覧で選んでいるボーン（selectedBone）。
    int weightUploaded = -2;        // GPU へ色を送ったボーン（-2 はまだ）
    std::uint32_t skinSerial = 0, weightUploadedSerial = 0; // 重みを読み直した回数と、色を送ったときの回数
    mdsviewer::PmxSkin skin;        // 頂点ごとのボーンと重み（PMX・PMD から読む）
    // セルフシャドウ（MMD の「セルフ影操作」と同じ）。前に終わったときの値を覚えている。
    mdsviewer::SelfShadow selfShadow = mdsviewer::SelfShadow::Parse(loadText(selfShadowFile));
    bool selfShadowDirty = false;
    if (options.hasSelfShadow) {
        selfShadow.SetMode(static_cast<int>(options.selfShadow[0]));
        selfShadow.SetRange(static_cast<int>(options.selfShadow[1]));
    }
    bool drawGroundGrid = options.groundGrid; // 自由視点の地面の格子と軸（MMD 本体と同じ）
    // 3D ビューの背景。--background で色を指定したときは、その色を「黒でない側」として使う。
    bool blackBackground = options.background[0] + options.background[1] + options.background[2] <= 0.0f;
    const float lightBackground[3] = {0.93f, 0.94f, 0.96f};
    int meshFrame = -1; // 頂点を作ったときのフレームとカメラの位置
    Vec3 meshEye{0, 0, 0};
    int presented = 0; // 窓に映せた回数
    bool viewHovered = false; // マウスが 3D ビューの上にあるか（前のフレームの結果）
    // カードの配置。既定は全部が右の列（Win32 版と同じ）。取り分と最小の高さも Win32 版の表から。
    enum { kCardBone = 0, kCardControl, kCardIk, kCardMorph, kCardVmd, kCardGroup };
    constexpr float kControlHeight = 214.0f, kControlHeightNarrow = 268.0f; // 細いと 2 行ふえる
    // 剛体グループのカード: 「全」「反」と 1〜16 の 18 個を、列の幅に合わせて折り返す。高さは行の数で決まる。
    constexpr int kGroupCells = 18;
    constexpr float kGroupCellMin = 26.0f, kGroupCellGap = 3.0f, kGroupRowHeight = 26.0f;
    const auto groupCardHeight = [&](float columnWidth) { // 列の幅（論理値）→ カードの高さ
        const float inner = columnWidth - 2.0f * 12.0f;     // カードの左右の余白
        const int perRow = std::clamp(static_cast<int>((inner + kGroupCellGap) / (kGroupCellMin + kGroupCellGap)), 1, kGroupCells);
        const int rows = (kGroupCells + perRow - 1) / perRow;
        return 10.0f + 24.0f + 6.0f + rows * kGroupRowHeight + (rows - 1) * kGroupCellGap + 12.0f;
    };
    mdsui::CardDock dock(mdsui::DockLayout({{"bone", 0.0f, 34.0f, 120.0f},
                                            {"control", kControlHeight, 0.0f, kControlHeight},
                                            {"ik", 0.0f, 26.0f, 110.0f},
                                            {"morph", 0.0f, 40.0f, 170.0f},
                                            {"vmd", 0.0f, 60.0f, 340.0f},
                                            {"group", groupCardHeight(mdsui::DockLayout::kDefaultWidth), 0.0f,
                                             groupCardHeight(mdsui::DockLayout::kDefaultWidth), true}},
                                           mdsui::DockLayout::Right),
                         {"ボーン", "制御 (Control)", "IKシステム", "モーフ", "モーションリスト", "剛体グループ"});
    // モーションリスト（保存の名前は vmd のまま）は左の列で、最初はしまってある（Win32 版の既定）。
    dock.Layout().Move(kCardVmd, mdsui::DockLayout::Left, 0);
    dock.Layout().SetShown(kCardVmd, false);
    // 「シェーディング」の画面（見た目の調整・照明・書き出し）。カードの並びはメインとは別に持つ。
    mdsviewer::ShadingPanel shadingPanel;
    mdsviewer::LightRig light;
    if (options.hasLight)
        light.Set(options.lightStart[0], options.lightStart[1]);
    bool shading = options.shading;   // いまどちらの画面か
    std::string exportMessage;        // 前の書き出しの結果
    // 見た目の調整。モデルの隣の <モデル名>.look.txt から読み、変えたら同じ所へ書く。
    mdsviewer::Look look = mdsviewer::ParseLook(loadText(mdsviewer::LookPathFor(options.model)));
    // ray モードの設定（モデルの隣の <名前>.ray.txt）。確認用の引数があれば、そちらが勝つ。
    mdsviewer::RayLook rayLook = mdsviewer::ParseRayLook(loadText(mdsviewer::RayPathFor(options.model)));
    // エフェクトの場所: Blender のアドオンの設定から渡された場所 > ビューアのプリファレンス > モデルごとの場所。
    const std::string effectPathsFile = settingsFolder.empty() ? std::string() : settingsFolder + "effect_paths_sdl.txt";
    mdsviewer::EffectPaths effectPaths = mdsviewer::ParseEffectPaths(loadText(effectPathsFile));
    mdsviewer::EffectPaths launchPaths;
    launchPaths.ray = mdsviewer::CleanFolder(options.rayRootSetting);
    launchPaths.alt = mdsviewer::CleanFolder(options.altRootSetting);
    const auto applyRayOptions = [&]() {
        rayLook.root = mdsviewer::ChooseRoot(launchPaths.ray, effectPaths.ray, rayLook.root);
        if (options.rayRoot.empty())
            return;
        rayLook.enabled = true;
        rayLook.root = options.rayRoot;
        rayLook.sky = options.raySky;
        rayLook.scene.exposure = options.rayExposure;
    };
    applyRayOptions();
    // AlternativeFull モードの設定（モデルの隣の <名前>.alt.txt）。フォルダの場所は、前に決めたものを覚えておく。
    AltDraw altDraw;
    std::string altMessage;   // .fx の読み込みや、書き出しの結果
    bool altDirty = false;    // 変えたが、まだ書いていない
    int altText = -1, altGroup = 0; // 画像を選んでいる項目と、そのグループ
    const std::string altRootFile = settingsFolder.empty() ? std::string() : settingsFolder + "alternative_full_sdl.txt";
    const auto loadAlt = [&](const std::string& model) {
        mdsviewer::AltLook loaded = mdsviewer::ParseAltLook(loadText(mdsviewer::AltPathFor(model)));
        loaded.root = mdsviewer::ChooseRoot(launchPaths.alt, effectPaths.alt,
                                            loaded.root.empty() ? loadText(altRootFile) : loaded.root);
        return loaded;
    };
    mdsviewer::AltLook altLook = loadAlt(options.model);
    std::string rayMessage;   // 空の画像の読み込みや、書き出しの結果
    std::string rayLoadedKey; // いま読んである空（フォルダと名前）
    bool rayDirty = false;    // 変えたが、まだ書いていない
    int rayMapSlot = -1, rayMapGroup = 0; // 画像を選んでいる項目と、そのグループ
    // 材質の名前（コアは持たないので、PMX から読む。読めなければ空で、テクスチャ名を出す）。
    std::vector<std::string> materialNames;
    mdsviewer::MaterialView materialView; // 材質の表示・非表示
    const auto readMaterialNames = [&] {
        const std::string file = loadText(session->ModelPath());
        materialNames = mdsviewer::ReadPmxMaterialNames(file.data(), file.size());
        skin = mdsviewer::ReadPmxSkin(file.data(), file.size());
        ++skinSerial;
        // 名前が読めないモデルでも、材質の数だけ番号で扱えるようにする。
        std::vector<std::string> names = materialNames;
        names.resize(mesh.materials.size());
        materialView.Open(session->ModelPath(), names);
    };
    readMaterialNames();
    for (int material : options.hideMaterials) // 確認用
        materialView.Set(material, false);
    r.materialView = &materialView;
    bool lookDirty = false; // 変えたが、まだ書いていない
    // 保存先。Win32 版の dock.txt と同じフォルダだが、カードの種類が違うので別の名前にする。
    std::string dockFile = options.dockFile;
    if (dockFile.empty() && !PrefFolder().empty())
        dockFile = PrefFolder() + "dock_sdl.txt";
    if (!dockFile.empty()) {
        std::size_t size = 0;
        if (void* text = SDL_LoadFile(dockFile.c_str(), &size)) {
            dock.Layout().Parse(std::string(static_cast<const char*>(text), size));
            SDL_free(text);
        }
    }
    // シェーディングの画面の並び。メインの保存先の隣に置く（--dock-file のときは名前に .shading を足す）。
    std::string shadingDockFile = dockFile;
    if (!shadingDockFile.empty()) {
        if (options.dockFile.empty())
            shadingDockFile.replace(shadingDockFile.size() - std::strlen("dock_sdl.txt"), std::string::npos,
                                    "dock_shading_sdl.txt");
        else
            shadingDockFile += ".shading";
        shadingPanel.Parse(loadText(shadingDockFile));
    }
    const auto exportFx = [&](const std::string& modelPath) {
        const mdsviewer::FxWriteResult result = mdsviewer::WriteFxFiles(look, modelPath);
        exportMessage = result.message;
        std::printf("export fx %s: %s\n", result.ok ? "ok" : "FAILED", modelPath.c_str());
        std::fflush(stdout);
    };
    if (!options.exportFx.empty())
        exportFx(options.exportFx);
    const auto exportAlt = [&](const std::string& modelPath) {
        std::vector<std::string> names = materialNames;
        names.resize(mesh.materials.size());
        const mdsviewer::AltWriteResult result = mdsviewer::WriteAltFiles(look, altLook, names, modelPath);
        altMessage = result.message;
        return result.ok;
    };
    if (!options.exportAlt.empty()) {
        const bool ok = exportAlt(options.exportAlt);
        std::printf("export alt %s: %s\n", ok ? "ok" : "FAILED", altMessage.c_str());
        std::fflush(stdout);
    }
    if (!options.exportRay.empty()) {
        std::vector<std::string> names = materialNames;
        names.resize(mesh.materials.size());
        const mdsviewer::RayWriteResult result = mdsviewer::WriteRayFiles(look, rayLook, names, options.exportRay);
        std::printf("export ray %s: %s\n", result.ok ? "ok" : "FAILED", result.message.c_str());
        std::fflush(stdout);
    }
    // ray モードの場面を、MMD の場面（.pmm と .emm）にする。材質の .fx は先に書いてあること。
    // カメラ・照明・視野角は、いまのビューア（自由視点のビュー）と同じにする。
    const auto exportRayPmm = [&](const std::string& modelPath) {
        mdsviewer::RayPmmRequest request;
        request.look = &look;
        request.ray = &rayLook;
        request.materialCount = static_cast<int>(mesh.materials.size());
        request.modelPath = modelPath;
        MmdCameraFromOrbit(camera, request.cameraTarget, request.cameraRotation, request.cameraDistance);
        request.fov = static_cast<int>(std::lround(camera.fovDegrees));
        const auto mmdLight = light.MmdValues();
        request.lightDirection[0] = mmdLight.x;
        request.lightDirection[1] = mmdLight.y;
        request.lightDirection[2] = mmdLight.z;
        return mdsviewer::WriteRayPmm(request);
    };
    if (!options.exportRayPmm.empty()) { // 確認用: 始まったら、この場所のモデルとして .fx と .pmm を書く
        std::vector<std::string> names = materialNames;
        names.resize(mesh.materials.size());
        const mdsviewer::RayWriteResult fx = mdsviewer::WriteRayFiles(look, rayLook, names, options.exportRayPmm);
        const mdsviewer::RayPmmResult result = fx.ok ? exportRayPmm(options.exportRayPmm) : mdsviewer::RayPmmResult{false, fx.message, {}};
        std::printf("export ray pmm %s: %s\n", result.ok ? "ok" : "FAILED", result.message.c_str());
        std::fflush(stdout);
    }
    int selectedBone = -1;
    int selectedMorph = -1;
    // 3D ビューの上の道具（選択・表示）と、そのための場面の写し。
    mdsviewer::ViewTools tools;
    std::vector<mdssim::BoneInfo> boneInfo = session->Bones();
    std::vector<std::array<float, 3>> bonePositions;
    std::vector<mdssim::RigidInfo> rigidInfo;
    tools.Reset(session->Mesh().vertexCount, boneInfo.size(),
                static_cast<std::size_t>(session->RigidCount()),
                static_cast<std::size_t>(session->JointCount()));
    std::vector<mdssim::JointInfo> jointInfo;
    if (options.selectBone >= 0 && options.selectBone < session->BoneCount())
{
        tools.SelectOnlyBone(options.selectBone);
        selectedBone = options.selectBone;
    }
    mdsviewer::BoneGizmoTool gizmoTool; // 選んだボーンを動かすハンドル
    int gizmoPane = 0;                  // ハンドルを掴んだビュー
    int sentCount = -1; // 「選択を Blender へ」で送った件数（-1 = まだ送っていない）

    // VMD の一覧。保存先は配置と同じフォルダ。Win32 版の一覧（vmd_presets.txt）は読むだけにして、
    // 書くのは別の名前のファイルにする（Win32 版の一覧を壊さないため）。
    mdsviewer::VmdList vmdList;
    std::string vmdListFile = options.vmdListFile;
    {
        std::string shared;
        if (!PrefFolder().empty()) {
            if (vmdListFile.empty())
                vmdListFile = PrefFolder() + "vmd_presets_sdl.txt";
            shared = PrefFolder() + "vmd_presets.txt";
        }
        std::size_t size = 0;
        void* text = SDL_LoadFile(vmdListFile.c_str(), &size);
        if (text == nullptr && options.vmdListFile.empty() && !shared.empty())
            text = SDL_LoadFile(shared.c_str(), &size); // 自分の一覧がまだ無ければ、Win32 版のものから
        if (text != nullptr) {
            vmdList.Parse(std::string(static_cast<const char*>(text), size));
            SDL_free(text);
        }
    }
    const auto saveVmdList = [&] {
        const std::string text = vmdList.Format();
        if (!vmdListFile.empty() && !SDL_SaveFile(vmdListFile.c_str(), text.data(), text.size()))
            SDL_Log("VMD の一覧を保存できない: %s", SDL_GetError());
    };
    int selectedVmd = options.motion.empty() ? -1 : vmdList.Remember(options.motion);
    std::string pendingMotion; // VMD リストでダブルクリックしたモーション（次のフレームで入れ替える）
    PickedFiles picked;
    float fieldValue[2][3] = {}; // 制御カードの入力欄（移動・回転）の中身
    bool fieldActive[2][3] = {}; // その欄に入力している最中か
    bool meshDirty = false; // モーフの値を変えたなど、止めていても頂点を作り直す必要がある
    // モーフの順次再生（Win32 版と同じ）: 1 つのモーフを「間隔」のあいだ 0→1→0 と動かして次へ。
    // 始めるときに画面で決めた値を控えて外し、終わったら戻す。最後まで行ったら止まる。
    struct MorphCycle {
        bool running = false;
        int row = 0;
        Uint64 stepStart = 0;
        float interval = 1.0f; // 秒
        std::vector<float> saved; // 始める前に決めてあった値（負 = 決めていなかった）
    } cycle;
    const auto stopCycle = [&](bool restore) {
        if (!cycle.running)
            return;
        cycle.running = false;
        session->ClearMorphValue(-1);
        if (restore)
            for (int i = 0; i < static_cast<int>(cycle.saved.size()); ++i)
                if (cycle.saved[static_cast<std::size_t>(i)] >= 0.0f)
                    session->SetMorphValue(i, cycle.saved[static_cast<std::size_t>(i)]);
        cycle.saved.clear();
        meshDirty = true;
    };
    bool followModel = true; // カメラがモデル（センター）を追う。Win32 版と同じく最初は入
    int followBone = session->FollowBone();
    float followStart[3] = {0.0f, 0.0f, 0.0f}; // 追いはじめたときの基準のボーンの位置
    session->BonePosition(followBone, followStart);
    // 注視点（全部のビューで共通。顔追従中の自由視点だけは顔の中心を見る）。
    Vec3 focus = camera.target;
    const Vec3 cameraHome = camera.target;
    bool focusFollows = false;   // 「注視」: 選択が変わるたび、注視点を選択の中心へ
    bool focusPending = false;   // 次のフレームで注視点を取り直す
    bool thinBones = true;       // ボーンを間引く（PMXE 風）
    std::vector<std::uint8_t> boneMask;
    bool boneMaskDirty = true;
    // 顔追従カメラ（自由視点のビューに効く）。モーションはモーフだけ適用し、体は初期ポーズ。
    struct FaceFollow {
        bool on = false;
        OrbitCamera saved; // 切ったとき戻す視点
        float smooth[9] = {};
        bool haveSmooth = false;
        Uint64 lastTick = 0;
    } face;
    // 干渉の表示。
    bool clashMesh = false, clashContact = false;
    bool clashDirty = false;
    mdssim::ClashResult clash;
    int poseSerial = 0, clashSerial = -1; // 姿勢が変わるたびに増える番号と、干渉を調べたときの番号
    std::string notice; // 下のバーに少しの間出す知らせ（保存の結果など）
    Uint64 noticeUntil = 0;
    std::vector<std::string> boneNames = session->BoneNames();
    if (!options.weightBone.empty()) { // 確認用: 始めから、このボーン（名前か番号）を選んで、その重みを見る
        const auto at = std::find(boneNames.begin(), boneNames.end(), options.weightBone);
        const int bone = at != boneNames.end() ? static_cast<int>(at - boneNames.begin()) : std::atoi(options.weightBone.c_str());
        if (bone >= 0 && bone < static_cast<int>(boneNames.size())) {
            tools.SelectOnlyBone(bone);
            selectedBone = bone;
        }
    }
    int reloads = 0; // 読み直した回数
    std::vector<std::string> morphNames = session->MorphNames();

    if (capture)
        for (int i = 0; i < options.frames; ++i)
            session->Step();

    // 本体が止まったら、どこで止まったかを書く。書く先は記録とは別のファイル（<記録>.hang.txt）で、
    // 1 回ずつ開いて閉じる（記録のほうが詰まっていても書けるように。共有するロックも無い）。
    mdsviewer::StartHangWatch([](const char* line) {
        static std::string path = g_log.path.empty() ? std::string() : g_log.path + ".hang.txt";
        if (path.empty())
            return;
        if (SDL_IOStream* f = SDL_IOFromFile(path.c_str(), "a")) {
            SDL_IOprintf(f, "%8.3f %s\n", static_cast<double>(SDL_GetTicks()) / 1000.0, line);
            SDL_CloseIO(f);
        }
    });
    const bool trace = SDL_getenv("MDS_VIEWER_TRACE") != nullptr;
    if (trace)
        mdssim::SimSession::SetTrace([](const char* step) { SDL_Log("trace: %s", step); });
    Uint64 nextTrace = 0;
    // 確認用: MDS_VIEWER_PROFILE で、段階ごとの時間を 2 秒ごとに記録へ書く。
    mdsviewer::FrameProfile profile(SDL_getenv("MDS_VIEWER_PROFILE") != nullptr);
    for (bool running = true; running;) {
        profile.End([](const char* line) { SDL_Log("%s", line); });
        profile.Begin();
        mdsviewer::HangWatchTick();
        mdsviewer::HangWatchMark("main loop");
        // 確認用: MDS_VIEWER_TEST_STALL=ミリ秒 で、3 秒たったところで 1 回だけ本体を止める（見張りの確認）。
        static const char* stall = SDL_getenv("MDS_VIEWER_TEST_STALL");
        if (stall != nullptr && SDL_GetTicks() > 3000) {
            const int ms = SDL_atoi(stall);
            stall = nullptr;
            SDL_Delay(static_cast<Uint32>(ms));
        }
        if (trace && SDL_GetTicks() >= nextTrace) {
            nextTrace = SDL_GetTicks() + 2000;
            SDL_Log("trace: frame=%d presented=%d watch=%d", session->Frame(), presented,
                    options.watch ? 1 : 0);
        }
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
                 event.window.windowID == SDL_GetWindowID(r.window)))
                running = false;
            // パネルを出さないとき（比較用）は、窓のどこでもカメラを動かせる。
            if (options.showUi)
                continue; // パネルがあるときは、3D ビューの中で受ける（ViewTools）
            if (event.type == SDL_EVENT_MOUSE_MOTION && (event.motion.state & SDL_BUTTON_LMASK)) {
                camera.yaw += event.motion.xrel * 0.008f;
                camera.pitch = std::clamp(camera.pitch + event.motion.yrel * 0.008f, -1.5f, 1.5f);
            } else if (event.type == SDL_EVENT_MOUSE_WHEEL) {
                camera.distance = std::clamp(camera.distance * (1.0f - event.wheel.y * 0.1f),
                                             2.0f, 2000.0f);
            }
        }

        // Blender との連携: モデルのファイルが書き換わっていたら読み直す。
        // 見ていたフレームとカメラはそのまま（Win32 版と同じ）。
        const bool forcedReload = forcedReloads > 0;
        if (forcedReload)
            --forcedReloads;
        {
            // 「追加...」で選ばれたファイルを一覧へ。
            std::lock_guard<std::mutex> guard(picked.lock);
            for (const std::string& path : picked.paths)
                selectedVmd = vmdList.Remember(path);
            if (!picked.paths.empty())
                saveVmdList();
            picked.paths.clear();
        }
        {
            // 「保存」で選ばれた書き出し先へ、いまのモーションを書く。
            std::string savePath;
            {
                std::lock_guard<std::mutex> guard(picked.lock);
                savePath.swap(picked.savePath);
            }
            if (!savePath.empty()) {
                const std::size_t dot = savePath.find_last_of("./\\");
                if (dot == std::string::npos || savePath[dot] != '.')
                    savePath += ".vmd";
                const bool ok = session->SaveMotion(savePath);
                notice = (ok ? "保存しました: " : "保存できません: ") +
                         mdsviewer::VmdList::BaseName(savePath);
                noticeUntil = SDL_GetTicks() + 5000;
                std::printf("save %s: %s\n", ok ? "ok" : "FAILED", savePath.c_str());
                std::fflush(stdout);
            }
        }
        {
            std::string fxPath;
            {
                std::lock_guard<std::mutex> guard(picked.lock);
                fxPath.swap(picked.fxPath);
            }
            if (!fxPath.empty()) {
                if (altLook.enabled)
                    exportAlt(fxPath);
                else
                    exportFx(fxPath);
            }
            std::string imagePath;
            {
                std::lock_guard<std::mutex> guard(picked.lock);
                imagePath.swap(picked.imagePath);
            }
            if (!imagePath.empty() &&
                shadingPanel.SetImage(look, mdsviewer::LookImageFromPath(session->ModelPath(), imagePath)))
                lookDirty = true;
            // ray モード: 選ばれた材質の .fx から、開いているグループへ値を読み込む。
            std::string rayFxPath;
            {
                std::lock_guard<std::mutex> guard(picked.lock);
                rayFxPath.swap(picked.rayFxPath);
            }
            std::string rayMapPath;
            {
                std::lock_guard<std::mutex> guard(picked.lock);
                rayMapPath.swap(picked.rayMapPath);
            }
            if (!rayMapPath.empty() && rayMapSlot >= 0 && rayMapSlot < mdsviewer::kRayMapCount) {
                mdsviewer::RayMaterial& into = rayLook.For(rayMapGroup);
                into.map[rayMapSlot] = mdsviewer::LookImageFromPath(session->ModelPath(), rayMapPath);
                // つまみが倍率になる画像では、0 のままだと効かないので 1 にする。
                if (rayMapSlot == mdsviewer::kRayMapSmoothness && into.smoothness <= 0.0f)
                    into.smoothness = 1.0f;
                if (rayMapSlot == mdsviewer::kRayMapMetalness && into.metalness <= 0.0f)
                    into.metalness = 1.0f;
                if (rayMapSlot == mdsviewer::kRayMapEmissive && into.emissive[0] + into.emissive[1] + into.emissive[2] <= 0.0f)
                    std::fill(into.emissive, into.emissive + 3, 1.0f);
                rayDirty = true;
            }
            if (!rayFxPath.empty()) {
                // MME の .fx は Shift_JIS だが、読むのは英数字の行だけなので、そのまま読む。
                const std::string text = loadText(rayFxPath);
                const std::size_t slash = rayFxPath.find_last_of("/\\");
                const std::string name = slash == std::string::npos ? rayFxPath : rayFxPath.substr(slash + 1);
                mdsviewer::RayMaterial& into = rayLook.For(shadingPanel.Group());
                if (mdsviewer::ReadRayMaterialFx(text, into)) {
                    // 画像の場所は、読んだ .fx のフォルダから見た場所で書いてある。書き出す .fx から見た場所に直す。
                    const std::string folder = slash == std::string::npos ? std::string() : rayFxPath.substr(0, slash + 1);
                    for (std::string& file : into.map)
                        if (!file.empty())
                            file = mdsviewer::LookImageFromPath(session->ModelPath(),
                                                                mdsviewer::LookImagePath(folder + "x.fx", "../" + file));
                    rayMessage = name + " の値を読み込みました";
                    rayDirty = true;
                } else {
                    rayMessage = name + " は、ray-mmd の材質の .fx ではないようです";
                }
            }
        }
        {
            // AlternativeFull モード: 選ばれたフォルダ・画像・.fx。
            std::string rootPath, imagePath, fxPath;
            {
                std::lock_guard<std::mutex> guard(picked.lock);
                rootPath.swap(picked.altRootPath);
                imagePath.swap(picked.altImagePath);
                fxPath.swap(picked.altFxPath);
            }
            if (!rootPath.empty()) {
                const std::size_t slash = rootPath.find_last_of("/\\");
                altLook.root = slash == std::string::npos ? std::string() : rootPath.substr(0, slash);
                altDirty = true;
            }
            if (!imagePath.empty() && altText >= 0 && altText < mdsviewer::kAltTextCount) {
                altLook.For(altGroup).text[altText] = mdsviewer::LookImageFromPath(session->ModelPath(), imagePath);
                altDirty = true;
            }
            if (!fxPath.empty()) {
                const std::size_t slash = fxPath.find_last_of("/\\");
                const std::string name = slash == std::string::npos ? fxPath : fxPath.substr(slash + 1);
                mdsviewer::AltMaterial read;
                if (mdsviewer::ReadAltFx(mdsviewer::FromMmeText(loadText(fxPath)), read)) {
                    // 画像の場所は、読んだ .fx のフォルダから見た場所。書き出す .fx から見た場所に直す。
                    const std::string folder = slash == std::string::npos ? std::string() : fxPath.substr(0, slash + 1);
                    for (int i = 0; i < mdsviewer::kAltTextCount; ++i)
                        if (mdsviewer::AltTextAt(i).define[0] != 0 && !read.text[i].empty())
                            read.text[i] = mdsviewer::LookImageFromPath(session->ModelPath(),
                                                                        mdsviewer::LookImagePath(folder + "x/x.fx", "../../" + read.text[i]));
                    mdsviewer::AltMaterial& into = altLook.For(shadingPanel.Group());
                    read.value[mdsviewer::kAltCastDrop][0] = into.value[mdsviewer::kAltCastDrop][0]; // .fx には無い項目
                    into = read;
                    altMessage = name + " の値を読み込みました";
                    altDirty = true;
                } else {
                    altMessage = name + " は、AlternativeFull の .fx ではないようです";
                }
            }
        }
        std::string openModel; // 「モデルを開く」で選ばれたモデル（このフレームで入れ替える）
        {
            std::lock_guard<std::mutex> guard(picked.lock);
            openModel.swap(picked.modelPath);
        }
        if (!openModel.empty()) {
            // 見張るファイルも、新しいモデルへ替える（Blender から起動されていても、開いたほうを見る）。
            options.model = openModel;
            watch = mdsviewer::FileWatch(options.model, options.watchIntervalMs);
            watch.Acknowledge();
        }
        const bool switchMotion = !pendingMotion.empty();
        if (!openModel.empty() || switchMotion || forcedReload ||
            (options.watch && watch.Poll(SDL_GetTicks()))) {
            if (!switchMotion)
                ++reloads;
            if (trace) {
                SDL_PathInfo info{};
                SDL_GetPathInfo(options.model.c_str(), &info);
                SDL_Log("trace: reload start (file %lld bytes)", static_cast<long long>(info.size));
            }
            mdsviewer::HangWatchMark("release GPU resources");
            ReleaseModelResources(r);
            // 書き換わった画像だけ読み直させる（Blender で画像を替えて書き出したとき）。
            // 材質の画像の控え（materialTextures）は、上で捨てて、このあと作り直す。
            if (const int refreshed = textures.Refresh(); refreshed > 0)
                SDL_Log("textures changed on disk: %d", refreshed);
            mdsviewer::HangWatchMark("reload in the core");
            if (trace)
                SDL_Log("trace: GPU resources released");
            // モーションの入れ替えも、モデルを読み直してから読む（SimSession::SetMotion の説明）。
            const bool ok = !openModel.empty() ? session->OpenModel(openModel)
                            : switchMotion      ? session->SetMotion(pendingMotion)
                                                : session->Reload();
            if (!openModel.empty()) {
                // 別のモデルを開いたら、そのモデルの見た目の調整に替える（見張りでの読み直しでは替えない）。
                look = mdsviewer::ParseLook(loadText(mdsviewer::LookPathFor(openModel)));
                rayLook = mdsviewer::ParseRayLook(loadText(mdsviewer::RayPathFor(openModel)));
                applyRayOptions();
                altLook = loadAlt(openModel);
                altMessage.clear();
                shadingPanel.SelectGroup(0);
                exportMessage.clear();
                lookDirty = false;
                SDL_SetWindowTitle(r.window, WindowTitle(openModel).c_str());
                SDL_Log("open model %s: %s", ok ? "ok" : "FAILED", openModel.c_str());
                if (!ok) {
                    const std::string text = "モデルを読めませんでした。\n" + openModel;
                    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MMD Setup Studio Viewer", text.c_str(), r.window);
                }
            }
            mdsviewer::HangWatchMark("after the core reload");
            if (trace)
                SDL_Log("trace: core reload returned %d", ok ? 1 : 0);
            if (switchMotion && ok)
                playing = true;
            if (switchMotion && !ok && session->HasModel()) {
                // 読めないモーションは、前のモーションと見ていたフレームのまま（SimSession::SetMotion）。
                notice = "モーションを読めませんでした: " + mdsviewer::VmdList::BaseName(pendingMotion);
                noticeUntil = SDL_GetTicks() + 6000;
                SDL_Log("motion FAILED: %s", pendingMotion.c_str());
            }
            pendingMotion.clear();
            mesh = session->Mesh();
            // モーションだけ読めなかったときもモデルはあるので、描画の準備はモデルがあるかで決める。
            if (session->HasModel() && mesh.vertexCount != 0 && !CreateModelResources(r, mesh, textures))
                SDL_Log("読み直したモデルの描画の準備に失敗: %s", SDL_GetError());
            boneNames = session->BoneNames();
            morphNames = session->MorphNames();
            readMaterialNames();
            if (selectedBone >= static_cast<int>(boneNames.size()))
                selectedBone = -1; // 番号が変わりうるので、範囲を外れた選択は捨てる
            followBone = session->FollowBone();
            meshFrame = -1; // 頂点を作り直させる
            stopCycle(false); // 古いモデルの値は戻さない
            boneInfo = session->Bones();
            boneMaskDirty = true;
            clashDirty = true;
            if (face.on)
                session->SetMorphOnly(true); // 読み直すと外れるので、入れ直す
            tools.Reset(mesh.vertexCount, boneInfo.size(),
                        static_cast<std::size_t>(session->RigidCount()),
                        static_cast<std::size_t>(session->JointCount())); // 番号が変わりうる
            selectedBone = -1;
            sentCount = -1;
            if (selectedMorph >= static_cast<int>(morphNames.size()))
                selectedMorph = -1;
            for (const std::string& failure : textures.Failures())
                SDL_Log("texture: %s", failure.c_str());
            // 確認用（MDS_VIEWER_TRACE）: 読み直しの回数と結果を窓の題名にも出す。記録のファイルに
            // 頼らずに、外から（Blender の中から）読み直したかを確かめられるように。
            if (trace) {
                char suffix[64];
                SDL_snprintf(suffix, sizeof suffix, " [reload %d %s]", reloads, ok ? "ok" : "failed");
                SDL_SetWindowTitle(r.window, (WindowTitle(options.model) + suffix).c_str());
            }
            // 読み直しは、標準エラー（SDL のログ）にも残す。ほかのアプリ（Blender）から起動されて
            // 途中で止められると、標準出力に溜めたぶんは捨てられるため。
            SDL_Log("%s #%d %s (frame %d)", switchMotion ? "motion" : "reload", reloads,
                    ok ? "ok" : "FAILED", session->Frame());
            std::printf("%s #%d %s: bones=%d vertices=%d materials=%d frame=%d\n",
                        switchMotion ? "motion" : "reload", reloads, ok ? "ok" : "FAILED",
                        session->BoneCount(),
                        static_cast<int>(mesh.vertexCount), static_cast<int>(mesh.materials.size()),
                        session->Frame());
            std::fflush(stdout);
        }

        profile.Mark("events");
        // 実時間に合わせて 1/30 秒ずつ進める（遅れても 1 回の描画で進めるのは 2 つまで）。
        const Uint64 now = SDL_GetTicksNS();
        pending += static_cast<double>(now - last) * 1e-9;
        last = now;
        if (!capture && playing) {
            int steps = 0;
            while (pending >= 1.0 / 30.0 && steps < 2) {
                session->StepOrLoop(); // モーションが終わったら頭から繰り返す（Win32 版と同じ）
                pending -= 1.0 / 30.0;
                ++steps;
            }
            if (pending > 0.2)
                pending = 0.0;
        } else {
            pending = 0.0;
        }
        profile.Mark("step");
        // モーフの順次再生を進める。
        if (cycle.running) {
            const int count = static_cast<int>(morphNames.size());
            float t = static_cast<float>(SDL_GetTicks() - cycle.stepStart) * 0.001f;
            if (t >= cycle.interval) {
                session->ClearMorphValue(cycle.row);
                ++cycle.row;
                cycle.stepStart = SDL_GetTicks();
                t = 0.0f;
            }
            if (cycle.row >= count) {
                stopCycle(true);
                selectedMorph = -1;
            } else {
                selectedMorph = cycle.row;
                // 頭と尻だけ短くなめらかにする。形を確かめる時間は 1 のまま保つ。
                const float fade = std::min(0.12f, cycle.interval * 0.25f);
                const float value = std::min({1.0f, t / fade, (cycle.interval - t) / fade});
                session->SetMorphValue(cycle.row, value < 0.0f ? 0.0f : value);
                meshDirty = true;
            }
        }
        // モデルを追う: 基準のボーンが動いたぶんだけ、注視点を横と奥へ動かす。
        // 上下は固定にして、足の上下動でカメラが揺れないようにする（Win32 版と同じ）。
        if (followModel && !camera.fixed) {
            float p[3];
            if (session->BonePosition(followBone, p)) {
                focus.x = cameraHome.x + p[0] - followStart[0];
                focus.z = cameraHome.z + p[2] - followStart[2];
            }
        }
        for (OrbitCamera& each : cameras)
            each.target = focus;
        // 顔追従: 注視点を顔の中心に置き、カメラの軸を頭の向きに合わせる。頭の細かい揺れで景色が
        // 震えないよう、回転だけ少しならす（時定数 70 ms。位置はならさない。Win32 版と同じ）。
        if (face.on) {
            float center[3], basis[9];
            if (session->FacePose(center, basis)) {
                const Uint64 tick = SDL_GetTicks();
                const float blend = face.haveSmooth
                                        ? 1.0f - std::exp(-static_cast<float>(tick - face.lastTick) *
                                                          0.001f / 0.07f)
                                        : 1.0f;
                face.lastTick = tick;
                face.haveSmooth = true;
                for (int i = 0; i < 9; ++i)
                    face.smooth[i] += (basis[i] - face.smooth[i]) * blend;
                // ならした行列は少しつぶれるので、直角な 3 本に戻す。
                Vec3 y{face.smooth[3], face.smooth[4], face.smooth[5]};
                const Vec3 z = Normalize({face.smooth[6], face.smooth[7], face.smooth[8]});
                const float d = Dot(y, z);
                y = Normalize({y.x - z.x * d, y.y - z.y * d, y.z - z.z * d});
                const Vec3 x = Cross(y, z);
                const Vec3 rows[3] = {x, y, z};
                for (int i = 0; i < 3; ++i) {
                    face.smooth[i * 3] = rows[i].x;
                    face.smooth[i * 3 + 1] = rows[i].y;
                    face.smooth[i * 3 + 2] = rows[i].z;
                }
                camera.attached = true;
                camera.basisRight = x;
                camera.basisUp = y;
                camera.basisForward = z;
                camera.target = {center[0], center[1], center[2]};
            }
        }
        // 頂点は、姿勢かカメラの位置が変わったときだけ作り直す（輪郭線の太さがカメラの距離で決まる）。
        {
            int w = 0, h = 0;
            SDL_GetWindowSizeInPixels(r.window, &w, &h);
            const Vec3 eye = camera.Frame(h > 0 ? static_cast<float>(w) / h : 1.0f).eye;
            if (meshDirty || session->Frame() != meshFrame)
                ++poseSerial; // 姿勢が変わった（カメラだけ動いたときは増えない）
            if (meshDirty || session->Frame() != meshFrame || eye.x != meshEye.x || eye.y != meshEye.y ||
                eye.z != meshEye.z) {
                const float e[3] = {eye.x, eye.y, eye.z};
                session->UpdateMesh(e);
                meshDirty = false;
                meshFrame = session->Frame();
                meshEye = eye;
            }
        }
        mesh = session->Mesh();
        profile.Mark("mesh");

        // 重ねて描く・選ぶ相手（いまの姿勢）。
        bonePositions.resize(boneInfo.size());
        for (std::size_t i = 0; i < boneInfo.size(); ++i)
            session->BonePosition(static_cast<int>(i), bonePositions[i].data());
        if (tools.showRigids || clashContact || tools.target == mdsviewer::ViewTools::Target::Rigid)
            rigidInfo = session->Rigids();
        else
            rigidInfo.clear();
        if (tools.showJoints || tools.target == mdsviewer::ViewTools::Target::Joint)
            jointInfo = session->Joints();
        else
            jointInfo.clear();
        if (boneMaskDirty) {
            boneMask = mdsviewer::ThinBoneMask(boneInfo);
            boneMaskDirty = false;
        }
        // 干渉は、姿勢が変わったときだけ調べ直す（1 回に数ミリ秒〜数十ミリ秒かかる）。
        if (!clashMesh && !clashContact) {
            clash = mdssim::ClashResult{};
            clashSerial = -1;
        } else if (clashDirty || clashSerial != poseSerial) {
            clash = session->FindClashes(clashMesh, clashContact);
            clashSerial = poseSerial;
        }
        clashDirty = false;
        mdsviewer::ViewScene scene;
        scene.mesh = &mesh;
        scene.bones = &boneInfo;
        scene.bonePositions = &bonePositions;
        scene.rigids = &rigidInfo;
        scene.joints = &jointInfo;
        scene.boneMask = thinBones ? &boneMask : nullptr;
        scene.clash = (clashMesh || clashContact) ? &clash : nullptr;
        // 「注視」: 選択の中心（無ければ、一覧で選んだボーン）を注視点にする。
        if (focusPending) {
            focusPending = false;
            float center[3];
            bool found = tools.SelectionCenter(scene, center);
            if (!found && selectedBone >= 0)
                found = session->BonePosition(selectedBone, center);
            if (found) {
                focus = {center[0], center[1], center[2]};
                for (int i = 0; i < 4; ++i) {
                    if (i == 0 && face.on)
                        continue; // 顔追従中の自由視点は、顔のまま
                    cameras[i].panX = cameras[i].panY = 0.0f;
                    cameras[i].target = focus;
                }
                // 追従の基準をこの位置に取り直す（再生中もこの点を中心に保つ）。
                float p[3];
                if (session->BonePosition(followBone, p)) {
                    followStart[0] = p[0] - (focus.x - cameraHome.x);
                    followStart[2] = p[2] - (focus.z - cameraHome.z);
                }
            }
        }
        // モデルの上下の幅（いまの頂点）。4 画面と顔追従の距離を決めるのに使う。
        const auto modelHeight = [&](float& low, float& high) {
            low = 0.0f;
            high = 20.0f;
            if (mesh.vertices == nullptr || mesh.vertexCount == 0)
                return;
            low = 1e30f;
            high = -1e30f;
            for (std::size_t i = 0; i < mesh.vertexCount; ++i) {
                float y;
                std::memcpy(&y, mesh.vertices + i * mesh.vertexStride + sizeof(float), sizeof y);
                low = std::min(low, y);
                high = std::max(high, y);
            }
        };

        // 画面の配置（Win32 版と同じ: 上下にバー、左にカードの列、右に 3D ビュー）。
        int windowW = 0, windowH = 0;
        SDL_GetWindowSizeInPixels(r.window, &windowW, &windowH);
        if (windowW <= 0 || windowH <= 0) {
            SDL_Delay(16); // 最小化中など
            continue;
        }
        const float margin = mdsui::Sc(8.0f), barHeight = mdsui::Sc(36.0f);
        const float gap = mdsui::Sc(8.0f);
        const float bodyTop = margin + barHeight + gap;
        const float bodyHeight = static_cast<float>(windowH) - 2.0f * bodyTop;
        {
            // 制御カードは、列の幅が 380 を切ると数値の欄を次の行へ折り返すので高くなる。
            mdsui::DockLayout& layout = dock.Layout();
            const float columnWidth = layout.Width(layout.SideOf(kCardControl));
            const bool narrow = columnWidth < 380.0f;
            layout.SetFixedHeight(kCardControl, narrow ? kControlHeightNarrow : kControlHeight);
            layout.SetFixedHeight(kCardGroup, groupCardHeight(layout.Width(layout.SideOf(kCardGroup))));
        }
        light.Advance(std::min(io.DeltaTime, 0.1f));
        mdsui::CardDock& activeDock = shading ? shadingPanel.Dock() : dock;
        activeDock.Arrange({margin, bodyTop}, {static_cast<float>(windowW) - 2.0f * margin, bodyHeight});
        // 3D ビューの列の下に、シークバーの段（高さはバーと同じ）を取る。横の列の高さは変えない。
        const bool seekRow = options.showUi && activeDock.ViewSize().y >= barHeight + gap + 16.0f;
        const ImVec2 viewPos = activeDock.ViewPosition();
        const ImVec2 viewSize = {activeDock.ViewSize().x,
                                 activeDock.ViewSize().y - (seekRow ? barHeight + gap : 0.0f)};
        const bool panels = options.showUi && viewSize.x >= 16.0f && viewSize.y >= 16.0f;
        const Uint32 sceneW = panels ? static_cast<Uint32>(viewSize.x) : static_cast<Uint32>(windowW);
        const Uint32 sceneH = panels ? static_cast<Uint32>(viewSize.y) : static_cast<Uint32>(windowH);
        // 3D ビューの中の区切り（シーンのテクスチャの中の画素）。4 画面は 2×2 で、間に細いすき間。
        const int paneCount = quadView && panels ? 4 : 1;
        struct Pane {
            float x, y, w, h;
        } panes[4];
        {
            const float w = static_cast<float>(sceneW), h = static_cast<float>(sceneH);
            const float split = std::floor(mdsui::Sc(2.0f));
            const float halfW = std::floor((w - split) * 0.5f), halfH = std::floor((h - split) * 0.5f);
            if (paneCount == 1) {
                panes[0] = {0.0f, 0.0f, w, h};
            } else {
                panes[0] = {0.0f, 0.0f, halfW, halfH};
                panes[1] = {halfW + split, 0.0f, w - halfW - split, halfH};
                panes[2] = {0.0f, halfH + split, halfW, h - halfH - split};
                panes[3] = {halfW + split, halfH + split, w - halfW - split, h - halfH - split};
            }
        }
        if (activePane >= paneCount)
            activePane = 0;
        const auto paneView = [&](int i) {
            return cameras[i].Frame(panes[i].h > 0.0f ? panes[i].w / panes[i].h : 1.0f);
        };
        if (!ResizeTargets(r, sceneW, sceneH) ||
            !ResizeUiTarget(r, static_cast<Uint32>(windowW), static_cast<Uint32>(windowH))) {
            Fail("描画先");
            exitCode = 1;
            break;
        }

        ImGui_ImplSDLGPU3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        if (scriptStep < options.mouseScript.size()) { // 確認用のマウス操作を 1 つ進める
            const Options::MouseStep& step = options.mouseScript[scriptStep++];
            io.AddMousePosEvent(step.x, step.y);
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, step.down && !step.middle && !step.right);
            io.AddMouseButtonEvent(ImGuiMouseButton_Right, step.down && step.right);
            io.AddKeyEvent(ImGuiKey_L, step.lightKey);
            io.AddMouseButtonEvent(ImGuiMouseButton_Middle, step.down && step.middle);
            if (step.wheel != 0.0f)
                io.AddMouseWheelEvent(0.0f, step.wheel);
            if (!step.text.empty())
                io.AddInputCharactersUTF8(step.text.c_str());
            if (step.enter) {
                io.AddKeyEvent(ImGuiKey_Enter, true);
                io.AddKeyEvent(ImGuiKey_Enter, false);
            }
            if (step.ctrlKey != 0) {
                const ImGuiKey key = step.ctrlKey == 'z' ? ImGuiKey_Z : step.ctrlKey == 'c' ? ImGuiKey_C : step.ctrlKey == 'v' ? ImGuiKey_V : ImGuiKey_Y;
                io.AddKeyEvent(ImGuiMod_Ctrl, true);
                io.AddKeyEvent(key, true);
                io.AddKeyEvent(key, false);
                io.AddKeyEvent(ImGuiMod_Ctrl, false);
            }
        }
        profile.Mark("scene");
        ImGui::NewFrame();
        viewHovered = false;
        // 地（カードの隙間・3D ビューの角）: 窓全体に上から下へのグラデーション。カードの影より先に敷く。
        if (panels)
            mdsui::FillPage(ImGui::GetBackgroundDrawList(), {0.0f, 0.0f}, io.DisplaySize);
        // Ctrl+Z で元に戻す、Ctrl+Y か Ctrl+Shift+Z でやり直す（文字の入力中は、欄の操作に任せる）。
        if (!io.WantTextInput && io.KeyCtrl) {
            const bool redo = ImGui::IsKeyPressed(ImGuiKey_Y, false) ||
                              (io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_Z, false));
            const bool undo = !io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_Z, false);
            if ((undo && session->Undo()) || (redo && session->Redo())) {
                meshDirty = true;
                notice = undo ? "元に戻しました" : "やり直しました";
                noticeUntil = SDL_GetTicks() + 2000;
            }
        }
        bool nextShading = shading; // 切り替えは、このフレームを描き終えてから（配置は始めに決まっている）
        if (!io.WantTextInput && io.KeyCtrl) {
            if (ImGui::IsKeyPressed(ImGuiKey_1, false))
                nextShading = false;
            if (ImGui::IsKeyPressed(ImGuiKey_2, false))
                nextShading = true;
        }
        if (panels) {
            using mdsui::Pill;
            const float width = static_cast<float>(windowW);

            // ---- 上のバー: 物理・再生（アイコンは Win32 版と同じもの）----
            // バーの高さは 36、ボタンは 30×28 で縦の中央（Win32 版の kToolBarHeight ほか）。
            const float groupGap = mdsui::Sc(10.0f);
            if (mdsui::BeginBar("##top", {margin, margin}, {width - 2.0f * margin, barHeight})) {
                if (options.iconSheet) {
                    // 確認用: Win32 版の上のバーと同じ並びで全部出す（押しても何も起きない）。
                    using mdsui::Glyph;
                    const Glyph top[] = {Glyph::Single, Glyph::Box,    Glyph::Circle, Glyph::Vertex,
                                         Glyph::Face,   Glyph::Bone,   Glyph::Rigid,  Glyph::Joint,
                                         Glyph::Focus,  Glyph::Physics, Glyph::Play,  Glyph::Reset,
                                         Glyph::List,   Glyph::Save,   Glyph::Move,   Glyph::Rotate};
                    const bool lit[] = {true,  false, false, false, false, true, false, false,
                                        false, true,  false, false, false, false, false, false};
                    for (int i = 0; i < 16; ++i) {
                        if (i > 0)
                            ImGui::SameLine(0.0f, (i == 3 || i == 8 || i == 12 || i == 14)
                                                      ? groupGap + mdsui::Sc(4.0f)
                                                      : mdsui::Sc(4.0f));
                        char id[16];
                        SDL_snprintf(id, sizeof id, "##sheetTop%d", i);
                        mdsui::IconButton(id, top[i], nullptr, lit[i]);
                    }
                } else {
                    using mdsui::Glyph;
                    using Shape = mdsviewer::ViewTools::Shape;
                    using Target = mdsviewer::ViewTools::Target;
                    // 画面の切り替え。シェーディングでは、選ぶ道具や剛体の札を出さない。
                    if (mdsui::PillButton("メイン", {0.0f, mdsui::Sc(28.0f)}, Pill::Bar, !shading))
                        nextShading = false;
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("モーション・ボーン・物理（Ctrl+1）");
                    ImGui::SameLine(0.0f, mdsui::Sc(2.0f));
                    if (mdsui::PillButton("シェーディング", {0.0f, mdsui::Sc(28.0f)}, Pill::Bar, shading))
                        nextShading = true;
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("見た目の調整・照明・.emd と .fx の書き出し（Ctrl+2）");
                    ImGui::SameLine(0.0f, groupGap + mdsui::Sc(4.0f));
                    if (!shading) {
                    // 選び方（頂点のときだけ意味がある）と、選ぶ対象。
                    if (mdsui::IconButton("##single", Glyph::Single, "単独", tools.shape == Shape::Single))
                        tools.shape = Shape::Single;
                    ImGui::SameLine();
                    if (mdsui::IconButton("##box", Glyph::Box, "ボックス", tools.shape == Shape::Box))
                        tools.shape = Shape::Box;
                    ImGui::SameLine();
                    if (mdsui::IconButton("##circle", Glyph::Circle, "サークル",
                                          tools.shape == Shape::Circle))
                        tools.shape = Shape::Circle;
                    ImGui::SameLine(0.0f, groupGap + mdsui::Sc(4.0f));
                    if (mdsui::IconButton("##pickVertex", Glyph::Vertex, "頂点を選ぶ",
                                          tools.target == Target::Vertex))
                        tools.target = Target::Vertex;
                    ImGui::SameLine();
                    if (mdsui::IconButton("##pickFace", Glyph::Face, "面を選ぶ",
                                          tools.target == Target::Face))
                        tools.target = Target::Face;
                    ImGui::SameLine();
                    if (mdsui::IconButton("##pickBone", Glyph::Bone, "ボーンを選ぶ",
                                          tools.target == Target::Bone))
                        tools.target = Target::Bone;
                    ImGui::SameLine();
                    if (mdsui::IconButton("##pickRigid", Glyph::Rigid, "剛体を選ぶ",
                                          tools.target == Target::Rigid)) {
                        tools.target = Target::Rigid;
                        tools.showRigids = true; // 見えないものは選べないので、表示も入れる
                    }
                    ImGui::SameLine();
                    if (mdsui::IconButton("##pickJoint", Glyph::Joint, "ジョイントを選ぶ",
                                          tools.target == Target::Joint))
                        tools.target = Target::Joint; // 選ぶ対象の間は、表示を切っていても出す
                    ImGui::SameLine(0.0f, groupGap + mdsui::Sc(4.0f));
                    // 入れている間は、選択が変わるたびに注視点が付いていく。
                    if (mdsui::IconButton("##focus", Glyph::Focus, "注視（選択を中心に）", focusFollows)) {
                        focusFollows = !focusFollows;
                        focusPending = focusFollows;
                    }
                    ImGui::SameLine();
                    }
                    if (mdsui::IconButton("##physics", mdsui::Glyph::Physics, "物理演算", physics)) {
                        physics = !physics;
                        session->SetPhysicsMode(physics ? 2 : 0);
                    }
                    ImGui::SameLine();
                    if (mdsui::IconButton("##play", mdsui::Glyph::Play, "再生／一時停止", playing))
                        playing = !playing;
                    ImGui::SameLine();
                    // 再生を止めて初期ポーズ（無変形）に戻す。モーションは読み込んだまま。Ctrl+Z で戻せる。
                    if (mdsui::IconButton("##reset", Glyph::Reset, "初期ポーズに戻す")) {
                        playing = false;
                        stopCycle(false);
                        session->ResetPose();
                        meshDirty = true;
                    }
                    ImGui::SameLine(0.0f, groupGap + mdsui::Sc(4.0f));
                    if (!shading) {
                        if (mdsui::IconButton("##vmdList", Glyph::List, "モーションリスト（表示／非表示）",
                                              dock.Shown(kCardVmd)))
                            dock.SetShown(kCardVmd, !dock.Shown(kCardVmd));
                        ImGui::SameLine();
                    }
                    if (mdsui::IconButton("##saveMotion", Glyph::Save, "モーションを保存")) {
                        static const SDL_DialogFileFilter filters[] = {{"VMD motion", "vmd"}};
                        SDL_ShowSaveFileDialog(OnSavePicked, &picked, r.window, filters, 1, nullptr);
                    }
                    ImGui::SameLine(0.0f, groupGap + mdsui::Sc(4.0f));
                    // 配色: 押すとボタンの下に一覧が開き、選ぶとその場で全体の色が変わる。
                    {
                        char tip[256];
                        SDL_snprintf(tip, sizeof tip, "配色：%s（クリックで選ぶ）", themes.At(currentTheme).name.c_str());
                        if (mdsui::IconButton("##palette", Glyph::Theme, tip))
                            ImGui::OpenPopup("##paletteMenu");
                        const ImVec2 below(ImGui::GetItemRectMin().x,
                                           ImGui::GetItemRectMax().y + mdsui::Sc(4.0f));
                        const int chosen = PaletteMenu("##paletteMenu", below, themes, currentTheme);
                        if (chosen == kOpenPreferences)
                            preferences.Open(0);
                        else if (chosen >= 0 && chosen != currentTheme)
                            useTheme(chosen);
                    }
                    ImGui::SameLine();
                    if (mdsui::IconButton("##preferences", Glyph::Preferences, "プリファレンス（配色・大きさ・文字）",
                                          preferences.IsOpen())) {
                        if (preferences.IsOpen())
                            preferences.Close();
                        else
                            preferences.Open();
                    }
                    ImGui::SameLine(0.0f, groupGap + mdsui::Sc(4.0f));
                    // Win32 版に無い操作は、アイコンを作らず文字のボタンのままにしている。
                    if (mdsui::PillButton("モデルを開く...", {0.0f, mdsui::Sc(28.0f)}, Pill::Bar)) {
                        static const SDL_DialogFileFilter filters[] = {
                            {"MMD model (*.pmx, *.pmd)", "pmx;pmd"}, {"All files", "*"}};
                        SDL_ShowOpenFileDialog(OnModelPicked, &picked, r.window, filters, 2, nullptr, false);
                    }
                    ImGui::SameLine();
                    if (mdsui::PillButton("1 フレーム進める", {0.0f, mdsui::Sc(28.0f)}, Pill::Bar))
                        session->Step();
                }
            }
            mdsui::EndBar();

            // ---- カード（左右の列。置き場所は dock が決める）----
            if (!shading) {
            if (dock.BeginCard(kCardBone)) {
                if (mdsui::BeginWell("##bones", {0.0f, 0.0f})) {
                    ImGuiListClipper clipper;
                    clipper.Begin(static_cast<int>(boneNames.size()),
                                  ImGui::GetTextLineHeight() + mdsui::Sc(5.0f));
                    while (clipper.Step())
                        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                            char label[96];
                            SDL_snprintf(label, sizeof label, "%4d  %s###bone%d", i,
                                         boneNames[i].c_str(), i);
                            if (mdsui::ListRow(label, i == selectedBone)) {
                                focusPending = focusFollows;
                                selectedBone = i == selectedBone ? -1 : i;
                                tools.SelectOnlyBone(selectedBone);
                                sentCount = -1;
                            }
                        }
                }
                mdsui::EndWell();
            }
            dock.EndCard();
            if (dock.BeginCard(kCardControl)) {
                // 選んだボーンの名前と、いまの移動・回転（読むだけ。数値の編集はまだ無い）。
                mdssim::BoneReadout readout{};
                const bool hasBone = session->Bone(selectedBone, readout);
                if (hasBone)
                    ImGui::TextDisabled("%d: %s", selectedBone, boneNames[selectedBone].c_str());
                else
                    ImGui::TextDisabled("ボーン未選択");
                const float cardWidth = ImGui::GetContentRegionAvail().x;
                const bool narrow = cardWidth < mdsui::Sc(380.0f - 24.0f);
                const float labelWidth = mdsui::Sc(40.0f);
                const float rowStart = ImGui::GetCursorPosX();
                const float fieldGap = mdsui::Sc(6.0f);
                const float fieldWidth =
                    std::floor((cardWidth - (narrow ? 0.0f : labelWidth) - 2.0f * fieldGap) / 3.0f);
                // 数値の欄。入力していない間は、いまの値を映す。入力を終えた（欄から離れた・Enter）
                // ときに、選んだボーンへ書いて姿勢を計算し直す（入力の途中では反映しない）。
                bool committed = false, rowPasted[2] = {false, false};
                const auto row = [&](const char* label, int group, const float live[3],
                                     const char* format) {
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextDisabled("%s", label);
                    if (hasBone) {
                        // 3 つまとめて。入力の途中でない欄は、いまの値を写してから使う。
                        if (ImGui::IsItemHovered())
                            ImGui::SetTooltip("右クリックか、重ねて Ctrl+C・Ctrl+V で、3 つの数値をまとめてコピー・貼り付け");
                        for (int c = 0; c < 3; ++c)
                            if (!fieldActive[group][c])
                                fieldValue[group][c] = live[c];
                        static const float kZeroRow[3] = {0.0f, 0.0f, 0.0f};
                        if (mdsui::ValueMenu(group == 0 ? "##rowMove" : "##rowTurn", fieldValue[group], 3, -100000.0f, 100000.0f, kZeroRow, false))
                            rowPasted[group] = committed = true;
                    }
                    if (!narrow)
                        ImGui::SameLine(rowStart + labelWidth);
                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                                        ImVec2(mdsui::Sc(8.0f), mdsui::Sc(4.0f)));
                    ImGui::BeginDisabled(!hasBone);
                    for (int c = 0; c < 3; ++c) {
                        if (c > 0)
                            ImGui::SameLine(0.0f, fieldGap);
                        char id[24];
                        SDL_snprintf(id, sizeof id, "##field%d_%d", group, c);
                        if (!fieldActive[group][c] && !rowPasted[group]) // 前のフレームで入力中でなければ、いまの値を映す
                            fieldValue[group][c] = hasBone ? live[c] : 0.0f;
                        ImGui::SetNextItemWidth(fieldWidth);
                        ImGui::InputFloat(id, &fieldValue[group][c], 0.0f, 0.0f, format, ImGuiInputTextFlags_AutoSelectAll);
                        fieldActive[group][c] = ImGui::IsItemActive();
                        committed = committed || ImGui::IsItemDeactivatedAfterEdit();
                        static const float kZero = 0.0f;
                        committed |= mdsui::ValueMenu(id, &fieldValue[group][c], 1, -100000.0f, 100000.0f, &kZero, false);
                    }
                    ImGui::EndDisabled();
                    ImGui::PopStyleVar();
                };
                row("移動", 0, readout.translation, "%.2f");
                row("回転", 1, readout.rotationDegrees, "%.1f");
                if (committed && hasBone) {
                    mdssim::BoneReadout edited{};
                    for (int c = 0; c < 3; ++c) {
                        edited.translation[c] = fieldValue[0][c];
                        edited.rotationDegrees[c] = fieldValue[1][c];
                    }
                    session->PushUndo(); // Ctrl+Z で戻せるように
                    session->SetBone(selectedBone, edited);
                    session->RefreshPose();
                    meshDirty = true;
                }
                // フレームの欄と「先頭へ」は外した（フレームは下のタイムラインで動かせる）。
                if (mdsui::Check("モデルを追う", &followModel) && followModel) {
                    // 入れ直したときは、いまの見え方のまま追いはじめる。
                    float p[3];
                    if (session->BonePosition(followBone, p)) {
                        followStart[0] = p[0] - (focus.x - cameraHome.x);
                        followStart[2] = p[2] - (focus.z - cameraHome.z);
                    }
                }
                // 選択を、モデルの隣の <モデル名>.sel.json に書く。Blender のアドオンが取り込む。
                char sendLabel[64];
                if (sentCount > 0)
                    SDL_snprintf(sendLabel, sizeof sendLabel, "送信 %d 件###send", sentCount);
                else
                    SDL_snprintf(sendLabel, sizeof sendLabel, "%s###send",
                                 sentCount == 0 ? "選択なし" : "選択をBlenderへ");
                // 選択の数は、ボタンの右に入るならそこへ。入らない幅（列を狭めたとき）では、ボタン 2 つを
                // 行いっぱいに広げて、数は下の「ボーンを間引く」の行の右端に出す（切れないように）。
                char countText[32];
                SDL_snprintf(countText, sizeof countText, "選択 %d", tools.SelectionCount());
                const float rowWidth = ImGui::GetContentRegionAvail().x;
                const float countWidth = ImGui::CalcTextSize(countText).x;
                const float buttonGap = mdsui::Sc(8.0f), countGap = mdsui::Sc(10.0f);
                const bool countFits =
                    mdsui::Sc(150.0f) + buttonGap + mdsui::Sc(96.0f) + countGap + countWidth <= rowWidth;
                const float sendWidth =
                    countFits ? mdsui::Sc(150.0f) : std::floor((rowWidth - buttonGap) * 0.6f);
                const float clearWidth = countFits ? mdsui::Sc(96.0f) : rowWidth - buttonGap - sendWidth;
                if (mdsui::PillButton(sendLabel, {sendWidth, mdsui::Sc(26.0f)}, Pill::Primary))
                    sentCount = session->WriteSelection(session->SelectionPath(), tools.ToSelection());
                ImGui::SameLine(0.0f, buttonGap);
                if (mdsui::PillButton("選択解除", {clearWidth, mdsui::Sc(26.0f)}, Pill::Soft)) {
                    tools.ClearSelection();
                    selectedBone = -1;
                    sentCount = -1;
                }
                if (countFits) {
                    ImGui::SameLine(0.0f, countGap);
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextDisabled("%s", countText);
                }
                // 表示枠に載っていて、物理で動かないボーンだけを出す（PMXE 風）。
                const float rowStartX = ImGui::GetCursorPosX();
                mdsui::Check("ボーンを間引く", &thinBones);
                if (!countFits) {
                    ImGui::SameLine(rowStartX + rowWidth - countWidth);
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextDisabled("%s", countText);
                }
            }
            dock.EndCard();
            if (dock.BeginCard(kCardIk)) {
                // 見出しの行（IKボーン / Loop / 角度）と、チェックつきの一覧。
                const std::vector<mdssim::IkChainInfo> chains = session->IkChains();
                const float full = ImGui::GetContentRegionAvail().x;
                const float loopX = full * 0.60f, angleX = full * 0.78f;
                if (mdsui::SmallFont() != nullptr)
                    ImGui::PushFont(mdsui::SmallFont());
                ImGui::TextDisabled("  IKボーン");
                ImGui::SameLine(loopX);
                ImGui::TextDisabled("Loop");
                ImGui::SameLine(angleX);
                ImGui::TextDisabled("角度");
                if (mdsui::SmallFont() != nullptr)
                    ImGui::PopFont();
                if (mdsui::BeginWell("##ik", {0.0f, 0.0f})) {
                    for (int i = 0; i < static_cast<int>(chains.size()); ++i) {
                        char label[96];
                        SDL_snprintf(label, sizeof label, "%d: %s###ik%d", i, chains[i].name.c_str(), i);
                        bool enabled = chains[i].enabled;
                        if (mdsui::Check(label, &enabled))
                            session->SetIkEnabled(i, enabled);
                        ImGui::SameLine(loopX - mdsui::Sc(8.0f));
                        ImGui::AlignTextToFramePadding();
                        ImGui::Text("%d", chains[i].iterations);
                        ImGui::SameLine(angleX - mdsui::Sc(8.0f));
                        ImGui::Text("%.3f", chains[i].maxAngle);
                    }
                }
                mdsui::EndWell();
            }
            dock.EndCard();
            if (dock.BeginCard(kCardVmd)) {
                // 上に一覧、その下にボタン（選んだ VMD の概要は出さない）。
                // 行をダブルクリックすると、そのモーションに入れ替えて再生する（読み込みのボタンは無い）。
                const float cardWidth = ImGui::GetContentRegionAvail().x;
                const float buttons = mdsui::Sc(36.0f);
                const float listHeight = std::max(
                    mdsui::Sc(60.0f), ImGui::GetContentRegionAvail().y - buttons);
                if (mdsui::BeginWell("##vmds", {0.0f, listHeight})) {
                    const std::vector<std::string>& paths = vmdList.Paths();
                    for (int i = 0; i < static_cast<int>(paths.size()); ++i) {
                        char label[320];
                        SDL_snprintf(label, sizeof label, "%d : %s###vmd%d", i,
                                     mdsviewer::VmdList::BaseName(paths[i]).c_str(), i);
                        if (mdsui::ListRow(label, i == selectedVmd))
                            selectedVmd = i;
                        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                            selectedVmd = i;
                            pendingMotion = paths[i]; // 次のフレームで入れ替わり、再生が始まる
                        }
                        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
                            ImGui::PushStyleColor(ImGuiCol_Text, mdsui::color::kInk);
                            ImGui::SetTooltip("ダブルクリックで再生");
                            ImGui::PopStyleColor();
                        }
                    }
                }
                mdsui::EndWell();

                const bool valid =
                    selectedVmd >= 0 && selectedVmd < static_cast<int>(vmdList.Paths().size());

                const ImVec2 button(std::floor((cardWidth - mdsui::Sc(6.0f)) / 2.0f), mdsui::Sc(26.0f));
                if (mdsui::PillButton("追加...###vmdAdd", button, Pill::Soft)) {
                    // 人型のモーション（BVH・VRMA・FBX・マッスルの .anim）も、読み込むときにモデルの骨に合わせて VMD にする。
                    static const SDL_DialogFileFilter filters[] = {
                        {"モーション (*.vmd, *.bvh, *.vrma, *.fbx, *.anim)", "vmd;bvh;vrma;fbx;anim"},
                        {"VMD motion", "vmd"},
                        {"人型のモーション (*.bvh, *.vrma, *.fbx, *.anim)", "bvh;vrma;fbx;anim"},
                        {"All files", "*"}};
                    SDL_ShowOpenFileDialog(OnFilesPicked, &picked, r.window, filters, 4, nullptr,
                                           true);
                }
                ImGui::SameLine(0.0f, mdsui::Sc(6.0f));
                if (mdsui::PillButton("一覧から外す###vmdRemove", button, Pill::Soft) && valid) {
                    vmdList.Remove(selectedVmd);
                    if (selectedVmd >= static_cast<int>(vmdList.Paths().size()))
                        selectedVmd = static_cast<int>(vmdList.Paths().size()) - 1;
                    saveVmdList();
                }
            }
            dock.EndCard();
            if (dock.BeginCard(kCardMorph)) {
                // 下に、スライダーと 0 / 0.5 / 1、間隔、順に再生。細い列では 2 段に分ける。
                const float cardWidth = ImGui::GetContentRegionAvail().x;
                const bool narrow = cardWidth < mdsui::Sc(380.0f - 24.0f);
                const float controls = mdsui::Sc(narrow ? 100.0f : 68.0f);
                const float listHeight =
                    std::max(mdsui::Sc(40.0f), ImGui::GetContentRegionAvail().y - controls);
                if (mdsui::BeginWell("##morphs", {0.0f, listHeight})) {
                    ImGuiListClipper clipper;
                    clipper.Begin(static_cast<int>(morphNames.size()),
                                  ImGui::GetTextLineHeight() + mdsui::Sc(5.0f));
                    while (clipper.Step())
                        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                            char label[96];
                            SDL_snprintf(label, sizeof label, "%3d: %s###morph%d", i,
                                         morphNames[i].c_str(), i);
                            if (mdsui::ListRow(label, i == selectedMorph) && !cycle.running)
                                selectedMorph = i == selectedMorph ? -1 : i;
                        }
                    // 順に再生している間は、いまのモーフが見える所まで送る。
                    if (cycle.running && selectedMorph >= 0) {
                        const float row = ImGui::GetTextLineHeight() + mdsui::Sc(5.0f);
                        const float top = static_cast<float>(selectedMorph) * row;
                        if (top < ImGui::GetScrollY() ||
                            top + row > ImGui::GetScrollY() + ImGui::GetWindowHeight() - row)
                            ImGui::SetScrollY(std::max(0.0f, top - ImGui::GetWindowHeight() * 0.4f));
                    }
                }
                mdsui::EndWell();

                // スライダーは選んだモーフの値。動かすと、その値がモーションより優先になる。
                float value = session->MorphValue(selectedMorph);
                const auto setValue = [&](float v) {
                    if (selectedMorph < 0 || cycle.running)
                        return;
                    session->SetMorphValue(selectedMorph, v);
                    meshDirty = true;
                };
                // 右の欄には数字を打てる（打っている間は、欄の値を変えない）。
                static float morphNumber = 0.0f;
                static bool morphActive = false;
                const float morphWidth = mdsui::Sc(58.0f), morphGap = mdsui::Sc(6.0f);
                if (mdsui::Slider("##morphValue", &value, cardWidth - morphWidth - morphGap))
                    setValue(value);
                static const float kMorphFirst = 0.0f;
                if (mdsui::ValueMenu("##morphValue", &value, 1, 0.0f, 1.0f, &kMorphFirst, false))
                    setValue(value);
                ImGui::SameLine(0.0f, morphGap);
                if (!morphActive)
                    morphNumber = value;
                ImGui::SetNextItemWidth(morphWidth);
                ImGui::InputFloat("##morphNumber", &morphNumber, 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_AutoSelectAll);
                morphActive = ImGui::IsItemActive();
                bool typedMorph = ImGui::IsItemDeactivatedAfterEdit();
                typedMorph |= mdsui::ValueMenu("##morphNumber", &morphNumber, 1, 0.0f, 1.0f, &kMorphFirst, false);
                if (typedMorph)
                    setValue(std::clamp(morphNumber, 0.0f, 1.0f));
                const float buttonWidth = narrow ? std::floor((cardWidth - mdsui::Sc(12.0f)) / 3.0f)
                                                 : mdsui::Sc(58.0f);
                const ImVec2 button(buttonWidth, mdsui::Sc(26.0f));
                if (mdsui::PillButton("0###morph0", button, Pill::Soft))
                    setValue(0.0f);
                ImGui::SameLine(0.0f, mdsui::Sc(6.0f));
                if (mdsui::PillButton("0.5###morphHalf", button, Pill::Soft))
                    setValue(0.5f);
                ImGui::SameLine(0.0f, mdsui::Sc(6.0f));
                if (mdsui::PillButton("1###morph1", button, Pill::Soft))
                    setValue(1.0f);
                if (!narrow)
                    ImGui::SameLine(0.0f, mdsui::Sc(14.0f));
                ImGui::AlignTextToFramePadding();
                ImGui::TextDisabled("間隔");
                ImGui::SameLine();
                ImGui::SetNextItemWidth(mdsui::Sc(44.0f));
                if (ImGui::InputFloat("##interval", &cycle.interval, 0.0f, 0.0f, "%.1f", ImGuiInputTextFlags_AutoSelectAll))
                    cycle.interval = std::clamp(cycle.interval, 0.05f, 60.0f);
                mdsui::ValueMenu("##interval", &cycle.interval, 1, 0.05f, 60.0f, nullptr, false);
                ImGui::SameLine();
                ImGui::AlignTextToFramePadding();
                ImGui::TextDisabled("秒");
                ImGui::SameLine(0.0f, mdsui::Sc(10.0f));
                const float playWidth = std::max(mdsui::Sc(70.0f), ImGui::GetContentRegionAvail().x);
                if (mdsui::PillButton(cycle.running ? "停止###morphPlay" : "順に再生###morphPlay",
                                      {playWidth, mdsui::Sc(26.0f)}, Pill::Soft)) {
                    if (cycle.running) {
                        stopCycle(true);
                    } else if (!morphNames.empty()) {
                        // 画面で決めてあった値を控えて外す。選んでいる行があればそこから。
                        cycle.saved.assign(morphNames.size(), -1.0f);
                        for (int i = 0; i < static_cast<int>(morphNames.size()); ++i)
                            if (session->MorphValueIsSet(i))
                                cycle.saved[static_cast<std::size_t>(i)] = session->MorphValue(i);
                        session->ClearMorphValue(-1);
                        cycle.row = selectedMorph >= 0 ? selectedMorph : 0;
                        cycle.stepStart = SDL_GetTicks();
                        cycle.running = true;
                    }
                }
            }
            dock.EndCard();
            if (dock.BeginCard(kCardGroup)) {
                // 剛体グループ: 「全」「反」と 1〜16。Shift を押しながらだと、それだけを表示。
                // カードの幅に合わせて折り返す（下のバーに並べていたときは、窓が狭いとはみ出して押せなかった）。
                const float gap = mdsui::Sc(kGroupCellGap);
                const float inner = ImGui::GetContentRegionAvail().x;
                const int perRow = std::clamp(static_cast<int>((inner + gap) / (mdsui::Sc(kGroupCellMin) + gap)), 1, kGroupCells);
                const ImVec2 cell((inner - gap * static_cast<float>(perRow - 1)) / static_cast<float>(perRow),
                                  mdsui::Sc(kGroupRowHeight));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(gap, gap));
                for (int at = 0; at < kGroupCells; ++at) {
                    if (at % perRow != 0)
                        ImGui::SameLine();
                    if (at == 0) {
                        if (mdsui::PillButton("全###groupAll", cell, Pill::Soft))
                            tools.groupMask = 0xFFFF;
                        if (ImGui::IsItemHovered())
                            ImGui::SetTooltip("全部のグループを表示");
                        continue;
                    }
                    if (at == 1) {
                        if (mdsui::PillButton("反###groupInvert", cell, Pill::Soft))
                            tools.groupMask = static_cast<std::uint16_t>(~tools.groupMask);
                        if (ImGui::IsItemHovered())
                            ImGui::SetTooltip("表示と非表示を入れ替える");
                        continue;
                    }
                    const int group = at - 2;
                    const std::uint16_t bit = static_cast<std::uint16_t>(1u << group);
                    char id[16];
                    SDL_snprintf(id, sizeof id, "##group%d", group);
                    const ImVec2 origin = ImGui::GetCursorScreenPos();
                    ImGui::InvisibleButton(id, cell);
                    if (io.KeyShift) { // Shift: このグループだけ（引きは始めない）
                        if (ImGui::IsItemActivated()) {
                            tools.groupMask = bit;
                            tools.showRigids = true;
                        }
                    } else {
                        // 押したときに替わり、押したまま引くと、通ったグループも同じにする。
                        bool shown = (tools.groupMask & bit) != 0;
                        if (mdsui::StrokeToggle("##strokeGroup", true, &shown)) {
                            tools.groupMask = static_cast<std::uint16_t>(shown ? (tools.groupMask | bit) : (tools.groupMask & ~bit));
                            tools.showRigids = true;
                        }
                    }
                    const bool on = (tools.groupMask & bit) != 0;
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("グループ %d の剛体の表示（Shift+クリックで、このグループだけ）", group + 1);
                    // 表示中はグループの色で塗り、消しているときは暗い地に色の数字。
                    const ImU32 color = mdsviewer::RigidGroupColor(group);
                    const ImU32 fill = on ? color : mdsui::color::kBarItem;
                    const ImU32 ink = on ? mdsui::color::kInkOnGroup : mdsui::Shade(color, -0.25f);
                    ImDrawList* list = ImGui::GetWindowDrawList();
                    list->AddRectFilled(origin, {origin.x + cell.x, origin.y + cell.y},
                                        ImGui::IsItemHovered() ? mdsui::Shade(fill, 0.12f) : fill,
                                        mdsui::Sc(mdsui::kPillRadius));
                    char number[4];
                    SDL_snprintf(number, sizeof number, "%d", group + 1);
                    const ImVec2 text = ImGui::CalcTextSize(number);
                    list->AddText({origin.x + (cell.x - text.x) * 0.5f, origin.y + (cell.y - text.y) * 0.5f}, ink,
                                  number);
                }
                ImGui::PopStyleVar();
            }
            dock.EndCard();
            } else {
                const mdsviewer::ShadingPanel::Events events = shadingPanel.Draw(
                    {look, light, mesh.materials, materialNames, session->ModelPath(), exportMessage, mesh, selfShadow, rayLook,
                     rayMessage, r.pipelineRay[0] != nullptr && r.pipelineRay[1] != nullptr && r.pipelineSky != nullptr, materialView,
                     altLook, altMessage, r.AltReady()});
                lookDirty = lookDirty || events.lookChanged;
                rayDirty = rayDirty || events.rayChanged;
                altDirty = altDirty || events.altChanged;
                if (!events.hintPixels.empty()) // 作っているヒント画像を、書く前に絵へ出す
                    textures.Replace(events.hintPath, events.hintPixels.data(), mdsviewer::kHintWidth, mdsviewer::kHintHeight);
                if (events.altPickText >= 0) {
                    altText = events.altPickText;
                    altGroup = shadingPanel.Group();
                    static const SDL_DialogFileFilter filters[] = {{"画像", "png;tga;bmp;jpg;jpeg;dds"}};
                    const std::string start = altText == mdsviewer::kAltHint && !altLook.root.empty()
                                                  ? altLook.root + "/"
                                                  : mdsviewer::LookImagePath(session->ModelPath(), "../tex/");
                    SDL_ShowOpenFileDialog(OnAltImagePicked, &picked, r.window, filters, 1, start.c_str(), false);
                }
                if (events.altPickFx) {
                    static const SDL_DialogFileFilter filters[] = {{"AlternativeFull の材質 (*.fx)", "fx"}};
                    SDL_ShowOpenFileDialog(OnAltFxPicked, &picked, r.window, filters, 1, session->ModelPath().c_str(), false);
                }
                if (events.altPickRoot) {
                    static const SDL_DialogFileFilter filters[] = {{"AlternativeFull.fxsub", "fxsub"}};
                    SDL_ShowOpenFileDialog(OnAltRootPicked, &picked, r.window, filters, 1,
                                           altLook.root.empty() ? session->ModelPath().c_str() : (altLook.root + "/").c_str(), false);
                }
                if (events.altExport)
                    exportAlt(session->ModelPath());
                if (events.rayPickMap >= 0) {
                    rayMapSlot = events.rayPickMap;
                    rayMapGroup = shadingPanel.Group();
                    static const SDL_DialogFileFilter filters[] = {{"画像", "png;tga;bmp;jpg;jpeg;dds"}};
                    const std::string start = mdsviewer::LookImagePath(session->ModelPath(), "../tex/");
                    SDL_ShowOpenFileDialog(OnRayMapPicked, &picked, r.window, filters, 1, start.c_str(), false);
                }
                if (events.rayPickFx) {
                    static const SDL_DialogFileFilter filters[] = {{"ray-mmd の材質 (*.fx)", "fx"}};
                    const std::string start = rayLook.root.empty() ? session->ModelPath() : rayLook.root + "/Materials/";
                    SDL_ShowOpenFileDialog(OnRayFxPicked, &picked, r.window, filters, 1, start.c_str(), false);
                }
                if (events.rayExport || events.rayPmm) {
                    // 材質の名前が読めていなければ、番号だけの一覧にする。
                    std::vector<std::string> names = materialNames;
                    names.resize(mesh.materials.size());
                    const mdsviewer::RayWriteResult written = mdsviewer::WriteRayFiles(look, rayLook, names, session->ModelPath());
                    rayMessage = written.message;
                    if (events.rayPmm && written.ok)
                        rayMessage = exportRayPmm(session->ModelPath()).message;
                }
                selfShadowDirty = selfShadowDirty || events.shadowChanged;
                if (events.layoutChanged)
                    saveText(shadingDockFile, shadingPanel.Format());
                if (events.exportHere) {
                    if (altLook.enabled)
                        exportAlt(session->ModelPath());
                    else
                        exportFx(session->ModelPath());
                }
                if (events.pickImage) {
                    static const SDL_DialogFileFilter filters[] = {{"画像", "png;tga;bmp;jpg;jpeg;dds;sph;spa"}};
                    const std::string start = mdsviewer::LookImagePath(session->ModelPath(), "../tex/");
                    SDL_ShowOpenFileDialog(OnImagePicked, &picked, r.window, filters, 1, start.c_str(), false);
                }
                if (events.exportAs) {
                    static const SDL_DialogFileFilter filters[] = {{"MMD model (*.pmx, *.emd)", "pmx;emd"}};
                    SDL_ShowOpenFileDialog(OnFxPicked, &picked, r.window, filters, 1,
                                           session->ModelPath().c_str(), false);
                }
            }
            // 見た目の調整は、つまみを離してから書く（動かしている間は書かない）。画面を切り替えても書く。
            if (lookDirty && !ImGui::IsAnyItemActive()) {
                saveText(mdsviewer::LookPathFor(session->ModelPath()), mdsviewer::FormatLook(look));
                lookDirty = false;
            }
            if (altDirty && !ImGui::IsAnyItemActive()) {
                saveText(mdsviewer::AltPathFor(session->ModelPath()), mdsviewer::FormatAltLook(altLook));
                if (!altRootFile.empty() && !altLook.root.empty())
                    saveText(altRootFile, altLook.root);
                altDirty = false;
                if (altLook.enabled && altLook.autoExport) // 値が変わったら、自動で書き出す
                    exportAlt(session->ModelPath());
            }
            if (rayDirty && !ImGui::IsAnyItemActive()) {
                saveText(mdsviewer::RayPathFor(session->ModelPath()), mdsviewer::FormatRayLook(rayLook));
                rayDirty = false;
            }

            // ---- 列と 3D ビューの境目（ドラッグで幅、ダブルクリックで既定の幅）----
            activeDock.DrawSplitters();

            // ---- 3D ビュー（角丸に切って貼る）----
            ImGui::SetNextWindowPos(viewPos);
            ImGui::SetNextWindowSize(viewSize);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 0));
            if (ImGui::Begin("##view", nullptr,
                             ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking |
                                 ImGuiWindowFlags_NoBringToFrontOnFocus)) {
                ImGui::InvisibleButton("##viewArea", viewSize,
                                       ImGuiButtonFlags_MouseButtonLeft |
                                           ImGuiButtonFlags_MouseButtonRight |
                                           ImGuiButtonFlags_MouseButtonMiddle);
                const bool itemActive = !activeDock.Dragging() && ImGui::IsItemActive();
                // L を押しながら引くと、カメラのかわりに照明が回る。
                const bool turnLight = !io.WantTextInput && ImGui::IsKeyDown(ImGuiKey_L) &&
                                       !io.KeyCtrl && !io.KeyAlt;
                if (turnLight && itemActive && (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f))
                    light.Rotate(io.MouseDelta.x * 0.4f, -io.MouseDelta.y * 0.4f);
                const bool hovered = !activeDock.Dragging() && ImGui::IsItemHovered() && !turnLight;
                const bool active = itemActive && !turnLight;
                viewHovered = hovered || active;
                ImGui::GetWindowDrawList()->AddImageRounded(
                    static_cast<ImTextureID>(reinterpret_cast<intptr_t>(r.color)), viewPos,
                    {viewPos.x + viewSize.x, viewPos.y + viewSize.y}, {0.0f, 0.0f}, {1.0f, 1.0f},
                    IM_COL32_WHITE, mdsui::Sc(mdsui::kCardRadius));
                // 知らせ（保存の結果・読めなかったモーションなど）を、3D ビューの左下に少しの間出す。
                if (!notice.empty() && SDL_GetTicks() < noticeUntil) {
                    const ImVec2 pad(mdsui::Sc(10.0f), mdsui::Sc(6.0f));
                    const float inset = mdsui::Sc(12.0f);
                    const float wrap = std::max(mdsui::Sc(80.0f), viewSize.x - 2.0f * (inset + pad.x));
                    const ImVec2 text = ImGui::CalcTextSize(notice.c_str(), nullptr, false, wrap);
                    const ImVec2 box0(viewPos.x + inset, viewPos.y + viewSize.y - inset - text.y - 2.0f * pad.y);
                    const ImVec2 box1(box0.x + text.x + 2.0f * pad.x, viewPos.y + viewSize.y - inset);
                    ImDrawList* list = ImGui::GetWindowDrawList();
                    list->AddRectFilled(box0, box1, IM_COL32(20, 20, 24, 210), mdsui::Sc(6.0f));
                    list->AddText(ImGui::GetFont(), ImGui::GetFontSize(), {box0.x + pad.x, box0.y + pad.y},
                                  IM_COL32(245, 245, 245, 255), notice.c_str(), nullptr, wrap);
                }

                // どのビューを操作しているか: ボタンを押した所のビュー。ホイールは、マウスの下のビュー。
                const auto paneAt = [&](ImVec2 mouse) {
                    for (int i = 0; i < paneCount; ++i)
                        if (mouse.x >= viewPos.x + panes[i].x &&
                            mouse.x < viewPos.x + panes[i].x + panes[i].w &&
                            mouse.y >= viewPos.y + panes[i].y &&
                            mouse.y < viewPos.y + panes[i].y + panes[i].h)
                            return i;
                    return -1;
                };
                const int hoverPane = hovered ? paneAt(io.MousePos) : -1;
                if (ImGui::IsItemActivated() && hoverPane >= 0)
                    activePane = hoverPane;
                ImDrawList* viewList = ImGui::GetWindowDrawList();
                if (paneCount > 1) {
                    // ビューの間のすき間を、ページの色で塗る。
                    const float cx = viewPos.x + panes[0].w, cy = viewPos.y + panes[0].h;
                    mdsui::FillPage(viewList, {cx, viewPos.y}, {viewPos.x + panes[1].x, viewPos.y + viewSize.y});
                    mdsui::FillPage(viewList, {viewPos.x, cy}, {viewPos.x + viewSize.x, viewPos.y + panes[2].y});
                }

                // ボーンのハンドル（ギズモ）: ボーンを選ぶ対象にしていて、1 本選んでいるときに出す。
                // 掴んでいる間は、カメラの回転も選択もしない。
                const auto gizmoViewOf = [&](int i, const OrbitCamera::View& view) {
                    mdsviewer::GizmoView out;
                    out.viewProjection = view.viewProjection.m;
                    const float right[3] = {view.right.x, view.right.y, view.right.z};
                    const float up[3] = {view.up.x, view.up.y, view.up.z};
                    std::memcpy(out.right, right, sizeof right);
                    std::memcpy(out.up, up, sizeof up);
                    out.position = {viewPos.x + panes[i].x, viewPos.y + panes[i].y};
                    out.size = {panes[i].w, panes[i].h};
                    return out;
                };
                mdssim::BoneGizmo gizmo{};
                bool hasGizmo = !shading && tools.target == mdsviewer::ViewTools::Target::Bone &&
                                selectedBone >= 0 && session->Gizmo(selectedBone, gizmo);
                {
                    const int pane = gizmoTool.Busy() ? gizmoPane : (hoverPane >= 0 ? hoverPane : 0);
                    const OrbitCamera::View view = paneView(pane);
                    const mdsviewer::BoneGizmoTool::Result grab =
                        gizmoTool.Update(hasGizmo ? &gizmo : nullptr, gizmoViewOf(pane, view), hoverPane >= 0);
                    if (grab.started) {
                        gizmoPane = pane;
                        session->PushUndo(); // Ctrl+Z で、掴む前の姿勢に戻せる
                    }
                    const bool moved = grab.moveAxis >= 0 && grab.distance != 0.0f;
                    const bool turned = grab.rotateAxis >= 0 && grab.radians != 0.0f;
                    if (moved)
                        session->MoveBoneAlong(selectedBone, grab.moveAxis, grab.distance);
                    if (turned)
                        session->RotateBoneAround(selectedBone, grab.rotateAxis, grab.radians);
                    if (moved || turned) {
                        session->RefreshPose();
                        meshDirty = true;
                        hasGizmo = session->Gizmo(selectedBone, gizmo); // 動かしたあとの場所で描く
                    }
                }
                // ハンドルの上にマウスがある・掴んでいる間は、ビューの操作を止める。
                const bool toolHovered = hovered && gizmoTool.Hot() == 0;
                const bool toolActive = active && gizmoTool.Hot() == 0;

                // カメラ → 行列 → 選択 → 重ね描き、の順（ViewTools の説明）。
                mdsviewer::ViewTools::CameraDelta delta = tools.CameraInput(toolHovered, toolActive);
                if (shading && toolActive && io.MouseDown[ImGuiMouseButton_Left]) {
                    delta.rotateX = io.MouseDelta.x; // 選ぶ道具が無いので、左でもいつも回す
                    delta.rotateY = io.MouseDelta.y;
                }
                if (!camera.fixed) {
                    OrbitCamera& dragged = cameras[activePane];
                    dragged.yaw += delta.rotateX * 0.008f;
                    dragged.pitch = std::clamp(dragged.pitch + delta.rotateY * 0.008f, -1.5f, 1.5f);
                    // 平行移動は、画面の高さに対する割合で（透視でも正投影でも同じ手ごたえ）。
                    const float perPixel = dragged.VisibleHeight() / std::max(panes[activePane].h, 1.0f);
                    dragged.panX -= delta.panX * perPixel;
                    dragged.panY += delta.panY * perPixel;
                    if (hoverPane >= 0)
                        cameras[hoverPane].distance = std::clamp(
                            cameras[hoverPane].distance * (1.0f - delta.wheel * 0.1f), 2.0f, 2000.0f);
                }
                {
                    const Pane& pane = panes[activePane];
                    const OrbitCamera::View view = paneView(activePane);
                    if (!shading && tools.Select(view.viewProjection.m, scene, {viewPos.x + pane.x, viewPos.y + pane.y},
                                     {pane.w, pane.h}, toolHovered, toolActive)) {
                        selectedBone = tools.PrimaryBone(); // 一覧と合わせる
                        sentCount = -1;
                        focusPending = focusFollows;
                    }
                }
                static const char* const kPaneNames[4] = {"", "上", "左", "後"};
                for (int i = 0; i < paneCount; ++i) {
                    const Pane& pane = panes[i];
                    const OrbitCamera::View view = paneView(i);
                    const ImVec2 panePos(viewPos.x + pane.x, viewPos.y + pane.y);
                    if (!shading) // シェーディングでは、ボーンや剛体の印を重ねない
                        tools.Draw(viewList, view.viewProjection.m, scene, panePos, {pane.w, pane.h});
                    if (hasGizmo)
                        gizmoTool.Draw(viewList, gizmo, gizmoViewOf(i, view));
                    if (i > 0) {
                        // 右上の札（Win32 版と同じ: 22 の四角、淡い灰色の地に、軸の色の文字）。
                        static const ImU32 kInk[4] = {0, IM_COL32(0x10, 0x90, 0x10, 0xFF),
                                                      IM_COL32(0xD0, 0x20, 0x20, 0xFF),
                                                      IM_COL32(0x20, 0x30, 0xD0, 0xFF)};
                        const float tile = mdsui::Sc(22.0f), inset = mdsui::Sc(8.0f);
                        const ImVec2 corner(panePos.x + pane.w - inset - tile, panePos.y + inset);
                        viewList->AddRectFilled(corner, {corner.x + tile, corner.y + tile},
                                                IM_COL32(0xE8, 0xE8, 0xE8, 0xFF));
                        const ImVec2 text = ImGui::CalcTextSize(kPaneNames[i]);
                        viewList->AddText({corner.x + (tile - text.x) * 0.5f, corner.y + (tile - text.y) * 0.5f},
                                          kInk[i], kPaneNames[i]);
                    }
                }
                if (paneCount > 1) {
                    // 操作中のビューは枠で示す。外を生成り、内をスレートの二重線にして、
                    // 背景が黒でも白でも、どちらかの線が見えるようにする（Win32 版と同じ）。
                    const Pane& pane = panes[activePane];
                    const float line = std::floor(mdsui::Sc(2.0f));
                    const ImVec2 lo(viewPos.x + pane.x, viewPos.y + pane.y);
                    const ImVec2 hi(lo.x + pane.w, lo.y + pane.h);
                    const float h = line * 0.5f;
                    viewList->AddRect({lo.x + h, lo.y + h}, {hi.x - h, hi.y - h}, mdsui::color::kCard,
                                      0.0f, 0, line);
                    viewList->AddRect({lo.x + line + h, lo.y + line + h}, {hi.x - line - h, hi.y - line - h},
                                      mdsui::color::kAccent, 0.0f, 0, line);
                }
            }
            ImGui::End();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar();

            // ---- 下のバー: 表示の切り替えと描画の情報 ----
            if (mdsui::BeginBar("##bottom", {margin, static_cast<float>(windowH) - margin - barHeight},
                                {width - 2.0f * margin, barHeight})) {
                if (options.iconSheet) {
                    using mdsui::Glyph;
                    const Glyph bottom[] = {Glyph::Vertex,     Glyph::Face,       Glyph::Bone,
                                            Glyph::Rigid,      Glyph::Joint,      Glyph::Projection,
                                            Glyph::Background, Glyph::Quad,       Glyph::FaceCam,
                                            Glyph::MeshClash,  Glyph::RigidContact,
                                            Glyph::Projection, Glyph::Background};
                    const bool lit[] = {false, false, true,  false, false, true, true,
                                        false, false, false, false, false, false};
                    const bool state[] = {false, false, false, false, false, true, true,
                                          false, false, false, false, false, false};
                    for (int i = 0; i < 13; ++i) {
                        if (i > 0)
                            ImGui::SameLine(0.0f, (i == 5 || i == 9 || i == 11)
                                                      ? groupGap + mdsui::Sc(4.0f)
                                                      : mdsui::Sc(4.0f));
                        char id[20];
                        SDL_snprintf(id, sizeof id, "##sheetBottom%d", i);
                        mdsui::IconButton(id, bottom[i], nullptr, lit[i], state[i]);
                    }
                } else {
                    if (!shading) {
                    if (mdsui::IconButton("##showBones", mdsui::Glyph::Bone, "ボーンを表示",
                                          tools.showBones))
                        tools.showBones = !tools.showBones;
                    ImGui::SameLine();
                    if (mdsui::IconButton("##showRigids", mdsui::Glyph::Rigid, "剛体を表示",
                                          tools.showRigids))
                        tools.showRigids = !tools.showRigids;
                    ImGui::SameLine();
                    if (mdsui::IconButton("##showJoints", mdsui::Glyph::Joint, "ジョイントを表示",
                                          tools.showJoints))
                        tools.showJoints = !tools.showJoints;
                    ImGui::SameLine(0.0f, groupGap + mdsui::Sc(4.0f));
                    }
                    // 自由視点のビューの、透視と正投影の切り替え。
                    if (mdsui::IconButton("##projection", mdsui::Glyph::Projection,
                                          camera.ortho ? "正投影" : "パース", !camera.ortho,
                                          !camera.ortho))
                        camera.ortho = !camera.ortho;
                    // 視野角（自由視点のビュー。MMD の「視野角」と同じ 1〜125 度、初期値 30）。
                    // バーの中は文字が明るいので、欄はバーのボタンと同じ暗い地にする。
                    ImGui::SameLine();
                    ImGui::PushStyleColor(ImGuiCol_FrameBg, mdsui::color::kBarItem);
                    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, mdsui::Shade(mdsui::color::kBarItem, 0.12f));
                    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, mdsui::Shade(mdsui::color::kBarItem, 0.2f));
                    ImGui::SetNextItemWidth(mdsui::Sc(92.0f));
                    ImGui::BeginDisabled(camera.ortho);
                    mdsui::SliderFloat("##fov", &camera.fovDegrees, OrbitCamera::kMinFov, OrbitCamera::kMaxFov, "視野角 %.0f°");
                    ImGui::EndDisabled();
                    ImGui::PopStyleColor(3);
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                        ImGui::SetTooltip(camera.ortho ? "視野角（パースのときだけ使う）"
                                                       : "視野角（縦、度）。小さいほど望遠、大きいほど広角。MMD と同じく初期値は 30\n"
                                                         "ダブルクリックで数値を入力。右クリックでコピー・貼り付け・既定に戻す");
                    {
                        static const float kInitialFov = OrbitCamera::kDefaultFov;
                        mdsui::ValueMenu("##fov", &camera.fovDegrees, 1, OrbitCamera::kMinFov, OrbitCamera::kMaxFov, &kInitialFov, true);
                    }
                    camera.fovDegrees = std::round(std::clamp(camera.fovDegrees, OrbitCamera::kMinFov, OrbitCamera::kMaxFov));
                    ImGui::SameLine();
                    if (mdsui::IconButton("##background", mdsui::Glyph::Background,
                                          blackBackground ? "背景：黒" : "背景：白", blackBackground,
                                          blackBackground))
                        blackBackground = !blackBackground;
                    ImGui::SameLine();
                    if (mdsui::IconButton("##quad", mdsui::Glyph::Quad, "4画面", quadView)) {
                        quadView = !quadView;
                        activePane = 0;
                        if (quadView) {
                            // 上・左・後のビューを、モデルが収まる大きさの正投影にする。
                            float low, high;
                            modelHeight(low, high);
                            const float height = std::max(high - low, 1.0f) * 1.25f;
                            for (int i = 1; i < 4; ++i) {
                                OrbitCamera& fixedView = cameras[i];
                                fixedView = OrbitCamera();
                                fixedView.ortho = true;
                                fixedView.pitch = kFixedPitch[i];
                                fixedView.yaw = kFixedYaw[i];
                                fixedView.distance =
                                    height / (2.0f * std::tan(fixedView.FovY() * 0.5f));
                                fixedView.target = focus;
                                fixedView.panY = i == 1 ? 0.0f : (low + high) * 0.5f - focus.y;
                            }
                        }
                    }
                    ImGui::SameLine();
                    if (mdsui::IconButton("##faceCam", mdsui::Glyph::FaceCam,
                                          "顔追従カメラ（モーションはモーフだけ適用）", face.on)) {
                        float center[3], basis[9];
                        if (face.on) {
                            face.on = false;
                            camera = face.saved;
                            session->SetMorphOnly(false);
                            session->Seek(session->Frame()); // いまのフレームのモーションの姿勢へ
                            meshDirty = true;
                        } else if (session->FacePose(center, basis)) { // 頭のボーンが無ければ入らない
                            face.on = true;
                            face.saved = camera;
                            face.haveSmooth = false;
                            std::memset(face.smooth, 0, sizeof face.smooth);
                            session->SetMorphOnly(true);
                            // 頭が画面の 6 割ほどに写る距離。モデルの身長から決める。
                            float low, high;
                            modelHeight(low, high);
                            const float viewHeight = std::max(high - low, 1.0f) * 0.3f;
                            camera.yaw = camera.pitch = camera.panX = camera.panY = 0.0f;
                            camera.distance = viewHeight * 0.5f / std::tan(camera.FovY() * 0.5f);
                            meshDirty = true;
                        }
                    }
                    ImGui::SameLine(0.0f, groupGap + mdsui::Sc(4.0f));
                    if (mdsui::IconButton("##meshClash", mdsui::Glyph::MeshClash, "メッシュの干渉を表示",
                                          clashMesh)) {
                        clashMesh = !clashMesh;
                        clashDirty = true;
                    }
                    ImGui::SameLine();
                    if (mdsui::IconButton("##rigidContact", mdsui::Glyph::RigidContact,
                                          "剛体の接触を表示", clashContact)) {
                        clashContact = !clashContact;
                        clashDirty = true;
                    }
                    if (clashMesh || clashContact) {
                        // 数は、絵を見なくても合否を言えるように出す（Win32 版はボタンの上に出す）。
                        char counts[64] = "";
                        if (clashMesh && clashContact)
                            SDL_snprintf(counts, sizeof counts, "交差 %d  接触 %d", clash.hitCount,
                                         clash.contactPairs);
                        else if (clashMesh)
                            SDL_snprintf(counts, sizeof counts, "交差 %d", clash.hitCount);
                        else
                            SDL_snprintf(counts, sizeof counts, "接触 %d", clash.contactPairs);
                        ImGui::SameLine();
                        ImGui::AlignTextToFramePadding();
                        ImGui::TextUnformatted(counts);
                    }
                    ImGui::SameLine(0.0f, groupGap + mdsui::Sc(4.0f));
                    if (mdsui::PillButton("輪郭線", {0.0f, mdsui::Sc(28.0f)}, Pill::Bar, drawEdges))
                        drawEdges = !drawEdges;
                    ImGui::SameLine();
                    if (mdsui::PillButton("地面の影", {0.0f, mdsui::Sc(28.0f)}, Pill::Bar,
                                          drawGroundShadow))
                        drawGroundShadow = !drawGroundShadow;
                    ImGui::SameLine();
                    if (mdsui::PillButton("セルフシャドウ", {0.0f, mdsui::Sc(28.0f)}, Pill::Bar, selfShadow.On())) {
                        selfShadow.Toggle();
                        selfShadowDirty = true;
                    }
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("物どうしの落ち影（MMD のセルフシャドウ）。モードと影範囲は、シェーディングの「照明」にある");

                    if (!shading) {
                    // 表示モード（通常・ワイヤー・ウェイト）。
                    // バーの中は文字が明るい色なので、欄はバーのボタンと同じ暗い地にし、開いた一覧の中はふつうの文字色に戻す。
                    const auto barCombo = [](const char* id, const char* preview, ImGuiComboFlags flags = 0) {
                        ImGui::PushStyleColor(ImGuiCol_FrameBg, mdsui::color::kBarItem);
                        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, mdsui::Shade(mdsui::color::kBarItem, 0.12f));
                        ImGui::PushStyleColor(ImGuiCol_Button, mdsui::color::kBarItem);
                        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, mdsui::Shade(mdsui::color::kBarItem, 0.12f));
                        const bool open = ImGui::BeginCombo(id, preview, flags);
                        ImGui::PopStyleColor(4);
                        if (open)
                            ImGui::PushStyleColor(ImGuiCol_Text, mdsui::color::kInk);
                        return open;
                    };
                    const auto barComboEnd = [] {
                        ImGui::PopStyleColor();
                        ImGui::EndCombo();
                    };
                    ImGui::SameLine(0.0f, groupGap);
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted("表示");
                    ImGui::SameLine();
                    ImGui::SetNextItemWidth(mdsui::Sc(96.0f));
                    if (barCombo("##viewMode", kViewModeNames[viewMode])) {
                        for (int mode = 0; mode < kViewModeCount; ++mode)
                            if (mdsui::ListRow(kViewModeNames[mode], mode == viewMode)) {
                                viewMode = mode;
                                ImGui::CloseCurrentPopup();
                            }
                        barComboEnd();
                    }
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("通常: いつもの見た目\nワイヤー: 面の辺を線で重ねる（見えている面だけ）\n"
                                          "ウェイト: 選んだボーンの重みを色で出す（0 青・0.5 緑・1 赤）。面の辺も重ねる\n"
                                          "隠した材質には出さない。シェーディングの画面では、いつも通常");
                    {
                        float number = static_cast<float>(viewMode);
                        if (mdsui::ValueMenu("##viewMode", &number, 1, 0.0f, kViewModeCount - 1.0f, nullptr, false))
                            viewMode = std::clamp(static_cast<int>(number + 0.5f), 0, kViewModeCount - 1);
                    }
                    if (viewMode == kViewWeight) {
                        // 重みを見るのは、ボーンの一覧（か 3D ビュー）で選んでいるボーン。名前だけを出す。
                        ImGui::SameLine();
                        ImGui::AlignTextToFramePadding();
                        if (selectedBone >= 0 && selectedBone < static_cast<int>(boneNames.size()))
                            ImGui::TextUnformatted(boneNames[static_cast<std::size_t>(selectedBone)].c_str());
                        else
                            ImGui::TextDisabled("ボーンを選ぶと重みが出ます");
                        if (skin.vertexCount != static_cast<int>(mesh.vertexCount)) {
                            ImGui::SameLine();
                            ImGui::AlignTextToFramePadding();
                            ImGui::TextDisabled("%s", skin.vertexCount == 0 ? "重みを読めません" : "頂点の数が合いません");
                        }
                    }
                    // 剛体グループのボタンは「剛体グループ」のカードへ移した。ここではカードの出し入れだけ。
                    ImGui::SameLine(0.0f, groupGap + mdsui::Sc(4.0f));
                    if (mdsui::PillButton("グループ###groupCard", {0.0f, mdsui::Sc(28.0f)}, Pill::Bar,
                                          dock.Shown(kCardGroup)))
                        dock.SetShown(kCardGroup, !dock.Shown(kCardGroup));
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("剛体グループのパネル（表示／非表示）");
                    }
                }
                char info[320];
                char watching[160] = "";
                // 知らせ（保存の結果など）は 3D ビューの左下に出す（ここに出すと、幅が足りないとき
                // 右寄せの文字がボタンに重なって読めない）。
                if (options.watch)
                    SDL_snprintf(watching, sizeof watching, "見張り中（読み直し %d 回）   ", reloads);
                SDL_snprintf(info, sizeof info, "%s%s  x%d  %.0f fps  ", watching,
                             SDL_GetGPUDeviceDriver(r.device), 1 << static_cast<int>(r.samples),
                             io.Framerate);
                // 右端に寄せる。ボタンの後ろに入りきらなければ短くし（見張り＋fps → fps）、
                // それでも入らなければ出さない（ボタンに重ねない）。
                const float usedRight = ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x + mdsui::Sc(12.0f);
                const auto fits = [&] {
                    return ImGui::GetWindowWidth() - ImGui::CalcTextSize(info).x - mdsui::Sc(8.0f) >= usedRight;
                };
                if (!fits())
                    SDL_snprintf(info, sizeof info, "%s%.0f fps  ", watching, io.Framerate);
                if (!fits())
                    SDL_snprintf(info, sizeof info, "%.0f fps  ", io.Framerate);
                if (fits()) {
                    ImGui::SameLine(ImGui::GetWindowWidth() - ImGui::CalcTextSize(info).x - mdsui::Sc(8.0f));
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted(info);
                }
            }
            mdsui::EndBar();

            // ---- シークバー: つまみを動かすと再生を止めて、そのフレーム（コマ）へ移る ----
            // 離したあともそのフレームで止まったまま。再生を押すと、そこから続ける。
            if (seekRow) {
            if (mdsui::BeginBar("##seek", {viewPos.x, viewPos.y + viewSize.y + gap}, {viewSize.x, barHeight})) {
                const int end = session->MotionEndFrame(); // モーションが無ければ 0
                static float seekFrame = 0.0f;
                static bool seekActive = false;
                if (!seekActive) // 動かしていない間は、いまのフレームを映す
                    seekFrame = static_cast<float>(std::clamp(session->Frame(), 0, std::max(end, 0)));
                char endText[32];
                SDL_snprintf(endText, sizeof endText, "/ %d", end);
                ImGui::BeginDisabled(end <= 0);
                ImGui::PushStyleColor(ImGuiCol_FrameBg, mdsui::color::kBarItem);
                ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, mdsui::Shade(mdsui::color::kBarItem, 0.12f));
                ImGui::PushStyleColor(ImGuiCol_FrameBgActive, mdsui::Shade(mdsui::color::kBarItem, 0.2f));
                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(endText).x -
                                        mdsui::Sc(12.0f));
                bool seek = mdsui::SliderFloat("##seekbar", &seekFrame, 0.0f,
                                               static_cast<float>(std::max(end, 1)), "フレーム %.0f");
                seekActive = ImGui::IsItemActive();
                if (ImGui::IsItemActivated())
                    playing = false; // つかんだ時点で止める
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("引いてフレームへ移る（再生は止まる）\n"
                                      "ダブルクリックで数値を入力。右クリックでコピー・貼り付け・先頭に戻す");
                {
                    static const float kFirst = 0.0f;
                    seek |= mdsui::ValueMenu("##seekbar", &seekFrame, 1, 0.0f,
                                             static_cast<float>(std::max(end, 1)), &kFirst, true);
                }
                ImGui::PopStyleColor(3);
                const int target = std::clamp(static_cast<int>(std::lround(seekFrame)), 0, std::max(end, 0));
                if (seek && end > 0 && target != session->Frame()) {
                    playing = false;
                    session->Seek(target);
                }
                ImGui::SameLine();
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(endText);
                ImGui::EndDisabled();
            }
            mdsui::EndBar();
            }

            // カードを落とした・列の幅を変えたフレームに、配置を保存する。
            if (activeDock.Finish() && !dockFile.empty()) {
                const std::string text = shading ? shadingPanel.Format() : dock.Layout().Format();
                const std::string& file = shading ? shadingDockFile : dockFile;
                if (!SDL_SaveFile(file.c_str(), text.data(), text.size()))
                    SDL_Log("配置を保存できない: %s", SDL_GetError());
            }
            shading = nextShading;
        }
        // プリファレンス（配色を 1 色ずつ・大きさと文字）。変えたものはその場で反映し、ここで保存する。
        if (options.showUi) {
            const mdsviewer::PreferencesChange changed =
                preferences.Draw(themes, currentTheme, uiSettings, effectPaths, launchPaths, r.window);
            if (changed.effects) {
                // 保存して、いまのモデルの ray-mmd・AlternativeFull の場所を替える（モデルのファイルは書かない）。
                saveText(effectPathsFile, mdsviewer::FormatEffectPaths(effectPaths));
                const std::string model = session->ModelPath();
                rayLook.root = mdsviewer::ChooseRoot(launchPaths.ray, effectPaths.ray,
                                                     mdsviewer::ParseRayLook(loadText(mdsviewer::RayPathFor(model))).root);
                const std::string savedAlt = mdsviewer::ParseAltLook(loadText(mdsviewer::AltPathFor(model))).root;
                altLook.root = mdsviewer::ChooseRoot(launchPaths.alt, effectPaths.alt, savedAlt.empty() ? loadText(altRootFile) : savedAlt);
            }
            if (changed.themes)
                saveText(themesFile, themes.FormatUser());
            if (changed.current)
                useTheme(currentTheme);
            if (changed.settings)
                uiSettingsDirty = true;
            if (selfShadowDirty && !ImGui::IsAnyItemActive()) { // スライダーを放してから書く
                saveText(selfShadowFile, selfShadow.Format());
                selfShadowDirty = false;
            }
            if (uiSettingsDirty && !ImGui::IsAnyItemActive()) { // スライダーを放してから書く
                saveText(uiSettingsFile, mdsviewer::Format(uiSettings));
                uiSettingsDirty = false;
            }
        }
        ImGui::Render();
        profile.Mark("ui");

        SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(r.device);
        SDL_GPUTexture* swapchain = nullptr;
        Uint32 width = 0, height = 0;
        if (capture) {
            int w = 0, h = 0;
            SDL_GetWindowSizeInPixels(r.window, &w, &h);
            width = static_cast<Uint32>(w);
            height = static_cast<Uint32>(h);
        } else if (mdsviewer::HangWatchMark("wait for the window's swapchain"),
                   !SDL_WaitAndAcquireGPUSwapchainTexture(cmd, r.window, &swapchain, &width,
                                                          &height) ||
                   swapchain == nullptr) {
            SDL_CancelGPUCommandBuffer(cmd); // 最小化中など
            SDL_Delay(16);
            continue;
        }
        profile.Mark("wait");
        UploadVertices(r, cmd, mesh);
        const float black[3] = {0.0f, 0.0f, 0.0f};
        const bool customBackground =
            options.background[0] + options.background[1] + options.background[2] > 0.0f;
        const float* background =
            blackBackground ? black : (customBackground ? options.background : lightBackground);
        SceneView sceneViews[4];
        std::vector<mdsviewer::GridVertex> grid;
        for (int i = 0; i < paneCount; ++i) {
            sceneViews[i] = {panes[i].x, panes[i].y, panes[i].w, panes[i].h, paneView(i)};
            if (i == 0 && drawGroundGrid && panes[0].h >= 1.0f && !camera.fixed) {
                // 自由視点のビュー: MMD 本体と同じ地面の格子と軸。
                const OrbitCamera::View& view = sceneViews[0].view;
                const Vec3 forward = Cross(view.right, view.up); // 左手系: 右 × 上 = 奥
                mdsviewer::GroundGridRequest request;
                const float eye[3] = {view.eye.x, view.eye.y, view.eye.z};
                const float ahead[3] = {forward.x, forward.y, forward.z};
                std::memcpy(request.eye, eye, sizeof eye);
                std::memcpy(request.forward, ahead, sizeof ahead);
                request.ortho = camera.ortho;
                request.unitsPerPixel = camera.ortho
                                            ? camera.VisibleHeight() / panes[0].h
                                            : 2.0f * std::tan(camera.FovY() * 0.5f) / panes[0].h;
                request.pixels = std::max(1.0f, mdsui::Sc(1.0f));
                const std::vector<mdsviewer::GridVertex> part = mdsviewer::BuildGroundGrid(request);
                sceneViews[0].gridFirst = static_cast<Uint32>(grid.size());
                sceneViews[0].gridCount = static_cast<Uint32>(part.size());
                grid.insert(grid.end(), part.begin(), part.end());
            }
            // 上・左・後のビューで、向きを変えていない間だけ、その面に平行な方眼を敷く。
            const OrbitCamera& fixedView = cameras[i];
            if (i == 0 || !fixedView.ortho || fixedView.pitch != kFixedPitch[i] ||
                fixedView.yaw != kFixedYaw[i] || panes[i].h < 1.0f)
                continue;
            mdsviewer::OrthoGridRequest request;
            request.view = i;
            request.focus[0] = fixedView.target.x;
            request.focus[1] = fixedView.target.y;
            request.focus[2] = fixedView.target.z;
            request.offsetRight = fixedView.panX;
            request.offsetUp = fixedView.panY;
            request.halfHeight = fixedView.VisibleHeight() * 0.5f;
            request.halfWidth = request.halfHeight * panes[i].w / panes[i].h;
            request.lineWidth = fixedView.VisibleHeight() / panes[i].h; // 画面で 1 画素
            request.blackBackground = blackBackground;
            const std::vector<mdsviewer::GridVertex> part = mdsviewer::BuildOrthoGrid(request);
            if (grid.size() + part.size() > Renderer::kGridCapacity)
                continue; // 入りきらないぶんは描かない
            sceneViews[i].gridFirst = static_cast<Uint32>(grid.size());
            sceneViews[i].gridCount = static_cast<Uint32>(part.size());
            grid.insert(grid.end(), part.begin(), part.end());
        }
        UploadGrid(r, cmd, grid);
        // ray モード: 空（フォルダか名前）が変わっていたら、画像を読み直す。入力の途中では読まない。
        rayDraw.env = nullptr;
        if (rayLook.enabled && !rayLook.root.empty()) {
            const std::string key = rayLook.root + "|" + rayLook.sky;
            if (key != rayLoadedKey && !ImGui::IsAnyItemActive()) {
                rayLoadedKey = key;
                std::string why;
                rayMessage = mdsviewer::LoadRayEnv(r.device, rayLook.root, rayLook.sky, rayEnv, why)
                                 ? std::string()
                                 : "空の画像を読めません: " + why;
                if (!rayMessage.empty())
                    SDL_Log("ray モード: %s", rayMessage.c_str());
            }
            if (rayEnv.Ready()) {
                rayDraw.env = &rayEnv;
                rayDraw.scene = rayLook.scene;
                rayDraw.groups = &rayLook;
                rayDraw.look = &look;
                rayDraw.textures = &textures;
                ReadHead(*session, boneNames, mdsviewer::kSdfBone, rayDraw.head);
                rayDraw.modelPath = session->ModelPath();
            }
        }
        altDraw.alt = &altLook;
        altDraw.look = &look;
        altDraw.textures = &textures;
        altDraw.modelPath = session->ModelPath();
        {
            float bone[4][4] = {};
            ReadHead(*session, boneNames, "DSOffset", bone);
            std::memcpy(altDraw.dropBone, bone[3], sizeof altDraw.dropBone);
        }
        altDraw.heads.assign(altLook.groups.size(), LookResources{});
        for (std::size_t g = 0; g < altLook.groups.size(); ++g)
            if (!altLook.groups[g].text[mdsviewer::kAltSdf].empty())
                ReadHead(*session, boneNames, mdsviewer::AltSdfBone(altLook.groups[g]), altDraw.heads[g].head);
        // ウェイト表示: ボーンの一覧で選んでいるボーンの重み。ボーンか重みが替わったら色を送り直す（選んでいなければ全部青）。
        const int weightBone = selectedBone;
        const bool weightView = viewMode == kViewWeight && !shading && skin.vertexCount == static_cast<int>(mesh.vertexCount) &&
                                skin.vertexCount != 0;
        if (weightView && (!r.weightReady || weightUploaded != weightBone || weightUploadedSerial != skinSerial)) {
            const std::vector<float> weights = mdsviewer::BoneWeights(skin, weightBone);
            std::vector<float> rgba(weights.size() * 4, 1.0f);
            for (std::size_t i = 0; i < weights.size(); ++i)
                mdsviewer::WeightColor(weights[i], &rgba[i * 4]);
            UploadWeightColors(r, cmd, rgba);
            weightUploaded = weightBone;
            weightUploadedSerial = skinSerial;
        }
        // ワイヤーフレームの線の色（メインの画面だけ）。暗い背景では明るい線、明るい背景では暗い線。
        const bool darkBackground = background[0] + background[1] + background[2] < 1.5f;
        const float wireColor[4] = {darkBackground ? 0.85f : 0.05f, darkBackground ? 0.88f : 0.06f, darkBackground ? 0.92f : 0.09f,
                                    darkBackground ? 0.45f : 0.40f};
        DrawModel(r, cmd, mesh, sceneViews, paneCount, background, drawEdges, drawGroundShadow, look,
                  LoadLookImages(look, *session, boneNames, morphNames, textures), static_cast<float>(session->Frame()) / 30.0f,
                  Vec3{light.Direction().x, light.Direction().y, light.Direction().z}, selfShadow,
                  Vec3{light.MmdValues().x, light.MmdValues().y, light.MmdValues().z},
                  rayDraw.env != nullptr ? &rayDraw : nullptr, altLook.enabled ? &altDraw : nullptr,
                  viewMode != kViewNormal && !shading ? wireColor : nullptr, weightView);
        // パネルを出すときは画面全体の絵、出さないときは 3D の絵をそのまま使う。
        SDL_GPUTexture* finalTexture = r.color;
        Uint32 finalW = r.width, finalH = r.height;
        if (panels) {
            DrawGui(r, cmd);
            finalTexture = r.ui;
            finalW = r.uiWidth;
            finalH = r.uiHeight;
        }
        if (swapchain != nullptr) {
            SDL_GPUBlitInfo blit{};
            blit.source.texture = finalTexture;
            blit.source.w = finalW;
            blit.source.h = finalH;
            blit.destination.texture = swapchain;
            blit.destination.w = width;
            blit.destination.h = height;
            blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
            blit.filter = SDL_GPU_FILTER_NEAREST;
            SDL_BlitGPUTexture(cmd, &blit);
        }
        profile.Mark("record");
        mdsviewer::HangWatchMark("submit to the GPU");
        if (!SDL_SubmitGPUCommandBuffer(cmd)) {
            Fail("描画の送信");
            exitCode = 1;
            break;
        }
        profile.Mark("submit");
        if (swapchain != nullptr && options.quitAfter > 0 && ++presented >= options.quitAfter) {
            if (!options.screenshot.empty())
                SaveScreenshot(r, options.screenshot, finalTexture, finalW, finalH);
            std::printf("presented=%d frame=%d driver=%s size=%ux%u\n", presented,
                        session->Frame(), SDL_GetGPUDeviceDriver(r.device), r.width, r.height);
            running = false;
        }

        // ImGui の窓は大きさが決まるまで最初の数回は描かれないので、少し回してから保存する。
        if (capture && ++capturePasses >=
                           3 + options.testReloads + static_cast<int>(options.mouseScript.size())) {
            exitCode =
                SaveScreenshot(r, options.screenshot, finalTexture, finalW, finalH) ? 0 : 1;
            std::printf("textures=%d failed=%d\n", textures.LoadedCount(),
                        static_cast<int>(textures.Failures().size()));
            std::printf("frame=%d vertices=%d materials=%d driver=%s size=%ux%u\n",
                        session->Frame(), static_cast<int>(mesh.vertexCount),
                        static_cast<int>(mesh.materials.size()),
                        SDL_GetGPUDeviceDriver(r.device), finalW, finalH);
            running = false;
        }
    }

    SDL_Log("closing (exit code %d)", exitCode);
    mdsviewer::StopHangWatch();
    SDL_WaitForGPUIdle(r.device);
    textureCache.reset();
    ImGui_ImplSDL3_Shutdown();
    ImGui_ImplSDLGPU3_Shutdown();
    ImGui::DestroyContext();
    SDL_ReleaseWindowFromGPUDevice(r.device, r.window);
    SDL_DestroyGPUDevice(r.device);
    SDL_DestroyWindow(r.window);
    SDL_Quit();
    return exitCode;
}

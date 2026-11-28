// ===========================================================================
// SimSession の実体。コアの初期化の手順は probe/sim_probe.cpp と同じ
// （あちらは本物のコアとの突き合わせ用に、手順をそのまま見える形で残している）。
// ===========================================================================
#include "sim_session.hpp"

#include <Windows.h>
#include <d3d9.h>

#include "btBulletDynamicsCommon.h"

#include "core_read.hpp"
#include "cpu_device.hpp"
#include "d3dx_math.hpp"
#include "pmx_check.hpp"
#include "vmd_check.hpp"
#include "../../src/main/viewer_clash.hpp" // 干渉の判定（Win32 版のビューアと同じもの）
#include "humanoid_motion.hpp"                // .bvh などを VMD のキーにする
#include "mikudancestudio/charset_conv.hpp"
#include "mikudancestudio/globals.hpp"
#include "mikudancestudio/mmd_app.hpp"
#include "mikudancestudio/model.hpp"
#include "mikudancestudio/physics_scene.hpp"
#include "mikudancestudio/ported_funcs.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <new>
#include <string>
#if defined(_MSC_VER)
#include <process.h> // _getpid
#else
#include <unistd.h> // getpid
#endif

using namespace mikudancestudio;

namespace mdssim {

namespace {

unsigned long CurrentProcessId() {
#if defined(_MSC_VER)
    return static_cast<unsigned long>(::_getpid()); // Windows.h は差し替え版なので、CRT のほうを使う
#else
    return static_cast<unsigned long>(::getpid());
#endif
}

template <typename Key> Key* NewZeroedTrack() {
    constexpr std::size_t bytes = mdl::kTimelineKeyCapacity * sizeof(Key);
    auto* p = static_cast<Key*>(::operator new(bytes));
    std::memset(p, 0, bytes);
    return p;
}

// コアはパスの区切りを \ だと決めている（モデルのフォルダを \ で切り出す）。
// / で渡されたものは \ に直して渡す。ファイルを開く側（compat_crt.cpp の
// mds_utf8_path）が、Windows 以外では / に戻す。
std::vector<wchar_t> Widen(const std::string& utf8) {
    std::vector<wchar_t> wide(utf8.size() + 1);
    if (!utf8.empty())
        MultiByteToWideChar(65001, 0, utf8.c_str(), -1, wide.data(),
                            static_cast<int>(wide.size()));
    for (wchar_t& c : wide)
        if (c == L'/')
            c = L'\\';
    return wide;
}

std::string Narrow(const wchar_t* wide) {
    std::size_t length = 0;
    while (wide[length] != 0)
        ++length;
    if (length == 0)
        return {};
    std::string out(length * 3, '\0');
    const int n = WideCharToMultiByte(65001, 0, wide, static_cast<int>(length), out.data(),
                                      static_cast<int>(out.size()), nullptr, nullptr);
    out.resize(n > 0 ? static_cast<std::size_t>(n) : 0);
    return out;
}

bool HasMarker(const wchar_t* path, const wchar_t* lower, const wchar_t* upper) {
    return wcsstr(path, lower) != nullptr || wcsstr(path, upper) != nullptr;
}

// 本家の材質ごとのテクスチャの選び方（src/render/model_renderers.cpp の
// ConfigureMaterialStages と ToonTexture）を、描画側が使いやすい形に直す。
void FillTextures(MMDApp* app, const mdl::ModelRecord* model,
                  const mdl::ModelMaterialRecord& source, MeshMaterial& out) {
    const bool pmx = model->physicsMode == 2;
    const wchar_t* mainPath = source.texturePath;
    const wchar_t* spherePath = source.spherePath;
    out.sphereMode = SphereMode::None;
    if (pmx) {
        out.texturePath = Narrow(mainPath);
        if (spherePath[0] != 0 && source.sphereMode >= 1 && source.sphereMode <= 3) {
            out.spherePath = Narrow(spherePath);
            out.sphereMode = static_cast<SphereMode>(source.sphereMode);
        }
    } else {
        // PMD: 名前に .sph / .spa が入っている主テクスチャはスフィアとして使われる。
        const bool mainIsMultiply = HasMarker(mainPath, L".sph", L".SPH");
        const bool mainIsAdd = HasMarker(mainPath, L".spa", L".SPA");
        if (mainIsMultiply || mainIsAdd) {
            // 主がスフィアで、別にスフィア欄もあるモデルは 2 枚重ねになるが、ここでは主だけ。
            out.spherePath = Narrow(mainPath);
            out.sphereMode = mainIsMultiply ? SphereMode::Multiply : SphereMode::Add;
        } else {
            out.texturePath = Narrow(mainPath);
            if (spherePath[0] != 0) {
                out.spherePath = Narrow(spherePath);
                out.sphereMode = HasMarker(spherePath, L".sph", L".SPH") ? SphereMode::Multiply
                                                                         : SphereMode::Add;
            }
        }
    }

    // トゥーン: -1 は共有の 0 番。0〜9 で名前が標準の toonNN.bmp なら共有の N+1 番。
    // それ以外は、PMX なら材質のトゥーンのパス、PMD ならモデルのフォルダ＋その名前。
    const int index = static_cast<std::int8_t>(source.toonReference);
    out.sharedToon = -1;
    if (index == -1) {
        out.sharedToon = 0;
        return;
    }
    if (index >= 0 && index < 10) {
        char standard[16];
        std::snprintf(standard, sizeof standard, "toon%02d.bmp", index + 1);
        if (std::strcmp(model->pmdToonFileNames[index], standard) == 0) {
            out.sharedToon = index + 1;
            return;
        }
    }
    if (pmx) {
        out.toonPath = Narrow(source.toonPath);
    } else if (index >= 0 && index < 10) {
        wchar_t converted[256] = {};
        wchar_t path[512] = {};
        ConvertAnsiToWide(app->Renderer(), model->pmdToonFileNames[index], converted, 0x100);
        swprintf_s(path, 512, L"%s%s", model->modelDirectory, converted);
        out.toonPath = Narrow(path);
    } else {
        out.sharedToon = 0;
    }
}

const float kIdentity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

} // namespace

namespace {
void (*g_trace)(const char*) = nullptr;
void Trace(const char* step) {
    if (g_trace != nullptr)
        g_trace(step);
}
} // namespace

void SimSession::SetTrace(void (*sink)(const char* step)) { g_trace = sink; }

struct SimSession::Impl {
    MMDApp* app = nullptr;
    mdl::ModelRecord* model = nullptr;
    int frame = 0;
    std::string modelPath, motionPath; // 読み直し用に覚えておく
    bool motionLoaded = false;         // 最後の読み直しで、モーションが読めたか
    // 画面から決めた IK の入り切り（-1 = 決めていない＝モーションのキーに従う、0 = 切、1 = 入）。
    std::vector<signed char> ikOverride;

    // 元に戻す用の控え: 全部のボーンの移動・回転と「手で編集した」印。
    struct Pose {
        std::vector<float> trans, quat;
        std::vector<unsigned char> edited;
        int frame = 0;
    };
    std::vector<Pose> undo, redo;
    bool Capture(Pose& out) const {
        if (model == nullptr || model->boneTable == nullptr || model->boneCount == 0)
            return false;
        const std::size_t n = model->boneCount;
        out.trans.resize(n * 3);
        out.quat.resize(n * 4);
        out.edited.assign(n, 0);
        out.frame = frame;
        for (std::size_t i = 0; i < n; ++i) {
            const mdl::BoneRecord& b = model->boneTable[i];
            std::memcpy(&out.trans[i * 3], b.trans, 3 * sizeof(float));
            std::memcpy(&out.quat[i * 4], b.rotQuat, 4 * sizeof(float));
            if (model->bonePhysicsState != nullptr)
                out.edited[i] = model->bonePhysicsState[i];
        }
        return true;
    }
    bool Apply(const Pose& pose) {
        if (model == nullptr || model->boneTable == nullptr ||
            pose.trans.size() != static_cast<std::size_t>(model->boneCount) * 3)
            return false; // 読み直してボーンの数が変わった控えは使わない
        for (std::size_t i = 0; i < model->boneCount; ++i) {
            mdl::BoneRecord& b = model->boneTable[i];
            std::memcpy(b.trans, &pose.trans[i * 3], 3 * sizeof(float));
            std::memcpy(b.rotQuat, &pose.quat[i * 4], 4 * sizeof(float));
            if (model->bonePhysicsState != nullptr)
                model->bonePhysicsState[i] = pose.edited[i];
        }
        return true;
    }
    void ZeroPose() {
        for (std::uint32_t i = 0; i < model->boneCount && model->boneTable != nullptr; ++i) {
            mdl::BoneRecord& b = model->boneTable[i];
            b.trans[0] = b.trans[1] = b.trans[2] = 0.0f;
            b.rotQuat[0] = b.rotQuat[1] = b.rotQuat[2] = 0.0f;
            b.rotQuat[3] = 1.0f;
            if (model->bonePhysicsState != nullptr)
                model->bonePhysicsState[i] = 0;
        }
    }
    int FindBone(const char* sjisName) const {
        for (std::uint32_t i = 0; i < model->boneCount; ++i)
            if (std::strcmp(model->boneTable[i].name, sjisName) == 0)
                return static_cast<int>(i);
        return -1;
    }

    // 干渉を調べるための、モデルごとに 1 回だけ作るもの。
    struct ClashCache {
        const void* model = nullptr;
        std::vector<std::uint32_t> indices;
        std::vector<viewerclash::Influence> influence;
        std::vector<unsigned char> physicsVertex;
    };
    mutable ClashCache clash;

    // 画面から決めたモーフの値（負 = 決めていない＝モーションに従う）。
    std::vector<float> morphOverride;
    // 画面で値を決める直前の値（モーションが書いた値）。外したとき、その場でこれに戻す。
    // コアがモーフの値を書き直すのは進めたときだけなので、止めたままだと決めた値が残ってしまう。
    std::vector<float> morphBase;

    void ApplyMorphOverride() {
        if (model == nullptr || model->morphs == nullptr)
            return;
        for (std::size_t i = 0; i < morphOverride.size() && i < model->morphCount; ++i)
            if (morphOverride[i] >= 0.0f)
                model->morphs[i].value = morphOverride[i];
    }

    void ApplyIkOverride() {
        if (model == nullptr || model->ikChains == nullptr)
            return;
        for (std::size_t i = 0; i < ikOverride.size() && i < model->ikChainCount; ++i)
            if (ikOverride[i] >= 0)
                model->ikChains[i].enabled = static_cast<std::uint8_t>(ikOverride[i]);
    }
};

SimSession::SimSession() : impl_(new Impl) {}

// コアの後始末（ShutdownCleanup）は窓や音声まで触るので、ここでは呼ばない。
// プロセスの終わりまで生かしておく前提。
SimSession::~SimSession() = default;

std::unique_ptr<SimSession> SimSession::Create() {
    if (g_Block != nullptr)
        return nullptr; // 2 つ目は作れない
    std::unique_ptr<SimSession> session(new SimSession());

    MMDApp* app = new MMDApp();
    g_Block = app;
    app->state = MMDAppState{};
    app->InitDefaults();
    session->impl_->app = app;

    auto* renderer = static_cast<D3DRenderer*>(::operator new(sizeof(D3DRenderer)));
    std::memset(renderer, 0, sizeof(D3DRenderer));
    app->Renderer() = renderer;

    auto* physics = static_cast<PhysicsScene*>(::operator new(sizeof(PhysicsScene)));
    std::memset(physics, 0, sizeof(PhysicsScene));
    PhysicsSceneInit(physics);
    app->Physics() = physics;

    app->Hwnd() = nullptr;
    renderer->device = new CpuDevice();
    renderer->screenWidth = renderer->screenHeight = 64;
    renderer->aspectRatio = 1.0f;
    app->RenderWidth() = app->RenderHeight() = 64;
    if (!SceneConstruct(physics, renderer))
        return nullptr;

    app->CameraFov() = 30.0f;
    app->CameraKeys() = NewZeroedTrack<mdl::CameraKey>();
    app->LightKeys() = NewZeroedTrack<mdl::LightKey>();
    app->ShadowKeys() = NewZeroedTrack<mdl::SelfShadowKey>();
    app->GravityKeys() = NewZeroedTrack<mdl::GravityKey>();

    // ResetAppState のうち、物理に効くところだけ。
    app->GravityMagnitude() = 9.8000002f;
    app->PlaybackPhysicsMode() = 2;
    app->state.gravityNoiseTimer = 0.0f;
    app->GravityNoiseEnabled() = 0;
    app->GravityNoise() = 10;
    app->GravityDirection()[0] = 0.0f;
    app->GravityDirection()[1] = -1.0f;
    app->GravityDirection()[2] = 0.0f;
    app->Physics()->world->setGravity(btVector3(0.0f, -98.0f, 0.0f));
    app->CameraParentModel() = -1;
    app->GravityKeys()[0].acceleration = 9.8f;
    app->GravityKeys()[0].direction[1] = -1.0f;
    return session;
}

bool SimSession::LoadModel(const std::string& pmxPath) {
    MMDApp* app = impl_->app;
    if (impl_->model != nullptr)
        return false; // 読み直しは Reload で
    impl_->modelPath = pmxPath;
    impl_->motionPath.clear();
    // コアの PMX 読み込みは、途中で切れたファイルで落ちる。渡す前に最後までたどれるか確かめる。
    Trace("session: load: check the file");
    if (CheckPmxFile(pmxPath) == PmxCheck::Truncated)
        return false;
    Trace("session: load: core loader");
    auto* model = static_cast<mdl::ModelRecord*>(::operator new(mdl::kSize));
    std::memset(model, 0, mdl::kSize);
    ModelInitDefaults(model);
    app->ModelSlot(0) = model;
    const std::vector<wchar_t> path = Widen(pmxPath);
    // 表示枠が 2 つに満たない PMX は、コアが表の外に書いてヒープを壊す。読む中身に空の枠を
    // 足してから渡す（ファイルは変えない。pmx_check.hpp の PadPmxDisplayFrames）。
    mdscoreio::SetFixup([](std::vector<char>& data) {
        if (PadPmxDisplayFrames(data))
            Trace("session: load: added empty display frames (the file has fewer than 2)");
    });
    const bool loaded = ModelLoadPMD(model, nullptr, path.data(), app->Renderer(), 1, 0,
                                     app->EnglishUI(), app->Physics(), app->PathWorkspace());
    mdscoreio::SetFixup(nullptr);
    if (!loaded) {
        ModelDispose(model);
        ::operator delete(model);
        app->ModelSlot(0) = nullptr;
        return false;
    }
    Trace("session: load: core loader done");
    app->SetSelectedModelSlot(0);
    impl_->model = model;
    app->CameraMode() = 0;
    app->EditMode() = ViewportEditMode::Bone;

    // 録画と同じ固定刻み（1/30 秒）で進める（playback_catchup.cpp の frame-step mode）。
    app->PlaybackStartSeconds() = 0.0f;
    app->PlaybackCursorSeconds() = 0.0f;
    app->PlaybackActive() = 1;
    UpdateBoneFrames(app);
    app->FrameStepPlayback() = 1;
    app->AviRecordFps() = 30.0f;
    app->AviRecordStartFrame() = 0;
    app->AviRecordEndFrame() = 0x3FFFFFFF;
    app->state.recordedFrameCount = 0;
    app->state.aviStereoOutput = 1; // 録画窓の文字更新を飛ばす
    app->state.deltaTime = 1.0f / 30.0f;

    const float defaultEye[3] = {0.0f, 10.0f, -45.0f};
    UpdateMesh(defaultEye); // 最初の姿勢を頂点に書く
    return true;
}

namespace {
std::string NameToUtf8(const char* sjis); // 下で定義

// 人型のモーション（.bvh など）を、このモデルの骨に合わせた VMD にして一時ファイルに書く。
bool WriteHumanoidAsVmd(const mdl::ModelRecord& model, const std::string& path,
                        std::filesystem::path* vmdOut) {
    mdsmotion::HumanoidClip clip;
    std::string error;
    if (!mdsmotion::ReadHumanoidMotion(path, &clip, &error)) {
        Trace(("session: humanoid: " + error).c_str());
        return false;
    }
    const auto raw = [](const char* name, std::size_t width) {
        return std::string(name, strnlen(name, width));
    };
    std::vector<mdsmotion::TargetBone> bones;
    for (std::uint32_t i = 0; i < model.boneCount; ++i) {
        const mdl::BoneRecord& b = model.boneTable[i];
        mdsmotion::TargetBone t;
        t.name = NameToUtf8(b.name);
        t.rawName = raw(b.name, sizeof(b.name));
        t.parent = b.parent >= 0 && b.parent < static_cast<int>(model.boneCount) ? b.parent : -1;
        t.position = {b.position[0], b.position[1], b.position[2]};
        bones.push_back(std::move(t));
    }
    std::vector<mdsmotion::TargetIk> iks;
    for (std::uint32_t i = 0; model.ikChains != nullptr && i < model.ikChainCount; ++i) {
        const mdl::IkChain& chain = model.ikChains[i];
        if (chain.boneIndex < 0 || chain.boneIndex >= static_cast<int>(model.boneCount))
            continue;
        mdsmotion::TargetIk ik;
        ik.rawName = bones[static_cast<std::size_t>(chain.boneIndex)].rawName;
        for (std::uint8_t k = 0; chain.links != nullptr && k < chain.linkCount; ++k)
            ik.links.push_back(chain.links[k]);
        iks.push_back(std::move(ik));
    }
    const mdsmotion::VmdMotion motion = mdsmotion::Retarget(clip, bones, iks);
    const std::vector<std::uint8_t> bytes = mdsmotion::WriteVmd(motion, raw(model.name, sizeof(model.name)));
    std::error_code ec;
    // 名前にプロセスの番号を入れる（ビューアを 2 つ開いていても、互いの一時ファイルを上書きしない）。
    *vmdOut = std::filesystem::temp_directory_path(ec) /
              ("mds_humanoid_motion_" + std::to_string(CurrentProcessId()) + ".vmd");
    std::ofstream out(*vmdOut, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}
} // namespace

bool SimSession::LoadMotion(const std::string& vmdPath) {
    if (impl_->model == nullptr)
        return false;
    impl_->motionPath = vmdPath;
    // BVH などは、このモデルの骨に合わせた VMD にしてから読む（モデルを読み直すたびに作り直す）。
    std::filesystem::path converted;
    if (mdsmotion::IsHumanoidMotionPath(vmdPath)) {
        if (!WriteHumanoidAsVmd(*impl_->model, vmdPath, &converted))
            return false;
    } else if (CheckVmdFile(vmdPath) != VmdCheck::Ok) {
        // 壊れた VMD（キーの数がファイルに入りきらない）は、コアが落ちる・止まるので渡さない。
        Trace("session: motion: not a readable VMD");
        return false;
    }
    const std::vector<wchar_t> path = Widen(converted.empty() ? vmdPath : converted.u8string());
    // コアは「いまのフレームから」モーションを差し込むので、読む間だけ 0 にする。
    impl_->app->state.currentFrame = 0;
    // 最後のフレームは、コアが読むたびに大きいほうへ更新するだけで戻さない。セッションは
    // アプリを使い回すので、前のモーション（長いほう）の値を引きずらないよう 0 から数え直す。
    impl_->app->LastRegisteredFrame() = 0;
    const bool ok = LoadVmdMotion(impl_->app, path.data(), true) != 0;
    if (!converted.empty()) {
        std::error_code ec;
        std::filesystem::remove(converted, ec);
    }
    UpdateBoneFrames(impl_->app);
    return ok;
}

void SimSession::Step() {
    MMDApp* app = impl_->app;
    if (impl_->model == nullptr)
        return;
    app->state.messageSeen = 1;
    PlaybackCatchup(app, 0);
    // モーションのキーが IK の入り切りを書き戻すので、IK を解く前に画面の指定を掛け直す。
    impl_->ApplyIkOverride();
    impl_->ApplyMorphOverride(); // モーフも同じ（ボーンモーフは姿勢の計算で使われる）
    PhysicsFrame(app, 0);
    impl_->ApplyMorphOverride(); // 頂点を作るとき（UpdateMesh）に読まれる値
    ++impl_->frame;
}

void SimSession::UpdateMesh(const float eye[3]) {
    MMDApp* app = impl_->app;
    if (impl_->model == nullptr)
        return;
    // 本家は「ワールド行列をかけたモデルの位置」と「視点 (ViewOffsetX, ViewOffsetY,
    // CameraDistance)」の距離で輪郭線の太さを決める（model_skinning.cpp の PmdEdgeDistance）。
    // ここではワールド行列を単位行列にして、視点にモデルの座標でのカメラの位置を入れる。
    // 距離は同じになる。
    app->ViewOffsetX() = eye[0];
    app->ViewOffsetY() = eye[1];
    app->CameraDistance() = eye[2];
    UpdateModelVertexBuffers(app, impl_->model, kIdentity);
}

void SimSession::SetPhysicsMode(int mode) { impl_->app->PlaybackPhysicsMode() = mode; }
int SimSession::PhysicsMode() const { return impl_->app->PlaybackPhysicsMode(); }
int SimSession::Frame() const { return impl_->frame; }
namespace {
// コアが持つ名前は Shift_JIS の 20 バイト（Win32 版の画面もこれを表示している）。
std::string NameToUtf8(const char* sjis) {
    char terminated[21] = {};
    std::memcpy(terminated, sjis, 20);
    wchar_t wide[32] = {};
    MultiByteToWideChar(932, 0, terminated, -1, wide, 32);
    return Narrow(wide);
}
} // namespace

bool SimSession::HasModel() const { return impl_->model != nullptr; }

bool SimSession::Reload() {
    MMDApp* app = impl_->app;
    const int keepFrame = impl_->frame;
    const std::string modelPath = impl_->modelPath, motionPath = impl_->motionPath;
    if (modelPath.empty())
        return false;
    Trace("session: reload: dispose the old model");
    if (mdl::ModelRecord* old = impl_->model) {
        impl_->model = nullptr;
        ModelDispose(old);
        ::operator delete(old);
        app->ModelSlot(0) = nullptr;
    }
    impl_->ikOverride.clear(); // IK の数や並びが変わっていることがある
    impl_->morphOverride.clear(); // モーフも同じ
    impl_->undo.clear();          // ボーンの数や並びが変わっていることがある
    impl_->redo.clear();
    impl_->clash = Impl::ClashCache{};
    g_motionMorphOnly = false;
    impl_->morphBase.clear();
    Trace("session: reload: load the model");
    if (!LoadModel(modelPath)) {
        // 読めなくても、見ていたフレームは覚えておく（次に読み直せたとき、そこへ戻る）。
        impl_->modelPath = modelPath;
        impl_->motionPath = motionPath;
        impl_->frame = keepFrame;
        return false;
    }
    Trace("session: reload: motion");
    impl_->motionLoaded = !motionPath.empty() && LoadMotion(motionPath);
    Trace("session: reload: seek");
    Seek(keepFrame);
    Trace("session: reload: done");
    return true;
}

bool SimSession::OpenModel(const std::string& pmxPath) {
    if (pmxPath.empty())
        return false;
    impl_->modelPath = pmxPath;
    impl_->frame = 0;
    return Reload();
}

const std::string& SimSession::ModelPath() const { return impl_->modelPath; }

bool SimSession::SetMotion(const std::string& vmdPath) {
    if (impl_->modelPath.empty())
        return false;
    const std::string previousPath = impl_->motionPath;
    const int previousFrame = impl_->frame;
    impl_->motionPath = vmdPath;
    impl_->frame = 0;
    if (!Reload())
        return false;
    if (vmdPath.empty() || impl_->motionLoaded)
        return true;
    // 読めないモーション（壊れた・形式の違うファイル）: 前のモーションと、見ていたフレームに戻す。
    impl_->motionPath = previousPath;
    impl_->frame = previousFrame;
    Reload();
    return false;
}

void SimSession::Seek(int frame) {
    MMDApp* app = impl_->app;
    if (impl_->model == nullptr)
        return;
    if (frame < 0)
        frame = 0;
    // 固定刻みの再生の時刻は「進めた回数 ÷ 30」で決まる（playback_catchup.cpp）。
    // モデルを目的のフレームへシークし（物理の剛体も置き直される）、1 回だけ進めて、
    // そのフレームの姿勢を実際に計算させる（進めるたびに回数が先に 1 増えるので、
    // 目的の 1 つ手前から始める）。
    app->state.recordedFrameCount = frame - 1;
    app->PlaybackStartSeconds() = 0.0f;
    app->PlaybackCursorSeconds() = static_cast<float>(frame) / 30.0f;
    app->state.currentFrame = frame;
    SeekModelFrame(*impl_->model, frame, app->PlaybackPhysicsMode());
    UpdateBoneFrames(app);
    Step();
    impl_->frame = frame;
}

void SimSession::Rewind() { Seek(0); }

int SimSession::MotionEndFrame() const {
    if (impl_->model == nullptr || impl_->motionPath.empty())
        return 0;
    return static_cast<int>(impl_->app->LastRegisteredFrame());
}

void SimSession::StepOrLoop() {
    const int end = MotionEndFrame();
    if (end > 0 && impl_->frame >= end)
        Rewind();
    else
        Step();
}

bool SimSession::Bone(int index, BoneReadout& out) const {
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || index < 0 || index >= static_cast<int>(model->boneCount))
        return false;
    const mdl::BoneRecord& bone = model->boneTable[index];
    for (int c = 0; c < 3; ++c)
        out.translation[c] = bone.trans[c];
    // 四元数 → 度。式は Win32 版の画面（viewer_ui.cpp の QuatToDegrees）と同じ。
    constexpr float kPi = 3.14159265f;
    mdsmath::Mat m{};
    mdsmath::RotationQuaternion(m, bone.rotQuat);
    float rz = std::atan2(m.m[0][1], m.m[1][1]);
    const float rx = std::asin(-m.m[2][1]);
    float ry = std::atan2(m.m[2][0], m.m[2][2]);
    if (std::fabs(std::cos(rx)) < 1e-6f) { // ジンバルロック
        rz += (m.m[0][1] > 0.0f ? kPi : -kPi);
        ry += (m.m[2][0] > 0.0f ? kPi : -kPi);
    }
    out.rotationDegrees[0] = rx / kPi * 180.0f;
    out.rotationDegrees[1] = -ry / kPi * 180.0f;
    out.rotationDegrees[2] = -rz / kPi * 180.0f;
    for (float& degrees : out.rotationDegrees)
        if (std::fabs(degrees) < 1e-4f)
            degrees = 0.0f;
    return true;
}

void SimSession::SetBone(int index, const BoneReadout& value) {
    mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || index < 0 || index >= static_cast<int>(model->boneCount))
        return;
    mdl::BoneRecord& bone = model->boneTable[index];
    for (int c = 0; c < 3; ++c)
        bone.trans[c] = value.translation[c];
    // 度 → 四元数。式は Win32 版の画面（viewer_ui.cpp の DegreesToQuat）と同じ。
    constexpr float kPi = 3.14159265f;
    mdsmath::Mat rotation{}, step{};
    mdsmath::RotationZ(rotation, -value.rotationDegrees[2] * kPi / 180.0f);
    mdsmath::RotationX(step, value.rotationDegrees[0] * kPi / 180.0f);
    mdsmath::Multiply(rotation, rotation, step);
    mdsmath::RotationY(step, -value.rotationDegrees[1] * kPi / 180.0f);
    mdsmath::Multiply(rotation, rotation, step);
    mdsmath::QuatFromMatrix(bone.rotQuat, rotation);
    // 「このボーンは手で編集された」の印。MMD の編集の経路と同じ扱いにする。
    if (model->bonePhysicsState != nullptr)
        model->bonePhysicsState[index] = 1;
}

void SimSession::RefreshPose() {
    MMDApp* app = impl_->app;
    if (impl_->model == nullptr)
        return;
    // 再生を止めた扱いにして 1 回だけ姿勢の計算を通す（時刻は進まない。
    // Win32 版は、止めている間もこの計算を毎フレーム通している）。
    const auto wasActive = app->PlaybackActive();
    app->PlaybackActive() = 0;
    app->state.messageSeen = 1;
    impl_->ApplyIkOverride();
    impl_->ApplyMorphOverride();
    PhysicsFrame(app, 0);
    impl_->ApplyMorphOverride();
    app->PlaybackActive() = wasActive;
}

void SimSession::PushUndo() {
    Impl::Pose pose;
    if (!impl_->Capture(pose))
        return;
    impl_->undo.push_back(std::move(pose));
    if (impl_->undo.size() > 64)
        impl_->undo.erase(impl_->undo.begin());
    impl_->redo.clear(); // 新しい操作をしたら、やり直しの先は捨てる
}

bool SimSession::Undo() {
    if (impl_->model == nullptr || impl_->undo.empty())
        return false;
    Impl::Pose now;
    if (impl_->Capture(now))
        impl_->redo.push_back(std::move(now));
    const bool ok = impl_->Apply(impl_->undo.back());
    impl_->undo.pop_back();
    if (ok) {
        impl_->app->PhysicsResetPending() = 1; // 揺れものを新しい姿勢で落ち着かせる
        RefreshPose();
    }
    return ok;
}

bool SimSession::Redo() {
    if (impl_->model == nullptr || impl_->redo.empty())
        return false;
    Impl::Pose now;
    if (impl_->Capture(now))
        impl_->undo.push_back(std::move(now));
    const bool ok = impl_->Apply(impl_->redo.back());
    impl_->redo.pop_back();
    if (ok) {
        impl_->app->PhysicsResetPending() = 1;
        RefreshPose();
    }
    return ok;
}

void SimSession::ResetPose() {
    MMDApp* app = impl_->app;
    mdl::ModelRecord* model = impl_->model;
    if (model == nullptr)
        return;
    PushUndo();
    // 時刻を 0 フレーム目に戻す（Seek(0) と同じ数え方。次に Step すると 1 フレーム目）。
    app->state.recordedFrameCount = 0;
    app->PlaybackStartSeconds() = 0.0f;
    app->PlaybackCursorSeconds() = 0.0f;
    app->state.currentFrame = 0;
    impl_->frame = 0;
    // ボーンごとの「次のキー」も 0 フレーム目へ置き直す。コアは進めるときにこれを前へ
    // 送るだけなので、置き直さないと、再生し直したとき先のキーで補間されて姿勢が崩れる。
    UpdateBoneFrames(app);
    impl_->ZeroPose();
    impl_->morphOverride.clear();
    impl_->morphBase.clear();
    for (std::uint32_t i = 0; i < model->morphCount && model->morphs != nullptr; ++i)
        model->morphs[i].value = 0.0f;
    app->PhysicsResetPending() = 1; // 揺れものも落ち着かせる
    RefreshPose();
}

void SimSession::SetMorphOnly(bool on) {
    mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || on == g_motionMorphOnly)
        return;
    g_motionMorphOnly = on;
    if (on) {
        // モーションの「物理オフ」のキーも適用しなくなるので、揺れものは物理で動かす。
        const bool physicsKeys = impl_->app->PlaybackPhysicsMode() >= 2;
        for (std::uint32_t i = 0; i < model->boneCount; ++i) {
            mdl::BoneRecord& b = model->boneTable[i];
            if (physicsKeys && b.hasRigidBody != 0 && b.physicsDisabled != 0) {
                NotifyBonePhysicsMode(model, static_cast<int>(i), 0);
                b.physicsDisabled = 0;
            }
        }
        impl_->ZeroPose();
    }
    impl_->app->PhysicsResetPending() = 1;
    RefreshPose();
}

bool SimSession::MorphOnly() const { return g_motionMorphOnly; }

bool SimSession::FacePose(float focus[3], float basis[9]) const {
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || model->boneTable == nullptr)
        return false;
    int head = -1;
    for (const char* name : {"\x93\xAA", "head", "Head"}) { // 「頭」
        head = impl_->FindBone(name);
        if (head >= 0)
            break;
    }
    if (head < 0)
        return false;
    const mdl::BoneRecord& bone = model->boneTable[head];
    // 顔の中心（読み込んだときの座標）: 両目の間。目のボーンが無ければ、頭のボーンから
    // 身長の 5% 上（身長はボーンの高さの幅で見積もる）。
    float local[3] = {bone.position[0], bone.position[1], bone.position[2]};
    const int left = impl_->FindBone("\x8D\xB6\x96\xDA");  // 左目
    const int right = impl_->FindBone("\x89\x45\x96\xDA"); // 右目
    if (left >= 0 && right >= 0) {
        for (int c = 0; c < 3; ++c)
            local[c] = (model->boneTable[left].position[c] + model->boneTable[right].position[c]) * 0.5f;
    } else {
        float low = bone.position[1], high = bone.position[1];
        for (std::uint32_t i = 0; i < model->boneCount; ++i) {
            low = std::min(low, model->boneTable[i].position[1]);
            high = std::max(high, model->boneTable[i].position[1]);
        }
        local[1] += (high - low) * 0.05f;
    }
    for (int r = 0; r < 3; ++r)
        focus[r] = bone.matInit[r] * local[0] + bone.matInit[4 + r] * local[1] +
                   bone.matInit[8 + r] * local[2] + bone.matInit[12 + r];
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            basis[r * 3 + c] = bone.matInit[r * 4 + c];
    return std::isfinite(focus[0]) && std::isfinite(focus[1]) && std::isfinite(focus[2]);
}

bool SimSession::SaveMotion(const std::string& vmdPath) const {
    if (impl_->model == nullptr || vmdPath.empty())
        return false;
    // コアの保存（MMD 本体の「モーションデータ保存」と同じ処理）は、失敗を返さない。
    // 書けたかどうかは、ファイルの大きさで見る（VMD は見出しだけで 54 バイトある）。
    std::remove(vmdPath.c_str());
    const std::vector<wchar_t> path = Widen(vmdPath);
    SaveVmdFile(path.data());
    std::FILE* written = nullptr;
#if defined(_WIN32)
    _wfopen_s(&written, path.data(), L"rb");
#else
    written = std::fopen(vmdPath.c_str(), "rb");
#endif
    if (written == nullptr)
        return false;
    std::fseek(written, 0, SEEK_END);
    const long size = std::ftell(written);
    std::fclose(written);
    return size >= 54;
}

ClashResult SimSession::FindClashes(bool meshClash, bool rigidContact) const {
    ClashResult result;
    MMDApp* app = impl_->app;
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || (!meshClash && !rigidContact))
        return result;
    const MeshView mesh = Mesh();

    // モデルごとに 1 回: 面、頂点のウェイト、物理で動く頂点。
    Impl::ClashCache& cache = impl_->clash;
    if (cache.model != model) {
        cache = Impl::ClashCache{};
        cache.model = model;
        const std::size_t count = mesh.indexCount / 3 * 3;
        cache.indices.resize(count);
        for (std::size_t i = 0; i < count; ++i)
            cache.indices[i] = mesh.indexSize == 4
                                   ? reinterpret_cast<const std::uint32_t*>(mesh.indices)[i]
                                   : reinterpret_cast<const std::uint16_t*>(mesh.indices)[i];
        const std::uint32_t vertexCount = model->vertexCount;
        cache.influence.assign(vertexCount, viewerclash::Influence{{-1, -1, -1, -1}, {0, 0, 0, 0}});
        if (model->pmxVertices != nullptr) {
            for (std::uint32_t i = 0; i < vertexCount; ++i) {
                const mdl::PmxVertex& v = model->pmxVertices[i];
                viewerclash::Influence& w = cache.influence[i];
                switch (v.weightType) {
                case mdl::PmxWeightType::bdef1:
                    w = {{v.bone[0], -1, -1, -1}, {1.0f, 0, 0, 0}};
                    break;
                case mdl::PmxWeightType::bdef2:
                case mdl::PmxWeightType::sdef:
                    w = {{v.bone[0], v.bone[1], -1, -1}, {v.weight[0], 1.0f - v.weight[0], 0, 0}};
                    break;
                default:
                    for (int k = 0; k < 4; ++k) {
                        w.bone[k] = v.bone[k];
                        w.weight[k] = v.weight[k];
                    }
                    break;
                }
            }
        } else if (model->rawVertices != nullptr) {
            for (std::uint32_t i = 0; i < vertexCount; ++i) {
                const mdl::PmdVertex& v = model->rawVertices[i];
                const float w0 = static_cast<float>(v.weightPercent) / 100.0f;
                cache.influence[i] = {{v.bone[0], v.bone[1], -1, -1}, {w0, 1.0f - w0, 0, 0}};
            }
        }
        // 物理で動く剛体（モード 1・2）が付いたボーン
        std::vector<unsigned char> physicsBone(model->boneCount, 0);
        for (std::uint32_t r = 0; r < model->rigidCount && model->rigidTable != nullptr; ++r) {
            const mdl::RigidRecord& rigid = model->rigidTable[r];
            if (rigid.mode != 0 && rigid.boneIndex >= 0 &&
                static_cast<std::uint32_t>(rigid.boneIndex) < model->boneCount)
                physicsBone[rigid.boneIndex] = 1;
        }
        cache.physicsVertex = viewerclash::PhysicsVertices(cache.influence, physicsBone);
    }

    if (meshClash && !cache.indices.empty() && mesh.vertices != nullptr)
        result.hitCount = viewerclash::FindMeshClashes(
            reinterpret_cast<const float*>(mesh.vertices), mesh.vertexStride, mesh.vertexCount,
            cache.indices.data(), cache.indices.size(), cache.physicsVertex, result.hitFaces);

    PhysicsScene* scene = app->Physics();
    if (rigidContact && scene != nullptr && scene->dispatcher != nullptr &&
        app->PlaybackPhysicsMode() != 0 && model->rigidTable != nullptr) {
        std::vector<const btCollisionObject*> bodies(model->rigidCount, nullptr);
        for (std::uint32_t r = 0; r < model->rigidCount; ++r)
            bodies[r] = reinterpret_cast<const btCollisionObject*>(model->rigidTable[r].body);
        const std::vector<viewerclash::RigidPair> pairs =
            viewerclash::TouchingRigidPairs(scene->dispatcher, bodies);
        result.contactPairs = static_cast<int>(pairs.size());
        result.contactRigids.assign(model->rigidCount, 0);
        std::vector<unsigned char> touchedBone(model->boneCount, 0);
        for (const viewerclash::RigidPair& pair : pairs) {
            for (int r : {pair.a, pair.b}) {
                result.contactRigids[static_cast<std::size_t>(r)] = 1;
                const mdl::RigidRecord& rigid = model->rigidTable[r];
                if (rigid.mode != 0 && rigid.boneIndex >= 0 &&
                    static_cast<std::uint32_t>(rigid.boneIndex) < model->boneCount)
                    touchedBone[rigid.boneIndex] = 1;
            }
        }
        if (!pairs.empty()) {
            // 3 頂点のうち 2 つ以上が、接している剛体のボーンで動く面。
            const std::vector<unsigned char> vertex =
                viewerclash::PhysicsVertices(cache.influence, touchedBone);
            result.contactFaces.assign(cache.indices.size() / 3, 0);
            for (std::size_t f = 0; f < result.contactFaces.size(); ++f) {
                int n = 0;
                for (int k = 0; k < 3; ++k) {
                    const std::uint32_t v = cache.indices[f * 3 + k];
                    n += v < vertex.size() && vertex[v] != 0 ? 1 : 0;
                }
                result.contactFaces[f] = n >= 2 ? 1 : 0;
            }
        }
    }
    return result;
}

bool SimSession::BonePosition(int index, float out[3]) const {
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || index < 0 || index >= static_cast<int>(model->boneCount))
        return false;
    // 初期位置にスキニング用の行列を掛けたもの（行ベクトル × 行列）。
    const mdl::BoneRecord& b = model->boneTable[index];
    for (int r = 0; r < 3; ++r)
        out[r] = b.matInit[r] * b.position[0] + b.matInit[4 + r] * b.position[1] +
                 b.matInit[8 + r] * b.position[2] + b.matInit[12 + r];
    return true;
}

int SimSession::FollowBone() const {
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr)
        return -1;
    static const char kCenterSjis[] = "\x83\x5A\x83\x93\x83\x5E\x81\x5B"; // センター
    for (std::uint32_t i = 0; i < model->boneCount; ++i)
        if (std::strcmp(model->boneTable[i].name, kCenterSjis) == 0)
            return static_cast<int>(i);
    if (model->centerBone >= 0 && model->centerBone < static_cast<int>(model->boneCount))
        return model->centerBone;
    return model->boneCount > 0 ? 0 : -1;
}

std::vector<IkChainInfo> SimSession::IkChains() const {
    std::vector<IkChainInfo> chains;
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || model->ikChains == nullptr)
        return chains;
    for (std::uint32_t i = 0; i < model->ikChainCount; ++i) {
        const mdl::IkChain& ik = model->ikChains[i];
        IkChainInfo info{};
        if (ik.boneIndex >= 0 && ik.boneIndex < static_cast<int>(model->boneCount))
            info.name = NameToUtf8(model->boneTable[ik.boneIndex].name);
        info.iterations = ik.iterations;
        info.maxAngle = ik.maxAngle;
        info.enabled = ik.enabled != 0;
        chains.push_back(std::move(info));
    }
    return chains;
}

void SimSession::SetIkEnabled(int chain, bool enabled) {
    mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || model->ikChains == nullptr || chain < 0 ||
        chain >= static_cast<int>(model->ikChainCount))
        return;
    if (impl_->ikOverride.size() < model->ikChainCount)
        impl_->ikOverride.resize(model->ikChainCount, -1);
    impl_->ikOverride[static_cast<std::size_t>(chain)] = enabled ? 1 : 0;
    model->ikChains[chain].enabled = enabled ? 1 : 0;
}

float SimSession::MorphValue(int index) const {
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || model->morphs == nullptr || index < 0 ||
        index >= static_cast<int>(model->morphCount))
        return 0.0f;
    return model->morphs[index].value;
}

void SimSession::SetMorphValue(int index, float value) {
    mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || model->morphs == nullptr || index < 0 ||
        index >= static_cast<int>(model->morphCount))
        return;
    value = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
    if (impl_->morphOverride.size() < model->morphCount) {
        impl_->morphOverride.resize(model->morphCount, -1.0f);
        impl_->morphBase.resize(model->morphCount, 0.0f);
    }
    if (impl_->morphOverride[static_cast<std::size_t>(index)] < 0.0f)
        impl_->morphBase[static_cast<std::size_t>(index)] = model->morphs[index].value;
    impl_->morphOverride[static_cast<std::size_t>(index)] = value;
    model->morphs[index].value = value;
}

void SimSession::ClearMorphValue(int index) {
    mdl::ModelRecord* model = impl_->model;
    const auto restore = [&](std::size_t i) {
        if (impl_->morphOverride[i] < 0.0f)
            return;
        impl_->morphOverride[i] = -1.0f;
        if (model != nullptr && model->morphs != nullptr && i < model->morphCount)
            model->morphs[i].value = impl_->morphBase[i];
    };
    if (index < 0) {
        for (std::size_t i = 0; i < impl_->morphOverride.size(); ++i)
            restore(i);
        return;
    }
    if (static_cast<std::size_t>(index) < impl_->morphOverride.size())
        restore(static_cast<std::size_t>(index));
}

bool SimSession::MorphValueIsSet(int index) const {
    return index >= 0 && static_cast<std::size_t>(index) < impl_->morphOverride.size() &&
           impl_->morphOverride[static_cast<std::size_t>(index)] >= 0.0f;
}

namespace {
// ボーンを画面に出すか・動かせるか・回せるか。
// PMX はボーンのフラグに書いてある。PMD にはフラグが無く（読み込みは「表示」だけを全部に立てる）、
// ボーンの種類で決まる: 0 回転 / 1 回転と移動 / 2 IK / 4 IK 影響下 / 5 回転影響下 /
// 6 IK 接続先 / 7 非表示 / 8 捩り / 9 回転運動。
void BoneAbilities(const mdl::ModelRecord* model, const mdl::BoneRecord& bone, bool& visible,
                   bool& movable, bool& rotatable) {
    if (model->physicsMode == 2) {
        visible = (bone.flags & 0x0008) != 0;
        movable = (bone.flags & 0x0004) != 0;
        rotatable = (bone.flags & 0x0002) != 0;
        return;
    }
    const int type = static_cast<int>(bone.type);
    visible = type != 6 && type != 7;
    movable = type == 1 || type == 2;
    rotatable = type == 0 || type == 1 || type == 2 || type == 4 || type == 8;
}
} // namespace

std::vector<BoneInfo> SimSession::Bones() const {
    std::vector<BoneInfo> bones;
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || model->boneTable == nullptr)
        return bones;
    bones.reserve(model->boneCount);
    for (std::uint32_t i = 0; i < model->boneCount; ++i) {
        const mdl::BoneRecord& bone = model->boneTable[i];
        BoneInfo info{};
        info.parent = bone.parent >= 0 && bone.parent < static_cast<int>(model->boneCount)
                          ? bone.parent
                          : -1;
        BoneAbilities(model, bone, info.visible, info.movable, info.rotatable);
        // 剛体のモードが「物理演算」のものが付いているボーンだけ立つ（pmx_load.cpp）。
        info.physics = bone.hasRigidBody != 0;
        bones.push_back(info);
    }
    for (std::uint32_t i = 0; model->displayBones != nullptr && i < model->displayBoneCount; ++i) {
        const int target = model->displayBones[i].targetIndex;
        if (target >= 0 && target < static_cast<int>(bones.size()))
            bones[static_cast<std::size_t>(target)].inDisplayFrame = true;
    }
    return bones;
}

std::vector<JointInfo> SimSession::Joints() const {
    std::vector<JointInfo> joints;
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || model->jointTable == nullptr)
        return joints;
    joints.reserve(model->jointCount);
    for (std::uint32_t i = 0; i < model->jointCount; ++i) {
        const mdl::JointRecord& joint = model->jointTable[i];
        JointInfo info{};
        info.name = NameToUtf8(joint.name);
        info.rigidA = joint.rigidA;
        info.rigidB = joint.rigidB;
        for (int c = 0; c < 3; ++c)
            info.position[c] = joint.position[c];
        // ジョイントはボーンに直接は付かないので、片側の剛体のボーンを借りて動かす（Win32 版と同じ）。
        if (model->rigidTable != nullptr && joint.rigidA >= 0 &&
            joint.rigidA < static_cast<int>(model->rigidCount)) {
            const int bone = model->rigidTable[joint.rigidA].boneIndex;
            if (model->boneTable != nullptr && bone >= 0 && bone < static_cast<int>(model->boneCount)) {
                const float* m = model->boneTable[bone].matInit;
                for (int r = 0; r < 3; ++r)
                    info.position[r] = m[r] * joint.position[0] + m[4 + r] * joint.position[1] +
                                       m[8 + r] * joint.position[2] + m[12 + r];
            }
        }
        joints.push_back(std::move(info));
    }
    return joints;
}

int SimSession::JointCount() const {
    return impl_->model != nullptr ? static_cast<int>(impl_->model->jointCount) : 0;
}

namespace {
// ボーンのローカル軸（3 本。読み込んだときの座標での向き）。PMX で「ローカル軸」を持つボーンは
// その X 軸と Z 軸から作る（コアの BoneLocalAxes と同じ式）。無ければ X・Y・Z。
// PMD の腕のボーンを名前で見分けて軸を作る処理（コアにはある）は、入れていない。
void LocalAxes(const mdl::ModelRecord* model, const mdl::BoneRecord& bone, float out[3][3]) {
    for (int a = 0; a < 3; ++a)
        for (int c = 0; c < 3; ++c)
            out[a][c] = a == c ? 1.0f : 0.0f;
    const bool hasAxes =
        !(bone.localAxes[0] == 0.0f && bone.localAxes[1] == 0.0f && bone.localAxes[2] == 0.0f);
    if (!hasAxes || model->physicsMode != 2)
        return;
    float a[3], b[3], c[3], e[3];
    mdsmath::Vec3Normalize(a, bone.localAxes);
    mdsmath::Vec3Normalize(b, bone.localAxes + 3);
    const float cross[3] = {b[1] * a[2] - b[2] * a[1], b[2] * a[0] - b[0] * a[2],
                            b[0] * a[1] - b[1] * a[0]};
    mdsmath::Vec3Normalize(c, cross);
    for (float& v : c)
        v = -v;
    const float cross2[3] = {c[2] * a[1] - c[1] * a[2], a[2] * c[0] - c[2] * a[0],
                             a[0] * c[1] - c[0] * a[1]};
    mdsmath::Vec3Normalize(e, cross2);
    for (int k = 0; k < 3; ++k) {
        out[0][k] = a[k];
        out[1][k] = c[k];
        out[2][k] = e[k];
    }
}

// v（行ベクトル）に、行列 m（16 個）の回転の部分を掛ける。transpose なら逆向きに回す。
void Rotate(const float* m, const float v[3], float out[3], bool transpose) {
    for (int r = 0; r < 3; ++r)
        out[r] = transpose ? m[r * 4] * v[0] + m[r * 4 + 1] * v[1] + m[r * 4 + 2] * v[2]
                           : m[r] * v[0] + m[4 + r] * v[1] + m[8 + r] * v[2];
}
} // namespace

namespace {
// 軸制限のあるボーンなら、その軸（親のボーンの向きで測った向き。長さ 1）を返す。
// コアの BoneEditModes と同じ見分け方: 種類が「軸制限」か、IK の影響下で軸固定のフラグつき。
// PMX は読み込んだ軸、PMD は表示先のボーンへの向き。
bool FixedAxis(const mdl::ModelRecord* model, const mdl::BoneRecord& bone, float out[3]) {
    if (!(bone.type == mdl::BoneType::FixedAxis ||
          (bone.type == mdl::BoneType::UnderIk && (bone.flags & mdl::kBoneFlagFixedAxis))))
        return false;
    float raw[3] = {bone.axis[0], bone.axis[1], bone.axis[2]};
    if (model->physicsMode != 2) {
        if (bone.tailBone < 0 || bone.tailBone >= static_cast<int>(model->boneCount))
            return false;
        const mdl::BoneRecord& tail = model->boneTable[bone.tailBone];
        for (int c = 0; c < 3; ++c)
            raw[c] = tail.position[c] - bone.position[c];
    }
    if (raw[0] * raw[0] + raw[1] * raw[1] + raw[2] * raw[2] < 1e-12f)
        return false;
    mdsmath::Vec3Normalize(out, raw);
    return true;
}
} // namespace

bool SimSession::Gizmo(int index, BoneGizmo& out) const {
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || model->boneTable == nullptr || index < 0 ||
        index >= static_cast<int>(model->boneCount))
        return false;
    const mdl::BoneRecord& bone = model->boneTable[index];
    bool visible = false;
    BoneAbilities(model, bone, visible, out.movable, out.rotatable);
    BonePosition(index, out.origin);
    float local[3][3];
    LocalAxes(model, bone, local);
    for (int a = 0; a < 3; ++a) {
        float world[3];
        Rotate(bone.matInit, local[a], world, false);
        const float length =
            std::sqrt(world[0] * world[0] + world[1] * world[1] + world[2] * world[2]);
        for (int c = 0; c < 3; ++c)
            out.axis[a][c] = length > 1e-6f ? world[c] / length : (a == c ? 1.0f : 0.0f);
    }
    float fixed[3];
    out.axisLimited = FixedAxis(model, bone, fixed);
    if (out.axisLimited) {
        // 制限の軸を、親の回転でモデルの座標へ。残りの 2 本は、それに直角になるように作る。
        float world[3] = {fixed[0], fixed[1], fixed[2]};
        if (bone.parent >= 0 && bone.parent < static_cast<int>(model->boneCount))
            Rotate(model->boneTable[bone.parent].matInit, fixed, world, false);
        mdsmath::Vec3Normalize(out.axis[0], world);
        const float* a = out.axis[0];
        const float helper[3] = {std::fabs(a[1]) < 0.9f ? 0.0f : 1.0f, std::fabs(a[1]) < 0.9f ? 1.0f : 0.0f,
                                 0.0f};
        const float side[3] = {helper[1] * a[2] - helper[2] * a[1], helper[2] * a[0] - helper[0] * a[2],
                               helper[0] * a[1] - helper[1] * a[0]};
        mdsmath::Vec3Normalize(out.axis[1], side);
        const float* b = out.axis[1];
        out.axis[2][0] = a[1] * b[2] - a[2] * b[1];
        out.axis[2][1] = a[2] * b[0] - a[0] * b[2];
        out.axis[2][2] = a[0] * b[1] - a[1] * b[0];
    }
    return true;
}

bool SimSession::BoneAxes(int index, float out[3][3]) const {
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || model->boneTable == nullptr || index < 0 || index >= static_cast<int>(model->boneCount))
        return false;
    for (int a = 0; a < 3; ++a) {
        const float axis[3] = {a == 0 ? 1.0f : 0.0f, a == 1 ? 1.0f : 0.0f, a == 2 ? 1.0f : 0.0f};
        Rotate(model->boneTable[index].matInit, axis, out[a], false);
        mdsmath::Vec3Normalize(out[a], out[a]);
    }
    return true;
}

void SimSession::MoveBoneAlong(int index, int axis, float distance) {
    mdl::ModelRecord* model = impl_->model;
    BoneGizmo gizmo{};
    if (axis < 0 || axis > 2 || !Gizmo(index, gizmo))
        return;
    mdl::BoneRecord& bone = model->boneTable[index];
    // ボーンの移動は、親のボーンの向きで測った値。モデルの座標での動きを、親の回転で戻す。
    const float world[3] = {gizmo.axis[axis][0] * distance, gizmo.axis[axis][1] * distance,
                            gizmo.axis[axis][2] * distance};
    float inParent[3] = {world[0], world[1], world[2]};
    if (bone.parent >= 0 && bone.parent < static_cast<int>(model->boneCount))
        Rotate(model->boneTable[bone.parent].matInit, world, inParent, true);
    for (int c = 0; c < 3; ++c)
        bone.trans[c] += inParent[c];
    if (model->bonePhysicsState != nullptr)
        model->bonePhysicsState[index] = 1;
}

void SimSession::RotateBoneAround(int index, int axis, float radians) {
    mdl::ModelRecord* model = impl_->model;
    BoneGizmo gizmo{};
    if (axis < 0 || axis > 2 || !Gizmo(index, gizmo))
        return;
    mdl::BoneRecord& bone = model->boneTable[index];
    // 回転の軸も、親のボーンの向きで測った向きに直す。
    float inParent[3] = {gizmo.axis[axis][0], gizmo.axis[axis][1], gizmo.axis[axis][2]};
    if (gizmo.axisLimited)
        FixedAxis(model, bone, inParent); // どの輪でも、制限の軸のまわりに回す
    else if (bone.parent >= 0 && bone.parent < static_cast<int>(model->boneCount))
        Rotate(model->boneTable[bone.parent].matInit, gizmo.axis[axis], inParent, true);
    const float s = std::sin(radians * 0.5f);
    const float turn[4] = {inParent[0] * s, inParent[1] * s, inParent[2] * s,
                           std::cos(radians * 0.5f)};
    float result[4];
    mdsmath::QuatMultiply(result, bone.rotQuat, turn);
    mdsmath::QuatNormalize(bone.rotQuat, result);
    if (model->bonePhysicsState != nullptr)
        model->bonePhysicsState[index] = 1;
}

std::vector<RigidInfo> SimSession::Rigids() const {
    std::vector<RigidInfo> rigids;
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || model->rigidTable == nullptr)
        return rigids;
    rigids.reserve(model->rigidCount);
    for (std::uint32_t i = 0; i < model->rigidCount; ++i) {
        const mdl::RigidRecord& rigid = model->rigidTable[i];
        RigidInfo info{};
        info.name = NameToUtf8(rigid.name);
        info.group = rigid.group & 15;
        info.shape = rigid.shape;
        info.mode = rigid.mode;
        for (int c = 0; c < 3; ++c)
            info.size[c] = rigid.size[c];
        // いまの位置と向きは Bullet の剛体から取る（ボーン追従の剛体も毎フレーム更新されている）。
        if (const btRigidBody* body = rigid.body) {
            const btTransform& world = body->getWorldTransform();
            for (int axis = 0; axis < 3; ++axis)
                for (int c = 0; c < 3; ++c)
                    info.axes[axis][c] = world.getBasis()[c][axis];
            info.position[0] = world.getOrigin().x();
            info.position[1] = world.getOrigin().y();
            info.position[2] = world.getOrigin().z();
        } else {
            for (int axis = 0; axis < 3; ++axis)
                info.axes[axis][axis] = 1.0f;
            for (int c = 0; c < 3; ++c)
                info.position[c] = rigid.position[c];
        }
        rigids.push_back(std::move(info));
    }
    return rigids;
}

std::string SimSession::SelectionPath() const {
    std::string path = impl_->modelPath;
    const std::size_t slash = path.find_last_of("/\\");
    const std::size_t dot = path.rfind('.');
    if (dot != std::string::npos && (slash == std::string::npos || dot > slash))
        path.erase(dot);
    return path + ".sel.json";
}

int SimSession::WriteSelection(const std::string& path, const Selection& selection) const {
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr)
        return 0;
    const std::vector<wchar_t> wide = Widen(path);
    std::FILE* f = nullptr;
    if (_wfopen_s(&f, wide.data(), L"wb") != 0 || f == nullptr)
        return 0;
    const char* mode = !selection.bones.empty()    ? "bone"
                       : !selection.rigids.empty() ? "rigid"
                       : !selection.joints.empty() ? "joint"
                       : selection.faces           ? "face"
                                                   : "vertex";
    std::fprintf(f, "{\n  \"format\": \"mmd_pbe_selection/2\",\n  \"mode\": \"%s\",\n", mode);

    int written = 0;
    std::fprintf(f, "  \"vertices\": [\n");
    if (model->pmxVertices != nullptr)
        for (int index : selection.vertices) {
            if (index < 0 || index >= static_cast<int>(model->vertexCount))
                continue;
            const float* co = model->pmxVertices[index].position;
            std::fprintf(f, "%s    [%d, %.6f, %.6f, %.6f]", written ? ",\n" : "", index, co[0], co[1],
                         co[2]);
            ++written;
        }
    std::fprintf(f, "\n  ],\n  \"names\": [\n");
    int names = 0;
    const auto emitName = [&](const char* sjis) {
        const std::string utf8 = NameToUtf8(sjis);
        std::fprintf(f, "%s    \"", names ? ",\n" : "");
        for (char c : utf8) {
            if (c == '"' || c == '\\')
                std::fputc('\\', f);
            std::fputc(c, f);
        }
        std::fputc('"', f);
        ++names;
    };
    if (model->boneTable != nullptr)
        for (int index : selection.bones)
            if (index >= 0 && index < static_cast<int>(model->boneCount))
                emitName(model->boneTable[index].name);
    if (model->rigidTable != nullptr)
        for (int index : selection.rigids)
            if (index >= 0 && index < static_cast<int>(model->rigidCount))
                emitName(model->rigidTable[index].name);
    if (model->jointTable != nullptr)
        for (int index : selection.joints)
            if (index >= 0 && index < static_cast<int>(model->jointCount))
                emitName(model->jointTable[index].name);
    std::fprintf(f, "\n  ],\n  \"count\": %d\n}\n", written + names);
    std::fclose(f);
    return written + names;
}

std::vector<std::string> SimSession::BoneNames() const {
    std::vector<std::string> names;
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || model->boneTable == nullptr)
        return names;
    for (std::uint32_t i = 0; i < model->boneCount; ++i)
        names.push_back(NameToUtf8(model->boneTable[i].name));
    return names;
}

std::vector<std::string> SimSession::MorphNames() const {
    std::vector<std::string> names;
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr || model->morphs == nullptr)
        return names;
    for (std::uint32_t i = 0; i < model->morphCount; ++i)
        names.push_back(NameToUtf8(model->morphs[i].name));
    return names;
}

int SimSession::BoneCount() const {
    return impl_->model != nullptr ? static_cast<int>(impl_->model->boneCount) : 0;
}
int SimSession::RigidCount() const {
    return impl_->model != nullptr ? static_cast<int>(impl_->model->rigidCount) : 0;
}

MeshView SimSession::Mesh() const {
    MeshView view;
    const mdl::ModelRecord* model = impl_->model;
    if (model == nullptr)
        return view;
    // 入れ物は CpuDevice が作ったもの（cpu_device.hpp）。
    auto* vertices =
        static_cast<CpuVertexBuffer*>(static_cast<IDirect3DVertexBuffer9*>(model->vertexBuffer));
    auto* indices =
        static_cast<CpuIndexBuffer*>(static_cast<IDirect3DIndexBuffer9*>(model->indexBuffer));
    auto* edges =
        static_cast<CpuVertexBuffer*>(static_cast<IDirect3DVertexBuffer9*>(model->vertexBuffer2));
    if (vertices == nullptr || indices == nullptr || model->vertexCount == 0)
        return view;
    D3DINDEXBUFFER_DESC indexDesc{};
    indices->GetDesc(&indexDesc);

    view.vertices = vertices->Data();
    view.vertexCount = model->vertexCount;
    view.vertexStride = vertices->Size() / model->vertexCount;
    view.vertexRevision = vertices->Revision();
    if (edges != nullptr && edges->Size() >= model->vertexCount * sizeof(EdgeVertex))
        view.edgeVertices = edges->Data();
    view.indices = indices->Data();
    view.indexSize = indexDesc.Format == D3DFMT_INDEX32 ? 4 : 2;
    view.indexCount = indices->Size() / view.indexSize;
    view.materials.reserve(model->materialCount);
    for (std::uint32_t i = 0; i < model->materialCount; ++i) {
        const mdl::ModelMaterialRecord& source = model->materials[i];
        MeshMaterial material{};
        std::memcpy(material.diffuse, source.diffuse, sizeof material.diffuse);
        std::memcpy(material.ambient, source.ambient, sizeof material.ambient);
        material.indexCount = static_cast<std::uint32_t>(source.faceVertexCount);
        // PMX の描画フラグの 0x01 が両面。PMD には無いので、半透明なら両面にする。
        material.doubleSided = (source.flags & 0x01) != 0 || source.diffuse[3] < 1.0f;
        // コアの doubleSided という欄の中身は、実際には「輪郭線を描く」の印
        //（PMX の描画フラグ 0x10。本家の DrawModelEdgeGeometry がこれで描く材質を選ぶ）。
        material.drawEdge = source.doubleSided != 0 && model->edgeScale > 0.0f;
        // 地面の影: PMX は描画フラグ 0x02 の材質だけ、PMD は全部（本家の DrawModelEdgeGeometry）。
        material.groundShadow = model->physicsMode != 2 || (source.flags & 0x02) != 0;
        // セルフシャドウ: 本家の DrawModelMaterials（影の回）と同じ決まり。PMX は描画フラグの 0x04 が
        // 「影を落とす」、0x08 が「影を受ける」。輪郭線の色が透明な材質と、アルファがちょうど 0.98 の材質は
        // 影を落とさない。輪郭線を描く材質は、面の向きを問わない。PMD は全部が落とし、受ける。
        const bool pmx = model->physicsMode == 2;
        material.castShadow = source.diffuse[3] != 0.9800000190734863f &&
                              (!pmx || (source.edgeColor[3] > 0.0f && (source.flags & 0x04) != 0));
        material.castDoubleSided = source.doubleSided != 0;
        material.receiveShadow = !pmx || (source.flags & 0x08) != 0;
        std::memcpy(material.specular, source.specular, sizeof material.specular);
        material.specularPower = source.specularPower;
        FillTextures(impl_->app, model, source, material);
        view.materials.push_back(std::move(material));
    }
    return view;
}

} // namespace mdssim

// 人型のマッスルのクリップ（.anim、YAML の文字）を読む。
//
// 読むのは m_FloatCurves の曲線だけ（マッスル 95 本と、体の位置 RootT・向き RootQ）。曲線は
// 両側の傾きを使う 3 次の補間（傾きが無限なら段）。30 fps で読み取る。
//
// マッスル → 骨の回転（測った値から作った表 muscle_table.inc を使う）:
//   - 基準の姿勢は「マッスルが全部 0・体がまっすぐ」。骨の回転は、そこからの親に対する回転。
//   - 骨ごとに 3 本の軸（x = ねじれ、y、z）の枠 A を持ち、角度は「値 × 上限（正）／× 下限（負）」。
//     回転は A · Q(x, y, z) · Aᵀ。Q は半角の正接 t で (tx, ty + tx·tz, tz − tx·ty, 1) を正規化したもの。
//   - 腕・前腕・脚・すねのねじれは、骨が一部（半分）を受け持ち、残りは子の骨が先に回る。
// 体:
//   - 腰の向き = 体の向き（RootQ）· Fᵀ。F は、背骨・胸・肩などの向きを重みで平均した「体の枠」
//     （上向きと左右を別の重みで）。マッスルが全部 0 なら F は回転なし。
//   - 腰の位置 = 体の位置（RootT × 大きさ）− 骨の位置の重み付き平均（腰から見た位置）。

#include "motion_math.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <sstream>
#include <unordered_map>

namespace mdsmotion {
namespace {

#include "muscle_table.inc"

bool Fail(std::string* error, const std::string& why) {
    if (error)
        *error = "anim: " + why;
    return false;
}

struct Key {
    float time = 0.0f, value = 0.0f, inSlope = 0.0f, outSlope = 0.0f;
};
using Curve = std::vector<Key>;

float ParseFloat(const std::string& s) {
    if (s.find("Infinity") != std::string::npos || s.find(".Inf") != std::string::npos ||
        s.find(".inf") != std::string::npos)
        return s.find('-') != std::string::npos ? -std::numeric_limits<float>::infinity()
                                                : std::numeric_limits<float>::infinity();
    return std::strtof(s.c_str(), nullptr);
}

std::string Trim(const std::string& s) {
    const std::size_t a = s.find_first_not_of(" \t\r");
    const std::size_t b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

// m_FloatCurves の曲線を名前ごとに。
std::unordered_map<std::string, Curve> ParseCurves(const std::string& text) {
    std::unordered_map<std::string, Curve> curves;
    std::istringstream in(text);
    std::string line;
    bool inFloat = false;
    bool inCurve = false;
    Curve keys;
    Key* cur = nullptr;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        // 2 文字下げの m_ で区切りが変わる（m_FloatCurves の中だけを読む）
        if (line.size() > 4 && line.compare(0, 4, "  m_") == 0) {
            const std::string head = Trim(line.substr(0, line.find(':')));
            inFloat = head == "m_FloatCurves" && Trim(line).find("[]") == std::string::npos;
            inCurve = false;
            continue;
        }
        if (!inFloat)
            continue;
        std::string t = Trim(line);
        if (t == "- curve:" || t == "curve:") {
            inCurve = true;
            keys.clear();
            cur = nullptr;
            continue;
        }
        if (!inCurve)
            continue;
        if (t.compare(0, 2, "- ") == 0)
            t = t.substr(2);
        const std::size_t colon = t.find(':');
        if (colon == std::string::npos)
            continue;
        const std::string key = t.substr(0, colon);
        const std::string value = Trim(t.substr(colon + 1));
        if (key == "time") {
            keys.push_back(Key{});
            cur = &keys.back();
            cur->time = ParseFloat(value);
        } else if (cur != nullptr && !value.empty() && value[0] != '{') {
            if (key == "value")
                cur->value = ParseFloat(value);
            else if (key == "inSlope")
                cur->inSlope = ParseFloat(value);
            else if (key == "outSlope")
                cur->outSlope = ParseFloat(value);
        }
        if (key == "attribute") {
            if (!keys.empty())
                curves[value] = keys;
            inCurve = false;
            cur = nullptr;
        }
    }
    return curves;
}

float Evaluate(const Curve& keys, float t) {
    if (keys.empty())
        return 0.0f;
    if (t <= keys.front().time)
        return keys.front().value;
    if (t >= keys.back().time)
        return keys.back().value;
    // t を越える最初のキーの 1 つ前（頭から数えると、長いクリップでキーの数の 2 乗かかる）。
    const auto after = std::upper_bound(keys.begin() + 1, keys.end(), t,
                                        [](float time, const Key& k) { return time < k.time; });
    const std::size_t i = static_cast<std::size_t>(after - keys.begin()) - 1;
    const Key& a = keys[i];
    const Key& b = keys[i + 1];
    const float dt = b.time - a.time;
    if (dt <= 0.0f)
        return b.value;
    if (std::isinf(a.outSlope) || std::isinf(b.inSlope))
        return a.value; // 段
    const float u = (t - a.time) / dt, u2 = u * u, u3 = u2 * u;
    return (2 * u3 - 3 * u2 + 1) * a.value + (u3 - 2 * u2 + u) * a.outSlope * dt + (-2 * u3 + 3 * u2) * b.value +
           (u3 - u2) * b.inSlope * dt;
}

float FullAngle(int muscle, float v) {
    const TableMuscle& m = kTableMuscles[muscle];
    return (v >= 0.0f ? v * m.max : v * -m.min) * kDegToRad;
}

Mat3 RowsToMat(const float* r) {
    Mat3 m;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            m.m[i][j] = r[i * 3 + j];
    return m;
}

// 骨 1 本の、親に対する回転（基準の姿勢のワールドの軸で）。
Mat3 LocalRotation(const TableBone& b, const float* muscles) {
    Mat3 r;
    if (b.muscle[0] >= 0 || b.muscle[1] >= 0 || b.muscle[2] >= 0) {
        float t[3] = {0, 0, 0};
        for (int k = 0; k < 3; ++k) {
            if (b.muscle[k] < 0)
                continue;
            const float a = FullAngle(b.muscle[k], muscles[b.muscle[k]]) * b.sign[k] * (k == 0 ? b.share : 1.0f);
            t[k] = std::tan(a * 0.5f);
        }
        const Quat q = NormalizeQ({t[0], t[1] + t[0] * t[2], t[2] - t[0] * t[1], 1.0f});
        const Mat3 A = RowsToMat(b.frame);
        r = A * ToMatrix(q) * Transpose(A);
    }
    if (b.handoffFrom >= 0) {
        const float a = FullAngle(b.handoffFrom, muscles[b.handoffFrom]) * b.handoffShare;
        r = ToMatrix(AxisAngle({b.handoffAxis[0], b.handoffAxis[1], b.handoffAxis[2]}, a)) * r;
    }
    return r;
}

// クリップの中の指の名前（LeftHand.Index.1 Stretched）と、体のマッスルの名前。
int MuscleIndex(const std::string& name) {
    for (int i = 0; i < kTableMuscleCount; ++i)
        if (name == kTableMuscles[i].name)
            return i;
    return -1;
}

} // namespace

bool ReadAnim(const std::string& text, HumanoidClip* out, std::string* error) {
    if (text.find("AnimationClip:") == std::string::npos)
        return Fail(error, "アニメーションのクリップではありません");
    const std::unordered_map<std::string, Curve> curves = ParseCurves(text);
    std::vector<const Curve*> muscleCurve(kTableMuscleCount, nullptr);
    int found = 0;
    float duration = 0.0f;
    for (const auto& [name, keys] : curves) {
        duration = std::max(duration, keys.back().time);
        const int i = MuscleIndex(name);
        if (i >= 0) {
            muscleCurve[static_cast<std::size_t>(i)] = &keys;
            ++found;
        }
    }
    if (found == 0)
        return Fail(error, "人型のマッスルの曲線がありません（人型ではないクリップは読めません）");
    const auto curveOf = [&](const char* name) -> const Curve* {
        const auto it = curves.find(name);
        return it == curves.end() ? nullptr : &it->second;
    };
    const Curve* rootT[3] = {curveOf("RootT.x"), curveOf("RootT.y"), curveOf("RootT.z")};
    const Curve* rootQ[4] = {curveOf("RootQ.x"), curveOf("RootQ.y"), curveOf("RootQ.z"), curveOf("RootQ.w")};
    const bool hasT = rootT[0] && rootT[1] && rootT[2];
    const bool hasQ = rootQ[0] && rootQ[1] && rootQ[2] && rootQ[3];

    HumanoidClip clip;
    clip.frameRate = 30.0f;
    clip.frameCount = static_cast<int>(duration * 30.0f + 1e-3f) + 1;
    // 右が +X・上が +Y・前が +Z（左手系）。人の左は -X。
    clip.hasAxes = true;
    clip.axisLeft = {-1, 0, 0};
    clip.axisUp = {0, 1, 0};
    clip.axisFront = {0, 0, 1};
    std::vector<int> trackOf(kTableBoneCount, -1);
    for (int b = 0; b < kTableBoneCount; ++b) {
        if (kTableBones[b].human < 0)
            continue;
        ClipTrack t;
        t.bone = static_cast<HumanBone>(kTableBones[b].human);
        t.restPosition = {kTableBones[b].rest[0], kTableBones[b].rest[1], kTableBones[b].rest[2]};
        t.rotation.reserve(static_cast<std::size_t>(clip.frameCount));
        t.position.reserve(static_cast<std::size_t>(clip.frameCount));
        trackOf[static_cast<std::size_t>(b)] = static_cast<int>(clip.tracks.size());
        clip.tracks.push_back(std::move(t));
    }

    float centerWeight = 0.0f;
    for (int b = 0; b < kTableBoneCount; ++b)
        centerWeight += kTableBones[b].centerWeight;

    std::vector<float> muscles(kTableMuscleCount, 0.0f);
    std::vector<Mat3> world(kTableBoneCount);
    std::vector<Vec3> pos(kTableBoneCount);
    for (int f = 0; f < clip.frameCount; ++f) {
        const float time = static_cast<float>(f) / 30.0f;
        for (int i = 0; i < kTableMuscleCount; ++i)
            muscles[static_cast<std::size_t>(i)] = muscleCurve[static_cast<std::size_t>(i)]
                                                       ? Evaluate(*muscleCurve[static_cast<std::size_t>(i)], time)
                                                       : 0.0f;
        // 腰を回さずに、全部の骨の向きを親から順に。
        for (int b = 0; b < kTableBoneCount; ++b) {
            const TableBone& tb = kTableBones[b];
            const Mat3 local = LocalRotation(tb, muscles.data());
            world[static_cast<std::size_t>(b)] = tb.parent < 0 ? local : world[static_cast<std::size_t>(tb.parent)] * local;
        }
        // 体の枠（上向きと左右の重み付き平均）
        Vec3 up, lateral;
        for (int b = 0; b < kTableBoneCount; ++b) {
            const Mat3& w = world[static_cast<std::size_t>(b)];
            up = up + Vec3{w.m[0][1], w.m[1][1], w.m[2][1]} * kTableBones[b].upWeight;
            lateral = lateral + Vec3{w.m[0][0], w.m[1][0], w.m[2][0]} * kTableBones[b].lateralWeight;
        }
        const Vec3 u = Normalize(up);
        const Vec3 x = Normalize(lateral - u * Dot(lateral, u));
        const Vec3 z = Cross(x, u);
        Mat3 frame;
        const Vec3 cols[3] = {x, u, z};
        for (int c = 0; c < 3; ++c) {
            frame.m[0][c] = cols[c].x;
            frame.m[1][c] = cols[c].y;
            frame.m[2][c] = cols[c].z;
        }
        Quat body{};
        if (hasQ)
            body = NormalizeQ({Evaluate(*rootQ[0], time), Evaluate(*rootQ[1], time), Evaluate(*rootQ[2], time),
                               Evaluate(*rootQ[3], time)});
        const Mat3 hips = ToMatrix(body) * Transpose(frame);
        for (int b = 0; b < kTableBoneCount; ++b)
            world[static_cast<std::size_t>(b)] = hips * world[static_cast<std::size_t>(b)];
        // 位置（腰を原点に置いてから、体の位置に合わせて動かす）
        Vec3 center;
        for (int b = 0; b < kTableBoneCount; ++b) {
            const TableBone& tb = kTableBones[b];
            if (tb.parent < 0) {
                pos[static_cast<std::size_t>(b)] = {};
            } else {
                const TableBone& tp = kTableBones[tb.parent];
                const Vec3 offset{tb.rest[0] - tp.rest[0], tb.rest[1] - tp.rest[1], tb.rest[2] - tp.rest[2]};
                pos[static_cast<std::size_t>(b)] =
                    pos[static_cast<std::size_t>(tb.parent)] + world[static_cast<std::size_t>(tb.parent)] * offset;
            }
            center = center + pos[static_cast<std::size_t>(b)] * tb.centerWeight;
        }
        center = center * (centerWeight > 0.0f ? 1.0f / centerWeight : 0.0f);
        Vec3 hipsPos{kTableBones[0].rest[0], kTableBones[0].rest[1], kTableBones[0].rest[2]};
        if (hasT)
            hipsPos = Vec3{Evaluate(*rootT[0], time), Evaluate(*rootT[1], time), Evaluate(*rootT[2], time)} *
                          kTableHumanScale -
                      center;
        for (int b = 0; b < kTableBoneCount; ++b) {
            const int ti = trackOf[static_cast<std::size_t>(b)];
            if (ti < 0)
                continue;
            ClipTrack& t = clip.tracks[static_cast<std::size_t>(ti)];
            t.rotation.push_back(ToQuat(world[static_cast<std::size_t>(b)]));
            t.position.push_back(hipsPos + pos[static_cast<std::size_t>(b)]);
        }
    }
    *out = std::move(clip);
    return true;
}

} // namespace mdsmotion

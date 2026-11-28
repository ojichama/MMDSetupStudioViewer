// BVH を読む。関節ごとの OFFSET と CHANNELS（位置・オイラー角）からワールドの回転と
// 位置を計算し、人型の骨に当てはまる関節だけを残す。
// 回転のチャンネルは書かれた順に掛ける（Zrotation Xrotation Yrotation なら Rz・Rx・Ry）。
// 根の位置のチャンネルは絶対値（OFFSET に足さない）。座標と単位は元のまま。

#include "motion_math.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace mdsmotion {

const ClipTrack* HumanoidClip::Find(HumanBone bone) const {
    for (const ClipTrack& t : tracks)
        if (t.bone == bone)
            return &t;
    return nullptr;
}

namespace {

enum class Channel { Xpos, Ypos, Zpos, Xrot, Yrot, Zrot };

struct Joint {
    std::string name;
    int parent = -1;
    Vec3 offset;
    std::vector<Channel> channels;
    int firstChannel = 0; // フレームの値の並びの中での位置
};

class Tokens {
public:
    explicit Tokens(const std::string& text) : in_(text) {}
    bool Next(std::string& out) { return static_cast<bool>(in_ >> out); }
    bool Number(float& out) {
        std::string s;
        if (!Next(s))
            return false;
        char* end = nullptr;
        out = std::strtof(s.c_str(), &end);
        return end != s.c_str();
    }
    // 行の残り（関節の名前に空白が入っていることがある）
    std::string RestOfLine() {
        std::string line;
        std::getline(in_, line);
        const std::size_t a = line.find_first_not_of(" \t\r");
        const std::size_t b = line.find_last_not_of(" \t\r");
        return a == std::string::npos ? std::string() : line.substr(a, b - a + 1);
    }

private:
    std::istringstream in_;
};

bool Fail(std::string* error, const std::string& why) {
    if (error)
        *error = "BVH: " + why;
    return false;
}

} // namespace

bool ReadBvh(const std::string& text, HumanoidClip* out, std::string* error) {
    Tokens tok(text);
    std::string w;
    if (!tok.Next(w) || w != "HIERARCHY")
        return Fail(error, "HIERARCHY がありません");

    std::vector<Joint> joints;
    std::vector<int> stack; // 開いている関節（End Site は -1）
    int channelCount = 0;
    int pending = -1; // 名前を読んで { を待っている関節
    while (tok.Next(w)) {
        if (w == "ROOT" || w == "JOINT") {
            Joint j;
            j.name = tok.RestOfLine();
            j.parent = -1;
            for (auto it = stack.rbegin(); it != stack.rend(); ++it)
                if (*it >= 0) {
                    j.parent = *it;
                    break;
                }
            joints.push_back(j);
            pending = static_cast<int>(joints.size()) - 1;
        } else if (w == "End") {
            tok.RestOfLine(); // "Site"
            pending = -2;
        } else if (w == "{") {
            stack.push_back(pending == -2 ? -1 : pending);
            pending = -1;
        } else if (w == "}") {
            if (stack.empty())
                return Fail(error, "{ } の数が合いません");
            stack.pop_back();
        } else if (w == "OFFSET") {
            Vec3 v;
            if (!tok.Number(v.x) || !tok.Number(v.y) || !tok.Number(v.z))
                return Fail(error, "OFFSET の数値が読めません");
            if (!stack.empty() && stack.back() >= 0)
                joints[static_cast<std::size_t>(stack.back())].offset = v;
        } else if (w == "CHANNELS") {
            float countF = 0;
            if (!tok.Number(countF) || stack.empty() || stack.back() < 0)
                return Fail(error, "CHANNELS が読めません");
            Joint& j = joints[static_cast<std::size_t>(stack.back())];
            j.firstChannel = channelCount;
            for (int c = 0; c < static_cast<int>(countF); ++c) {
                std::string name;
                tok.Next(name);
                for (char& ch : name)
                    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                Channel ch;
                if (name == "xposition")
                    ch = Channel::Xpos;
                else if (name == "yposition")
                    ch = Channel::Ypos;
                else if (name == "zposition")
                    ch = Channel::Zpos;
                else if (name == "xrotation")
                    ch = Channel::Xrot;
                else if (name == "yrotation")
                    ch = Channel::Yrot;
                else if (name == "zrotation")
                    ch = Channel::Zrot;
                else
                    return Fail(error, "知らないチャンネル " + name);
                j.channels.push_back(ch);
            }
            channelCount += static_cast<int>(j.channels.size());
        } else if (w == "MOTION") {
            break;
        }
    }
    if (joints.empty())
        return Fail(error, "関節がありません");

    float frames = 0, frameTime = 0;
    if (!tok.Next(w) || w != "Frames:" || !tok.Number(frames))
        return Fail(error, "Frames: がありません");
    if (!tok.Next(w) || w != "Frame" || !tok.Next(w) || w != "Time:" || !tok.Number(frameTime))
        return Fail(error, "Frame Time: がありません");
    const int frameCount = static_cast<int>(frames);
    if (frameCount <= 0 || frameTime <= 0.0f)
        return Fail(error, "フレームがありません");

    std::vector<float> values(static_cast<std::size_t>(frameCount) * channelCount);
    for (float& v : values)
        if (!tok.Number(v))
            return Fail(error, "フレームの数値が足りません");

    // 人型の骨を決める
    std::vector<std::string> names;
    std::vector<int> parents;
    for (const Joint& j : joints) {
        names.push_back(j.name);
        parents.push_back(j.parent);
    }
    const std::vector<int> slot = MapHumanoidJoints(names, parents);

    HumanoidClip clip;
    clip.frameRate = 1.0f / frameTime;
    clip.frameCount = frameCount;
    const std::size_t n = joints.size();
    std::vector<Quat> worldQ(n);
    std::vector<Vec3> worldP(n);

    // 初期姿勢（回転なし、OFFSET だけ）
    std::vector<Vec3> restP(n);
    for (std::size_t i = 0; i < n; ++i) {
        const int p = joints[i].parent;
        restP[i] = p < 0 ? joints[i].offset : restP[static_cast<std::size_t>(p)] + joints[i].offset;
    }
    std::vector<int> trackOf(n, -1);
    for (std::size_t i = 0; i < n; ++i) {
        if (slot[i] < 0)
            continue;
        ClipTrack t;
        t.bone = static_cast<HumanBone>(slot[i]);
        t.restPosition = restP[i];
        t.rotation.reserve(static_cast<std::size_t>(frameCount));
        t.position.reserve(static_cast<std::size_t>(frameCount));
        trackOf[i] = static_cast<int>(clip.tracks.size());
        clip.tracks.push_back(std::move(t));
    }

    for (int f = 0; f < frameCount; ++f) {
        const float* row = values.data() + static_cast<std::size_t>(f) * channelCount;
        // 関節は親が先に出てくるので、前から順に計算できる。
        for (std::size_t i = 0; i < n; ++i) {
            const Joint& j = joints[i];
            Quat local;
            Vec3 translation = j.offset;
            bool hasPosition = false;
            Vec3 position;
            for (std::size_t c = 0; c < j.channels.size(); ++c) {
                const float v = row[j.firstChannel + static_cast<int>(c)];
                switch (j.channels[c]) {
                case Channel::Xpos: position.x = v; hasPosition = true; break;
                case Channel::Ypos: position.y = v; hasPosition = true; break;
                case Channel::Zpos: position.z = v; hasPosition = true; break;
                case Channel::Xrot: local = local * AxisAngle({1, 0, 0}, v * kDegToRad); break;
                case Channel::Yrot: local = local * AxisAngle({0, 1, 0}, v * kDegToRad); break;
                case Channel::Zrot: local = local * AxisAngle({0, 0, 1}, v * kDegToRad); break;
                }
            }
            if (hasPosition)
                translation = position;
            if (j.parent < 0) {
                worldQ[i] = NormalizeQ(local);
                worldP[i] = translation;
            } else {
                const std::size_t p = static_cast<std::size_t>(j.parent);
                worldQ[i] = NormalizeQ(worldQ[p] * local);
                worldP[i] = worldP[p] + Rotate(worldQ[p], translation);
            }
            if (trackOf[i] >= 0) {
                ClipTrack& t = clip.tracks[static_cast<std::size_t>(trackOf[i])];
                t.rotation.push_back(worldQ[i]);
                t.position.push_back(worldP[i]);
            }
        }
    }
    *out = std::move(clip);
    return true;
}

bool IsHumanoidMotionPath(const std::string& path) {
    std::string ext;
    const std::size_t dot = path.find_last_of('.');
    if (dot != std::string::npos)
        for (char c : path.substr(dot))
            ext += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ext == ".bvh" || ext == ".vrma" || ext == ".fbx" || ext == ".anim";
}

bool ReadHumanoidMotion(const std::string& path, HumanoidClip* out, std::string* error) {
    if (!IsHumanoidMotionPath(path))
        return Fail(error, "読めない形式です: " + path);
    // パスは UTF-8（Windows の日本語のフォルダでも開けるよう u8path で）。
    std::ifstream in(std::filesystem::u8path(path), std::ios::binary | std::ios::ate);
    if (!in)
        return Fail(error, "開けません: " + path);
    // 大きさを測って一度に読む（ストリームから写すと、100 MB を越える .anim で何度も写すことになる）。
    std::string bytes(static_cast<std::size_t>(std::max<std::streamoff>(in.tellg(), 0)), '\0');
    in.seekg(0);
    in.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    bytes.resize(static_cast<std::size_t>(std::max<std::streamsize>(in.gcount(), 0)));
    // 中身で見分ける（glTF のバイナリは先頭が "glTF"）。
    if (bytes.compare(0, 4, "glTF") == 0)
        return ReadVrma(std::vector<std::uint8_t>(bytes.begin(), bytes.end()), out, error);
    // マッスルのクリップ（YAML の文字）
    if (bytes.find("AnimationClip:") != std::string::npos && bytes.find("m_FloatCurves") != std::string::npos)
        return ReadAnim(bytes, out, error);
    // FBX はバイナリ（"Kaydara FBX Binary"）と文字の形式があるので、拡張子で決める。
    {
        std::string ext;
        const std::size_t dot = path.find_last_of('.');
        if (dot != std::string::npos)
            for (char c : path.substr(dot))
                ext += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (ext == ".fbx" || bytes.compare(0, 18, "Kaydara FBX Binary") == 0)
            return ReadFbx(std::vector<std::uint8_t>(bytes.begin(), bytes.end()), out, error);
    }
    return ReadBvh(bytes, out, error);
}

} // namespace mdsmotion

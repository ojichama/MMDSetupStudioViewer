#pragma once

// テスト用: 小さな FBX（文字の形式、7.4）を組み立てる。骨（LimbNode）の親子と既定の移動、
// 骨の回転・移動のアニメーション（直線補間）、それと骨ではない節（メッシュ）を持てる。

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace fbxtest {

class Builder {
public:
    // parent が -1 なら根。戻り値は骨の番号。
    int AddBone(const std::string& name, int parent, float x, float y, float z) {
        bones_.push_back({name, parent, {x, y, z}, false});
        return static_cast<int>(bones_.size()) - 1;
    }
    // 骨ではない節（メッシュの入れ物など）。
    int AddMeshNode(const std::string& name, int parent) {
        bones_.push_back({name, parent, {0, 0, 0}, true});
        return static_cast<int>(bones_.size()) - 1;
    }
    // channel: 'R'（回転・度）か 'T'（移動）。axis: 0 = X、1 = Y、2 = Z。times は秒。
    void Animate(int bone, char channel, int axis, const std::vector<float>& times, const std::vector<float>& values) {
        curves_.push_back({bone, channel, axis, times, values});
    }

    std::string Build() const {
        std::string s = "; FBX 7.4.0 project file\n"
                        "FBXHeaderExtension:  {\n\tFBXHeaderVersion: 1003\n\tFBXVersion: 7400\n}\n"
                        "GlobalSettings:  {\n\tVersion: 1000\n\tProperties70:  {\n"
                        "\t\tP: \"UpAxis\", \"int\", \"Integer\", \"\",1\n"
                        "\t\tP: \"UnitScaleFactor\", \"double\", \"Number\", \"\",1\n\t}\n}\n"
                        "Objects:  {\n";
        std::string conn = "Connections:  {\n";
        float end = 0.0f;
        for (const Curve& c : curves_)
            for (float t : c.times)
                end = std::max(end, t);
        for (std::size_t i = 0; i < bones_.size(); ++i) {
            const Bone& b = bones_[i];
            const long long id = ModelId(i);
            s += "\tModel: " + std::to_string(id) + ", \"Model::" + b.name + "\", \"" + (b.mesh ? "Mesh" : "LimbNode") +
                 "\" {\n\t\tVersion: 232\n\t\tProperties70:  {\n\t\t\tP: \"Lcl Translation\", \"Lcl Translation\", \"\", \"A\"," +
                 Num(b.t[0]) + "," + Num(b.t[1]) + "," + Num(b.t[2]) + "\n\t\t}\n\t}\n";
            if (!b.mesh) {
                s += "\tNodeAttribute: " + std::to_string(id + 500) + ", \"NodeAttribute::" + b.name +
                     "\", \"LimbNode\" {\n\t\tTypeFlags: \"Skeleton\"\n\t}\n";
                conn += "\tC: \"OO\"," + std::to_string(id + 500) + "," + std::to_string(id) + "\n";
            }
            conn += "\tC: \"OO\"," + std::to_string(id) + "," + (b.parent < 0 ? std::string("0") : std::to_string(ModelId(static_cast<std::size_t>(b.parent)))) + "\n";
        }
        const long long stack = 900000, layer = 900001;
        const std::string stop = std::to_string(Ticks(end));
        s += "\tAnimationStack: " + std::to_string(stack) + ", \"AnimStack::Take 001\", \"\" {\n\t\tProperties70:  {\n"
             "\t\t\tP: \"LocalStart\", \"KTime\", \"Time\", \"\",0\n\t\t\tP: \"LocalStop\", \"KTime\", \"Time\", \"\"," + stop +
             "\n\t\t\tP: \"ReferenceStart\", \"KTime\", \"Time\", \"\",0\n\t\t\tP: \"ReferenceStop\", \"KTime\", \"Time\", \"\"," + stop +
             "\n\t\t}\n\t}\n";
        s += "\tAnimationLayer: " + std::to_string(layer) + ", \"AnimLayer::BaseLayer\", \"\" {\n\t}\n";
        conn += "\tC: \"OO\"," + std::to_string(layer) + "," + std::to_string(stack) + "\n";
        // 骨と種類（R・T）ごとに 1 つの曲線のまとまり
        for (std::size_t i = 0; i < bones_.size(); ++i) {
            for (char ch : {'R', 'T'}) {
                bool any = false;
                for (const Curve& c : curves_)
                    any = any || (c.bone == static_cast<int>(i) && c.channel == ch);
                if (!any)
                    continue;
                const long long node = 700000 + static_cast<long long>(i) * 10 + (ch == 'R' ? 1 : 2);
                const Bone& b = bones_[i];
                const float d[3] = {ch == 'R' ? 0.0f : b.t[0], ch == 'R' ? 0.0f : b.t[1], ch == 'R' ? 0.0f : b.t[2]};
                s += "\tAnimationCurveNode: " + std::to_string(node) + ", \"AnimCurveNode::" + ch +
                     "\", \"\" {\n\t\tProperties70:  {\n";
                for (int a = 0; a < 3; ++a)
                    s += std::string("\t\t\tP: \"d|") + "XYZ"[a] + "\", \"Number\", \"\", \"A\"," + Num(d[a]) + "\n";
                s += "\t\t}\n\t}\n";
                conn += "\tC: \"OO\"," + std::to_string(node) + "," + std::to_string(layer) + "\n";
                conn += "\tC: \"OP\"," + std::to_string(node) + "," + std::to_string(ModelId(i)) + ", \"" +
                        (ch == 'R' ? "Lcl Rotation" : "Lcl Translation") + "\"\n";
                for (std::size_t k = 0; k < curves_.size(); ++k) {
                    const Curve& c = curves_[k];
                    if (c.bone != static_cast<int>(i) || c.channel != ch)
                        continue;
                    const long long curve = 800000 + static_cast<long long>(k);
                    std::string times, values;
                    for (std::size_t j = 0; j < c.times.size(); ++j) {
                        times += (j ? "," : "") + std::to_string(Ticks(c.times[j]));
                        values += (j ? "," : "") + Num(c.values[j]);
                    }
                    const std::string n = std::to_string(c.times.size());
                    s += "\tAnimationCurve: " + std::to_string(curve) + ", \"AnimCurve::\", \"\" {\n\t\tDefault: 0\n\t\tKeyVer: 4008\n"
                         "\t\tKeyTime: *" + n + " {\n\t\t\ta: " + times + "\n\t\t}\n"
                         "\t\tKeyValueFloat: *" + n + " {\n\t\t\ta: " + values + "\n\t\t}\n"
                         "\t\tKeyAttrFlags: *1 {\n\t\t\ta: 4\n\t\t}\n"
                         "\t\tKeyAttrDataFloat: *4 {\n\t\t\ta: 0,0,0,0\n\t\t}\n"
                         "\t\tKeyAttrRefCount: *1 {\n\t\t\ta: " + n + "\n\t\t}\n\t}\n";
                    conn += "\tC: \"OP\"," + std::to_string(curve) + "," + std::to_string(node) + ", \"d|" + "XYZ"[c.axis] + "\"\n";
                }
            }
        }
        s += "}\n" + conn + "}\n";
        return s;
    }

private:
    struct Bone {
        std::string name;
        int parent;
        float t[3];
        bool mesh;
    };
    struct Curve {
        int bone;
        char channel;
        int axis;
        std::vector<float> times, values;
    };
    static long long ModelId(std::size_t i) { return 100000 + static_cast<long long>(i) * 10; }
    static long long Ticks(float seconds) { return static_cast<long long>(seconds * 46186158000.0 + 0.5); }
    static std::string Num(float v) {
        char b[32];
        std::snprintf(b, sizeof b, "%.9g", v);
        return b;
    }
    std::vector<Bone> bones_;
    std::vector<Curve> curves_;
};

} // namespace fbxtest

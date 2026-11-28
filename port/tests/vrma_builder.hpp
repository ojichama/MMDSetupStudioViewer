#pragma once

// テスト用: 小さな .vrma（glTF のバイナリ）を組み立てる。
// 節（node）の並びと、人型の骨の対応と、1 本のアニメーション（直線補間）だけを持つ。

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace vrmatest {

struct Node {
    std::string name;
    std::vector<int> children;
    float translation[3] = {0, 0, 0};
    float rotation[4] = {0, 0, 0, 1}; // x, y, z, w
    bool hasTranslation = false;
    bool hasRotation = false;
};

struct Channel {
    int node;
    bool rotation;                // false なら translation
    std::vector<float> times;     // 秒
    std::vector<float> values;    // rotation: 4 個ずつ、translation: 3 個ずつ
};

class Builder {
public:
    int AddNode(const std::string& name, std::initializer_list<float> t = {}, std::initializer_list<float> r = {}) {
        Node n;
        n.name = name;
        if (t.size() == 3) {
            std::copy(t.begin(), t.end(), n.translation);
            n.hasTranslation = true;
        }
        if (r.size() == 4) {
            std::copy(r.begin(), r.end(), n.rotation);
            n.hasRotation = true;
        }
        nodes_.push_back(n);
        return static_cast<int>(nodes_.size()) - 1;
    }
    void Child(int parent, int child) { nodes_[static_cast<std::size_t>(parent)].children.push_back(child); }
    void Human(const std::string& vrmName, int node) { human_[vrmName] = node; }
    void Animate(const Channel& c) { channels_.push_back(c); }

    std::vector<std::uint8_t> Build() const {
        std::vector<std::uint8_t> bin;
        std::string accessors, views, samplers, chans;
        int acc = 0;
        const auto addAccessor = [&](const std::vector<float>& data, const char* type, int count, bool minmax) {
            while (bin.size() % 4)
                bin.push_back(0);
            const std::size_t offset = bin.size();
            const auto* p = reinterpret_cast<const std::uint8_t*>(data.data());
            bin.insert(bin.end(), p, p + data.size() * 4);
            if (!views.empty())
                views += ",";
            views += "{\"buffer\":0,\"byteOffset\":" + std::to_string(offset) +
                     ",\"byteLength\":" + std::to_string(data.size() * 4) + "}";
            if (!accessors.empty())
                accessors += ",";
            accessors += "{\"bufferView\":" + std::to_string(acc) + ",\"componentType\":5126,\"count\":" +
                         std::to_string(count) + ",\"type\":\"" + type + "\"";
            if (minmax)
                accessors += ",\"min\":[" + std::to_string(data.front()) + "],\"max\":[" + std::to_string(data.back()) + "]";
            accessors += "}";
            return acc++;
        };
        for (std::size_t i = 0; i < channels_.size(); ++i) {
            const Channel& c = channels_[i];
            const int in = addAccessor(c.times, "SCALAR", static_cast<int>(c.times.size()), true);
            const int out = addAccessor(c.values, c.rotation ? "VEC4" : "VEC3", static_cast<int>(c.times.size()), false);
            if (i) {
                samplers += ",";
                chans += ",";
            }
            samplers += "{\"input\":" + std::to_string(in) + ",\"output\":" + std::to_string(out) +
                        ",\"interpolation\":\"LINEAR\"}";
            chans += "{\"sampler\":" + std::to_string(i) + ",\"target\":{\"node\":" + std::to_string(c.node) +
                     ",\"path\":\"" + (c.rotation ? "rotation" : "translation") + "\"}}";
        }
        std::string nodes;
        for (std::size_t i = 0; i < nodes_.size(); ++i) {
            const Node& n = nodes_[i];
            if (i)
                nodes += ",";
            nodes += "{\"name\":\"" + n.name + "\"";
            if (!n.children.empty()) {
                nodes += ",\"children\":[";
                for (std::size_t k = 0; k < n.children.size(); ++k)
                    nodes += (k ? "," : "") + std::to_string(n.children[k]);
                nodes += "]";
            }
            if (n.hasTranslation)
                nodes += ",\"translation\":[" + Num(n.translation[0]) + "," + Num(n.translation[1]) + "," +
                         Num(n.translation[2]) + "]";
            if (n.hasRotation)
                nodes += ",\"rotation\":[" + Num(n.rotation[0]) + "," + Num(n.rotation[1]) + "," +
                         Num(n.rotation[2]) + "," + Num(n.rotation[3]) + "]";
            nodes += "}";
        }
        std::string human;
        for (const auto& [name, node] : human_) {
            if (!human.empty())
                human += ",";
            human += "\"" + name + "\":{\"node\":" + std::to_string(node) + "}";
        }
        while (bin.size() % 4)
            bin.push_back(0);
        std::string json = "{\"asset\":{\"version\":\"2.0\"},\"extensionsUsed\":[\"VRMC_vrm_animation\"],"
                           "\"extensions\":{\"VRMC_vrm_animation\":{\"specVersion\":\"1.0\",\"humanoid\":{\"humanBones\":{" +
                           human + "}}}},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[" + nodes +
                           "],\"buffers\":[{\"byteLength\":" + std::to_string(bin.size()) +
                           "}],\"bufferViews\":[" + views + "],\"accessors\":[" + accessors +
                           "],\"animations\":[{\"channels\":[" + chans + "],\"samplers\":[" + samplers + "]}]}";
        while (json.size() % 4)
            json += ' ';
        std::vector<std::uint8_t> glb;
        const auto u32 = [&](std::uint32_t v) {
            for (int i = 0; i < 4; ++i)
                glb.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
        };
        glb.insert(glb.end(), {'g', 'l', 'T', 'F'});
        u32(2);
        u32(static_cast<std::uint32_t>(12 + 8 + json.size() + 8 + bin.size()));
        u32(static_cast<std::uint32_t>(json.size()));
        glb.insert(glb.end(), {'J', 'S', 'O', 'N'});
        glb.insert(glb.end(), json.begin(), json.end());
        u32(static_cast<std::uint32_t>(bin.size()));
        glb.insert(glb.end(), {'B', 'I', 'N', 0});
        glb.insert(glb.end(), bin.begin(), bin.end());
        return glb;
    }

private:
    static std::string Num(float v) {
        char b[32];
        std::snprintf(b, sizeof b, "%.9g", v);
        return b;
    }
    std::vector<Node> nodes_;
    std::map<std::string, int> human_;
    std::vector<Channel> channels_;
};

} // namespace vrmatest

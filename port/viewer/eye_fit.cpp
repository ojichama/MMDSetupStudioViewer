#include "eye_fit.hpp"

#include <algorithm>
#include <array>
#include <map>

namespace mdsviewer {
namespace {

struct Box {
    float low[2] = {1.0e9f, 1.0e9f}, high[2] = {-1.0e9f, -1.0e9f};

    void Add(const float point[2]) {
        for (int c = 0; c < 2; ++c) {
            low[c] = std::min(low[c], point[c]);
            high[c] = std::max(high[c], point[c]);
        }
    }
    void Add(const Box& other) {
        Add(other.low);
        Add(other.high);
    }
    float Area() const { return (high[0] - low[0]) * (high[1] - low[1]); }
    // 小さいほうの 3 割より広く重なっていれば、同じ瞳の絵とみなす。
    bool Same(const Box& other) const {
        const float w = std::min(high[0], other.high[0]) - std::max(low[0], other.low[0]);
        const float h = std::min(high[1], other.high[1]) - std::max(low[1], other.low[1]);
        return w > 0.0f && h > 0.0f && w * h > 0.3f * std::min(Area(), other.Area());
    }
};

bool Contains(const std::string& text, const char* const* words) {
    for (; *words != nullptr; ++words)
        if (text.find(*words) != std::string::npos)
            return true;
    return false;
}

} // namespace

EyeFit FitEyes(const std::vector<float>& uv, const std::vector<std::size_t>& corners) {
    const std::size_t count = uv.size() / 2;
    std::vector<std::size_t> parent(count);
    for (std::size_t i = 0; i < count; ++i)
        parent[i] = i;
    const auto root = [&parent](std::size_t i) {
        while (parent[i] != i)
            i = parent[i] = parent[parent[i]];
        return i;
    };
    for (std::size_t i = 0; i + 2 < corners.size(); i += 3) {
        if (corners[i] >= count || corners[i + 1] >= count || corners[i + 2] >= count)
            continue;
        parent[root(corners[i + 1])] = root(corners[i]);
        parent[root(corners[i + 2])] = root(corners[i]);
    }
    std::map<std::size_t, Box> parts;
    for (std::size_t corner : corners)
        if (corner < count)
            parts[root(corner)].Add(&uv[corner * 2]);
    std::vector<Box> boxes;
    for (const auto& part : parts)
        boxes.push_back(part.second);
    // 重なるものをまとめる（まとめて広がった箱が、また別のものと重なることもあるので、変わらなくなるまで）。
    for (bool merged = true; merged;) {
        merged = false;
        for (std::size_t a = 0; a < boxes.size() && !merged; ++a)
            for (std::size_t b = a + 1; b < boxes.size() && !merged; ++b)
                if (boxes[a].Same(boxes[b])) {
                    boxes[a].Add(boxes[b]);
                    boxes.erase(boxes.begin() + static_cast<std::ptrdiff_t>(b));
                    merged = true;
                }
    }
    std::sort(boxes.begin(), boxes.end(), [](const Box& a, const Box& b) { return a.Area() > b.Area(); });
    EyeFit fit;
    for (const Box& box : boxes) {
        // 2 つ目は、1 つ目の 4 割より大きいときだけ（小さい飾りの面を瞳と取り違えない）。
        if (fit.count == 2 || !(box.Area() > 0.0f) || box.Area() < boxes[0].Area() * 0.4f)
            break;
        for (int c = 0; c < 2; ++c) {
            fit.center[fit.count][c] = (box.low[c] + box.high[c]) * 0.5f;
            const float half = (box.high[c] - box.low[c]) * 0.5f;
            fit.radius = fit.radius > 0.0f ? std::min(fit.radius, half) : half;
        }
        ++fit.count;
    }
    if (fit.count == 2 && fit.center[0][0] > fit.center[1][0]) // 画像の左にあるものを 1 つ目に
        std::swap(fit.center[0], fit.center[1]);
    return fit;
}

int PickEyeMaterial(const std::vector<int>& members, const std::vector<std::string>& names,
                    const std::vector<std::size_t>& sizes) {
    static const char* const kEye[] = {"瞳", "虹彩", "目", "iris", "Iris", "eye", "Eye", "EYE", "pupil", nullptr};
    static const char* const kBest[] = {"瞳", "虹彩", "iris", "Iris", nullptr};
    static const char* const kNot[] = {"白目", "ハイライト", "光", "まつ", "睫", "眉", "まゆ", "影", "brow", "Brow",
                                       "lash", "Lash", "white", "White", "hi", "Hi", "HL", "shadow", "Shadow", nullptr};
    int best = -1, bestRank = -1;
    for (int member : members) {
        if (member < 0 || member >= static_cast<int>(sizes.size()) || sizes[member] == 0)
            continue;
        const std::string name = member < static_cast<int>(names.size()) ? names[member] : std::string();
        const int rank = Contains(name, kNot) ? 0 : Contains(name, kBest) ? 3 : Contains(name, kEye) ? 2 : 1;
        if (rank > bestRank || (rank == bestRank && sizes[member] > sizes[best])) {
            best = member;
            bestRank = rank;
        }
    }
    return best;
}

} // namespace mdsviewer

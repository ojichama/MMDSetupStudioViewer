#include "material_view.hpp"

#include <algorithm>

namespace mdsviewer {
namespace {
// names の中で、index 番目と同じ名前のもののうち、何番目か。
int Order(const std::vector<std::string>& names, std::size_t index) {
    int order = 0;
    for (std::size_t i = 0; i < index; ++i)
        order += names[i] == names[index] ? 1 : 0;
    return order;
}
} // namespace

void MaterialView::Open(const std::string& modelPath, const std::vector<std::string>& names) {
    std::vector<bool> next(names.size(), false);
    if (modelPath == modelPath_) {
        const bool sameCount = names.size() == names_.size();
        for (std::size_t i = 0; i < names_.size(); ++i) {
            if (!hidden_[i])
                continue;
            if (names_[i].empty()) {
                if (sameCount)
                    next[i] = true;
                continue;
            }
            const int order = Order(names_, i);
            for (std::size_t k = 0; k < names.size(); ++k)
                if (names[k] == names_[i] && Order(names, k) == order)
                    next[k] = true;
        }
    }
    modelPath_ = modelPath;
    names_ = names;
    hidden_ = next;
}

bool MaterialView::Shown(int material) const {
    return material < 0 || material >= static_cast<int>(hidden_.size()) || !hidden_[static_cast<std::size_t>(material)];
}

void MaterialView::Set(int material, bool shown) {
    if (material >= 0 && material < static_cast<int>(hidden_.size()))
        hidden_[static_cast<std::size_t>(material)] = !shown;
}

void MaterialView::Only(const std::vector<int>& materials) {
    std::fill(hidden_.begin(), hidden_.end(), true);
    for (int material : materials)
        Set(material, true);
}

bool MaterialView::IsOnly(const std::vector<int>& materials) const {
    for (std::size_t i = 0; i < hidden_.size(); ++i)
        if (hidden_[i] == (std::find(materials.begin(), materials.end(), static_cast<int>(i)) != materials.end()))
            return false;
    return true;
}

void MaterialView::ShowAll() { std::fill(hidden_.begin(), hidden_.end(), false); }

int MaterialView::HiddenCount() const { return static_cast<int>(std::count(hidden_.begin(), hidden_.end(), true)); }

} // namespace mdsviewer

#include "ray_pmm.hpp"

#include "pmm_writer.hpp"
#include "shift_jis.hpp"

#include <SDL3/SDL.h>

#include <algorithm>

namespace mdsviewer {

namespace {

std::string Join(const std::string& folder, const std::string& name) {
    if (folder.empty())
        return name;
    const char last = folder.back();
    return folder + (last == '/' || last == '\\' ? "" : "/") + name;
}

std::string Windows(std::string path) {
    std::replace(path.begin(), path.end(), '/', '\\');
    return path;
}

std::string Lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool EndsWith(const std::string& s, const std::string& tail) {
    return s.size() >= tail.size() && Lower(s.substr(s.size() - tail.size())) == Lower(tail);
}

} // namespace

RayParts FindRayParts(const std::string& root, const std::string& sky, const std::vector<std::string>& skyFiles,
                      bool (*exists)(const std::string&)) {
    RayParts parts;
    parts.rayX = Join(root, "ray.x");
    parts.controller = Join(root, "ray_controller.pmx");
    parts.mainFolder = Join(root, "Main");
    const std::string skyFolder = Join(Join(root, "Skybox"), sky);
    // 空のモデル: そのフォルダの .pmx（「Sky with box.pmx」を先に）。
    std::string model;
    for (const std::string& name : skyFiles)
        if (EndsWith(name, ".pmx") && (model.empty() || Lower(name) == "sky with box.pmx"))
            model = name;
    // Main タブ: モデルと同じ名前の .fx。EnvLightMap: 「Sky with lighting.fx」、無ければ名前に lighting を含む .fx
    //（回転つき・速いものは後回し）。
    std::string main, light;
    const std::string stem = model.empty() ? std::string() : model.substr(0, model.size() - 4);
    for (const std::string& name : skyFiles) {
        if (!EndsWith(name, ".fx"))
            continue;
        const std::string low = Lower(name);
        if (low == Lower(stem) + ".fx")
            main = name;
        if (low == "sky with lighting.fx")
            light = name;
        else if (light.empty() && low.find("lighting") != std::string::npos && low.find("rotation") == std::string::npos &&
                 low.find("fast") == std::string::npos)
            light = name;
    }
    if (!model.empty())
        parts.sky = Join(skyFolder, model);
    if (!main.empty())
        parts.skyFx = Join(skyFolder, main);
    if (!light.empty())
        parts.skyLight = Join(skyFolder, light);
    std::string missing;
    for (const std::string& path : {parts.rayX, parts.controller})
        if (!exists(path))
            missing += "\n  " + path;
    if (parts.sky.empty() || parts.skyFx.empty() || parts.skyLight.empty())
        missing += "\n  " + skyFolder + " の空のモデル（.pmx）と .fx";
    if (!missing.empty())
        parts.message = "ray-mmd のフォルダに、次のものがありません:" + missing;
    return parts;
}

std::string BuildRayEmm(const RayEmmInput& in) {
    const std::string nl = "\r\n";
    std::string t = "[Info]" + nl + "Version = 3" + nl + nl;
    t += "[Object]" + nl;
    t += "Acs1 = " + Windows(in.parts.rayX) + nl;
    t += "Pmd2 = " + Windows(in.model) + nl;
    t += "Pmd3 = " + Windows(in.parts.controller) + nl;
    t += "Pmd4 = " + Windows(in.parts.sky) + nl + nl;
    // Main タブ。
    t += "[Effect]" + nl + "Default = none" + nl;
    // モデルの Main タブ: 材質ごとの main の .fx（無ければ none）。
    if (in.mainFx.empty()) {
        t += "Pmd2 = none" + nl;
    } else {
        t += "Pmd2 = " + Windows(in.mainFx[0]) + nl + "Pmd2.show = true" + nl;
        for (std::size_t i = 0; i < in.mainFx.size(); ++i)
            t += "Pmd2[" + std::to_string(i) + "] = " + Windows(in.mainFx[i]) + nl;
    }
    t += "Pmd3 = none" + nl;
    t += "Pmd4 = " + Windows(in.parts.skyFx) + nl + "Pmd4.show = true" + nl + nl;
    // MaterialMap: 材質ごとの .fx。
    t += "[Effect@MaterialMap]" + nl + "Owner = Acs1" + nl + "Acs1.show = false" + nl;
    if (!in.materialFx.empty())
        t += "Pmd2 = " + Windows(in.materialFx[0]) + nl;
    t += "Pmd2.show = true" + nl;
    for (std::size_t i = 0; i < in.materialFx.size(); ++i)
        t += "Pmd2[" + std::to_string(i) + "] = " + Windows(in.materialFx[i]) + nl;
    t += nl;
    // EnvLightMap: 空の明かり。
    t += "[Effect@EnvLightMap]" + nl + "Owner = Acs1" + nl + "Acs1.show = false" + nl;
    t += "Pmd4 = " + Windows(in.parts.skyLight) + nl + "Pmd4.show = true" + nl + nl;
    // PSSM1〜4: 影を落とさない材質のチェックを外す（ほかは ray-mmd の既定）。
    bool anyOff = false;
    for (bool cast : in.castShadow)
        anyOff = anyOff || !cast;
    if (anyOff)
        for (int split = 1; split <= 4; ++split) {
            t += "[Effect@PSSM" + std::to_string(split) + "]" + nl + "Owner = Acs1" + nl + "Acs1.show = false" + nl;
            for (std::size_t i = 0; i < in.castShadow.size(); ++i)
                if (!in.castShadow[i])
                    t += "Pmd2[" + std::to_string(i) + "].show = false" + nl;
            t += nl;
        }
    return t;
}

namespace {
bool FileExists(const std::string& path) {
    SDL_PathInfo info{};
    return SDL_GetPathInfo(path.c_str(), &info) && info.type == SDL_PATHTYPE_FILE;
}

std::string LoadBytes(const std::string& path) {
    std::size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (data == nullptr)
        return std::string();
    std::string out(static_cast<const char*>(data), size);
    SDL_free(data);
    return out;
}

std::vector<std::string> FilesIn(const std::string& folder) {
    std::vector<std::string> names;
    int count = 0;
    char** found = SDL_GlobDirectory(folder.c_str(), nullptr, 0, &count);
    for (int i = 0; found != nullptr && i < count; ++i)
        names.push_back(found[i]);
    SDL_free(found);
    return names;
}
} // namespace

RayPmmResult WriteRayPmm(const RayPmmRequest& request) {
    RayPmmResult result;
    const RayLook& ray = *request.ray;
    if (ray.root.empty()) {
        result.message = "ray-mmd のフォルダが決まっていません";
        return result;
    }
    const RayParts parts = FindRayParts(ray.root, ray.sky, FilesIn(Join(Join(ray.root, "Skybox"), ray.sky)), FileExists);
    if (!parts.message.empty()) {
        result.message = parts.message;
        return result;
    }
    // モデル・ray_controller・空のモデルを読む（名前・ボーン・モーフ・IK など）。
    PmmScene scene;
    const std::pair<std::string, std::vector<std::pair<std::string, float>>> models[3] = {
        {request.modelPath, {}}, {parts.controller, RayControllerMorphs(ray.scene)}, {parts.sky, RaySkyMorphs(ray.scene)}};
    for (const auto& [path, morphs] : models) {
        const std::string bytes = LoadBytes(path);
        PmmModel model;
        model.info = ReadPmxForPmm(bytes.data(), bytes.size());
        model.path = path;
        model.morphValues = morphs;
        if (!model.info.ok) {
            result.message = "PMX として読めません: " + path;
            return result;
        }
        scene.models.push_back(model);
    }
    scene.accessories.push_back({parts.rayX});
    std::copy(request.cameraTarget, request.cameraTarget + 3, scene.cameraTarget);
    std::copy(request.cameraRotation, request.cameraRotation + 3, scene.cameraRotation);
    scene.cameraDistance = request.cameraDistance;
    scene.fov = request.fov;
    std::copy(request.lightDirection, request.lightDirection + 3, scene.lightDirection);
    // ray-mmd は、MMD のセルフ影と地面の影を使わない。
    scene.selfShadowMode = 0;
    scene.groundShadow = false;

    // 割り当て: 材質ごとに、書き出した ray フォルダの .fx。
    const std::size_t slash = request.modelPath.find_last_of("/\\");
    const std::string folder = slash == std::string::npos ? std::string() : request.modelPath.substr(0, slash + 1);
    const std::string file = slash == std::string::npos ? request.modelPath : request.modelPath.substr(slash + 1);
    const std::string stem = file.substr(0, file.find_last_of('.'));
    const std::map<int, std::string> stems = RayFxStems(*request.look, request.materialCount);
    RayEmmInput emm;
    emm.model = request.modelPath;
    emm.parts = parts;
    for (int i = 0; i < request.materialCount; ++i) {
        const int group = request.look->GroupOf(i);
        const auto found = stems.find(group);
        const std::string fx = folder + "ray/" + (found != stems.end() ? found->second : stems.at(0)) + ".fx";
        if (!FileExists(fx)) {
            result.message = "材質の .fx がありません（先に書き出してください）: " + fx;
            return result;
        }
        emm.materialFx.push_back(fx);
        emm.castShadow.push_back(ray.Get(group).castShadow);
        const int main = std::min(std::max(ray.Get(group).mainFx, 0), kRayMainCount - 1);
        const std::string mainPath = Join(parts.mainFolder, kRayMains[main].file);
        if (!FileExists(mainPath)) {
            result.message = "ray-mmd の Main フォルダに、次の .fx がありません: " + mainPath;
            return result;
        }
        emm.mainFx.push_back(mainPath);
    }
    const std::string pmm = WritePmm(scene);
    const std::string emmText = ToShiftJis(BuildRayEmm(emm));
    result.pmmPath = folder + stem + "_ray.pmm";
    const std::string emmPath = folder + stem + "_ray.emm";
    if (!SDL_SaveFile(result.pmmPath.c_str(), pmm.data(), pmm.size()) || !SDL_SaveFile(emmPath.c_str(), emmText.data(), emmText.size())) {
        result.message = std::string("書き込めません: ") + SDL_GetError();
        return result;
    }
    result.ok = true;
    result.message = "MMD の場面を書き出しました: " + stem + "_ray.pmm（MME の割り当て " + stem + "_ray.emm も）";
    return result;
}

std::vector<std::pair<std::string, float>> RayControllerMorphs(const RayScene& scene) {
    // ray_advanced.conf: 露出 2〜8、照明 1〜10。
    float plus = 0.0f, minus = 0.0f;
    std::vector<std::pair<std::string, float>> morphs;
    RayMorphPair(scene.exposure, 2.0f, 8.0f, plus, minus);
    morphs.push_back({"Exposure+", plus});
    morphs.push_back({"Exposure-", minus});
    RayMorphPair(scene.sunIntensity, 1.0f, 10.0f, plus, minus);
    morphs.push_back({"SunLight+", plus});
    morphs.push_back({"SunLight-", minus});
    morphs.push_back({"SunShadowR+", scene.shadowColor[0]});
    morphs.push_back({"SunShadowG+", scene.shadowColor[1]});
    morphs.push_back({"SunShadowB+", scene.shadowColor[2]});
    return morphs;
}

std::vector<std::pair<std::string, float>> RaySkyMorphs(const RayScene& scene) {
    // ray_advanced.conf: 空の明かり 1〜2π。
    const float high = 6.2831852f;
    float plus = 0.0f, minus = 0.0f;
    std::vector<std::pair<std::string, float>> morphs;
    const std::pair<const char*, float> items[3] = {{"EnvDiffLight", scene.envDiffuse}, {"EnvSpecLight", scene.envSpecular},
                                                    {"EnvSSSLight", scene.envSss}};
    for (const auto& [name, value] : items) {
        RayMorphPair(value, 1.0f, high, plus, minus);
        morphs.push_back({std::string(name) + "+", plus});
        morphs.push_back({std::string(name) + "-", minus});
    }
    return morphs;
}

} // namespace mdsviewer

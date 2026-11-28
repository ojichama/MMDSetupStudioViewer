// 関節の名前と親子から、人型の骨を決める。
// 前置きつき（rig:LeftUpLeg）、関節の呼び方（LeftHip・LeftCollar）、1 文字の左右（LThumb）、
// VRM（J_Bip_L_UpperArm）、後ろに左右（upper_arm.L・UpperArm_L）などの書き方を受ける。
// 背骨は名前がまちまちなので、腰から首までの並びで 1〜3 本を決める。
// 指は名前の番号の振り方（0 始まり・1 始まり・Metacarpal）がまちまちなので、根元から順に 3 本取る。

#include "motion_math.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace mdsmotion {
namespace {

enum class Side { None, Left, Right };

struct Parsed {
    Side side = Side::None;
    std::string core; // 英数字だけ・小文字
};

bool StartsWith(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
bool EndsWith(const std::string& s, const char* p) {
    const std::size_t n = std::strlen(p);
    return s.size() >= n && s.compare(s.size() - n, n, p) == 0;
}

Parsed Parse(const std::string& raw) {
    std::string s;
    for (char c : raw)
        s += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    // 前置き（rig:、Armature| のような名前空間）を外す
    const std::size_t cut = s.find_last_of(":|");
    if (cut != std::string::npos)
        s = s.substr(cut + 1);
    Parsed p;
    // VRM 式
    if (StartsWith(s, "j_bip_l_") || StartsWith(s, "j_bip_r_") || StartsWith(s, "j_bip_c_")) {
        p.side = s[6] == 'l' ? Side::Left : s[6] == 'r' ? Side::Right : Side::None;
        s = s.substr(8);
    }
    const auto take = [&](const char* prefix, Side side) {
        if (p.side == Side::None && StartsWith(s, prefix)) {
            p.side = side;
            s = s.substr(std::strlen(prefix));
        }
    };
    take("left", Side::Left);
    take("right", Side::Right);
    take("l_", Side::Left);
    take("r_", Side::Right);
    take("l.", Side::Left);
    take("r.", Side::Right);
    const auto takeEnd = [&](const char* suffix, Side side) {
        if (p.side == Side::None && EndsWith(s, suffix)) {
            p.side = side;
            s = s.substr(0, s.size() - std::strlen(suffix));
        }
    };
    takeEnd("_l", Side::Left);
    takeEnd("_r", Side::Right);
    takeEnd(".l", Side::Left);
    takeEnd(".r", Side::Right);
    takeEnd(" l", Side::Left);
    takeEnd(" r", Side::Right);
    takeEnd("left", Side::Left);
    takeEnd("right", Side::Right);
    for (char c : s)
        if (std::isalnum(static_cast<unsigned char>(c)))
            p.core += c;
    // 「LThumb」「RHand」のような 1 文字の印
    if (p.side == Side::None && p.core.size() > 1 && (p.core[0] == 'l' || p.core[0] == 'r')) {
        static const char* kAfter[] = {"thumb", "index", "middle", "ring", "pinky", "little",
                                       "hand", "foot", "toe", "upleg", "leg", "arm", "forearm",
                                       "shoulder", "collar", "hip", "knee", "ankle", "elbow",
                                       "wrist", "thigh", "shin", "clavicle", "fingers"};
        for (const char* a : kAfter) {
            if (p.core.compare(1, std::string::npos, a) == 0 ||
                (StartsWith(p.core.substr(1), a) && std::isdigit(static_cast<unsigned char>(
                                                         p.core[1 + std::strlen(a)])))) {
                p.side = p.core[0] == 'l' ? Side::Left : Side::Right;
                p.core = p.core.substr(1);
                break;
            }
        }
    }
    return p;
}

bool IsEnd(const std::string& core) {
    return EndsWith(core, "end") || EndsWith(core, "nub") || EndsWith(core, "tip") ||
           EndsWith(core, "top") || EndsWith(core, "site");
}

bool OneOf(const std::string& s, std::initializer_list<const char*> list) {
    for (const char* x : list)
        if (s == x)
            return true;
    return false;
}

// 指の種類（0〜4）。指でなければ -1。
int FingerKind(std::string core) {
    if (StartsWith(core, "hand"))
        core = core.substr(4);
    if (StartsWith(core, "finger") && core.size() > 6 && !std::isdigit(static_cast<unsigned char>(core[6])))
        core = core.substr(6);
    static const char* kNames[] = {"thumb", "index", "middle", "ring", "pinky", "little"};
    for (int i = 0; i < 6; ++i)
        if (StartsWith(core, kNames[i]))
            return i == 5 ? 4 : i;
    return -1;
}

enum class Limb {
    None, Shoulder, Collar, UpperArm, LowerArm, Hand, UpperLeg, LowerLeg, Foot, Toes
};

Limb LimbOf(const std::string& c) {
    if (OneOf(c, {"collar", "clavicle"}))
        return Limb::Collar;
    if (OneOf(c, {"shoulder"}))
        return Limb::Shoulder;
    if (OneOf(c, {"arm", "upperarm", "uparm", "bicep"}))
        return Limb::UpperArm;
    if (OneOf(c, {"forearm", "lowerarm", "elbow", "lowarm"}))
        return Limb::LowerArm;
    if (OneOf(c, {"hand", "wrist"}))
        return Limb::Hand;
    if (OneOf(c, {"upleg", "upperleg", "thigh", "hip"}))
        return Limb::UpperLeg;
    if (OneOf(c, {"leg", "lowerleg", "knee", "shin", "calf", "lowleg"}))
        return Limb::LowerLeg;
    if (OneOf(c, {"foot", "ankle"}))
        return Limb::Foot;
    if (OneOf(c, {"toebase", "toe", "toes", "ball"}))
        return Limb::Toes;
    return Limb::None;
}

HumanBone Sided(Side side, HumanBone left, HumanBone right) {
    return side == Side::Left ? left : right;
}

int Depth(const std::vector<int>& parents, int i) {
    int d = 0;
    while (i >= 0 && d < 10000) {
        i = parents[static_cast<std::size_t>(i)];
        ++d;
    }
    return d;
}

bool IsAncestor(const std::vector<int>& parents, int ancestor, int i) {
    for (int k = i; k >= 0; k = parents[static_cast<std::size_t>(k)])
        if (k == ancestor)
            return true;
    return false;
}

} // namespace

std::vector<int> MapHumanoidJoints(const std::vector<std::string>& names,
                                   const std::vector<int>& parents) {
    const int n = static_cast<int>(names.size());
    std::vector<int> slot(static_cast<std::size_t>(n), -1);
    std::vector<Parsed> parsed;
    for (const std::string& name : names)
        parsed.push_back(Parse(name));
    // 浅い関節から順に見る（同じ役が 2 つあれば、根元に近いほうを取る）。
    std::vector<int> order(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
        order[static_cast<std::size_t>(i)] = i;
    std::stable_sort(order.begin(), order.end(),
                     [&](int a, int b) { return Depth(parents, a) < Depth(parents, b); });
    bool used[static_cast<int>(HumanBone::Count)] = {};
    const auto assign = [&](int i, HumanBone b) {
        if (used[static_cast<int>(b)] || slot[static_cast<std::size_t>(i)] >= 0)
            return;
        used[static_cast<int>(b)] = true;
        slot[static_cast<std::size_t>(i)] = static_cast<int>(b);
    };

    // 鎖骨の呼び方: Collar があれば Shoulder は上腕（Collar・Shoulder・Elbow・Wrist と呼ぶ書き方）。
    bool hasCollar[3] = {};
    for (const Parsed& p : parsed)
        if (LimbOf(p.core) == Limb::Collar)
            hasCollar[static_cast<int>(p.side)] = true;

    int hips = -1, neck = -1, head = -1;
    for (int i : order) {
        const Parsed& p = parsed[static_cast<std::size_t>(i)];
        if (IsEnd(p.core))
            continue;
        if (p.side == Side::None) {
            if (hips < 0 && OneOf(p.core, {"hips", "hip", "pelvis"}))
                hips = i;
            else if (neck < 0 && StartsWith(p.core, "neck"))
                neck = i;
            else if (head < 0 && p.core == "head")
                head = i;
            continue;
        }
        if (FingerKind(p.core) >= 0)
            continue; // 指はあとでまとめて
        const Side s = p.side;
        switch (LimbOf(p.core)) {
        case Limb::Collar:
            assign(i, Sided(s, HumanBone::LeftShoulder, HumanBone::RightShoulder));
            break;
        case Limb::Shoulder:
            assign(i, hasCollar[static_cast<int>(s)]
                          ? Sided(s, HumanBone::LeftUpperArm, HumanBone::RightUpperArm)
                          : Sided(s, HumanBone::LeftShoulder, HumanBone::RightShoulder));
            break;
        case Limb::UpperArm:
            assign(i, Sided(s, HumanBone::LeftUpperArm, HumanBone::RightUpperArm));
            break;
        case Limb::LowerArm:
            assign(i, Sided(s, HumanBone::LeftLowerArm, HumanBone::RightLowerArm));
            break;
        case Limb::Hand:
            assign(i, Sided(s, HumanBone::LeftHand, HumanBone::RightHand));
            break;
        case Limb::UpperLeg:
            assign(i, Sided(s, HumanBone::LeftUpperLeg, HumanBone::RightUpperLeg));
            break;
        case Limb::LowerLeg:
            assign(i, Sided(s, HumanBone::LeftLowerLeg, HumanBone::RightLowerLeg));
            break;
        case Limb::Foot:
            assign(i, Sided(s, HumanBone::LeftFoot, HumanBone::RightFoot));
            break;
        case Limb::Toes:
            assign(i, Sided(s, HumanBone::LeftToes, HumanBone::RightToes));
            break;
        default:
            break;
        }
    }

    // 腰: 名前で見つからなければ、子のある根の関節。
    if (hips < 0)
        for (int i : order)
            if (parents[static_cast<std::size_t>(i)] < 0) {
                hips = i;
                break;
            }
    if (hips >= 0)
        assign(hips, HumanBone::Hips);
    if (neck >= 0 && (hips < 0 || IsAncestor(parents, hips, neck)))
        assign(neck, HumanBone::Neck);
    if (head >= 0)
        assign(head, HumanBone::Head);

    // 背骨: 腰と首（無ければ頭）の間の関節を、根元から Spine・Chest・UpperChest にする。
    const int top = neck >= 0 ? neck : head;
    if (hips >= 0 && top >= 0 && IsAncestor(parents, hips, top)) {
        std::vector<int> chain;
        for (int k = parents[static_cast<std::size_t>(top)]; k >= 0 && k != hips;
             k = parents[static_cast<std::size_t>(k)])
            chain.push_back(k);
        std::reverse(chain.begin(), chain.end()); // 腰の側から
        if (!chain.empty())
            assign(chain.front(), HumanBone::Spine);
        if (chain.size() == 2)
            assign(chain[1], HumanBone::Chest);
        if (chain.size() >= 3) {
            assign(chain[chain.size() / 2], HumanBone::Chest);
            assign(chain.back(), HumanBone::UpperChest);
        }
    }

    // 指: 側と種類ごとに、根元から 3 本。
    for (int side = 1; side <= 2; ++side) {
        for (int kind = 0; kind < 5; ++kind) {
            std::vector<int> joints;
            for (int i : order) {
                const Parsed& p = parsed[static_cast<std::size_t>(i)];
                if (static_cast<int>(p.side) == side && FingerKind(p.core) == kind && !IsEnd(p.core))
                    joints.push_back(i);
            }
            const int base = static_cast<int>(side == 1 ? HumanBone::LeftThumbProximal
                                                        : HumanBone::RightThumbProximal) +
                             kind * 3;
            for (std::size_t j = 0; j < joints.size() && j < 3; ++j)
                assign(joints[j], static_cast<HumanBone>(base + static_cast<int>(j)));
        }
    }
    return slot;
}

} // namespace mdsmotion

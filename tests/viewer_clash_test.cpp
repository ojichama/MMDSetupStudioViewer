// ビューアの「干渉表示」の判定（src/main/viewer_clash.cpp）のテスト。

#include "../src/main/viewer_clash.hpp"

#include "btBulletDynamicsCommon.h"

#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>

namespace {

int g_failures = 0;

void Check(bool condition, const char* name) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", name);
        ++g_failures;
    }
}

// 三角形を並べて組み立てる小さなメッシュ。
struct Mesh {
    std::vector<float> xyz;
    std::vector<std::uint32_t> index;
    std::vector<unsigned char> physics; // 頂点ごと

    void Tri(const float a[3], const float b[3], const float c[3], bool phys) {
        for (const float* p : {a, b, c}) {
            index.push_back(static_cast<std::uint32_t>(xyz.size() / 3));
            xyz.insert(xyz.end(), p, p + 3);
            physics.push_back(phys ? 1 : 0);
        }
    }

    int Run(std::vector<unsigned char>& hit) const {
        return viewerclash::FindMeshClashes(xyz.data(), sizeof(float) * 3, xyz.size() / 3,
                                            index.data(), index.size(), physics, hit);
    }
};

// 体の面: y=0 の床に寝た三角形。布の面: それを縦に貫く三角形。
const float kFloorA[3] = {-1, 0, -1}, kFloorB[3] = {1, 0, -1}, kFloorC[3] = {0, 0, 1};
const float kWallA[3] = {0, -1, 0}, kWallB[3] = {0, 1, 0.2f}, kWallC[3] = {0.1f, 1, -0.2f};

void ClothThroughBodyMarksBothFaces() {
    Mesh m;
    m.Tri(kFloorA, kFloorB, kFloorC, false);
    m.Tri(kWallA, kWallB, kWallC, true);
    std::vector<unsigned char> hit;
    Check(m.Run(hit) == 2, "cloth through body: count 2");
    Check(hit.size() == 2 && hit[0] == 1 && hit[1] == 1, "cloth through body: both marked");
}

void SeparatedFacesAreNotMarked() {
    Mesh m;
    m.Tri(kFloorA, kFloorB, kFloorC, false);
    const float a[3] = {0, 0.5f, 0}, b[3] = {0, 2, 0.2f}, c[3] = {0.1f, 2, -0.2f};
    m.Tri(a, b, c, true);
    std::vector<unsigned char> hit;
    Check(m.Run(hit) == 0, "separated: count 0");
}

// 体どうし・布どうしの交差は見ない（布の重なりや体の作りは対象外）。
void SameSideCrossingIsIgnored() {
    for (bool phys : {false, true}) {
        Mesh m;
        m.Tri(kFloorA, kFloorB, kFloorC, phys);
        m.Tri(kWallA, kWallB, kWallC, phys);
        std::vector<unsigned char> hit;
        Check(m.Run(hit) == 0, phys ? "cloth-cloth ignored" : "body-body ignored");
    }
}

// 腰で体に縫い付けた布のように、同じ位置の頂点を持つ組はつなぎ目。
void SeamSharingAPointIsIgnored() {
    Mesh m;
    m.Tri(kFloorA, kFloorB, kFloorC, false);
    // 床の頂点 A から床を斜めに貫いて下へ抜ける布
    const float b[3] = {0.5f, -0.5f, 0.5f}, c[3] = {0.4f, 0.5f, 0.6f};
    m.Tri(kFloorA, b, c, true);
    std::vector<unsigned char> hit;
    Check(m.Run(hit) == 0, "seam: count 0");
}

// 床の上に立っているだけ（辺が面に触れるが貫かない）。
void TouchingWithoutPiercingIsIgnored() {
    Mesh m;
    m.Tri(kFloorA, kFloorB, kFloorC, false);
    const float a[3] = {-0.2f, 0, 0}, b[3] = {0.2f, 0, 0}, c[3] = {0, 1, 0};
    m.Tri(a, b, c, true);
    std::vector<unsigned char> hit;
    Check(m.Run(hit) == 0, "touching: count 0");
}

// 体の面 40x40 の板に、布の面 20x20 の板を平行に浮かべ、1 枚だけ貫かせる。
// 格子で候補を絞っても、貫いている面だけが見つかること。
void FindsTheOneCrossingAmongMany() {
    Mesh m;
    const auto quad = [&](float x, float z, float s, float y, bool phys) {
        const float a[3] = {x, y, z}, b[3] = {x + s, y, z}, c[3] = {x, y, z + s},
                    d[3] = {x + s, y, z + s};
        m.Tri(a, b, c, phys);
        m.Tri(b, d, c, phys);
    };
    for (int i = 0; i < 40; ++i)
        for (int j = 0; j < 40; ++j)
            quad(i * 0.1f, j * 0.1f, 0.1f, 0.0f, false);
    for (int i = 0; i < 20; ++i)
        for (int j = 0; j < 20; ++j)
            quad(i * 0.2f + 0.03f, j * 0.2f + 0.03f, 0.2f, 0.05f, true);
    const std::size_t clothFaces = m.index.size() / 3;
    // 体の面 1 枚（x 2.5〜2.6, z 1.3〜1.4 の左下半分）の中だけを縦に貫く布の面
    const float a[3] = {2.52f, -0.1f, 1.32f}, b[3] = {2.52f, 0.04f, 1.34f},
                c[3] = {2.54f, 0.04f, 1.31f};
    m.Tri(a, b, c, true);
    std::vector<unsigned char> hit;
    const int n = m.Run(hit);
    Check(n == 2, "one crossing among many: count 2");
    Check(hit.size() == clothFaces + 1 && hit.back() == 1, "one crossing: the cloth face marked");
}

// ボーン 0 = 体（物理なし）、1 = 布（物理）
void ClassifiesVerticesByPhysicsWeight() {
    const std::vector<unsigned char> physicsBone = {0, 1};
    const std::vector<viewerclash::Influence> v = {
        {{1, -1, -1, -1}, {1.0f, 0, 0, 0}},     // 布だけ
        {{0, -1, -1, -1}, {1.0f, 0, 0, 0}},     // 体だけ
        {{0, 1, -1, -1}, {0.5f, 0.5f, 0, 0}},   // 半分ずつ → 物理
        {{0, 1, -1, -1}, {0.7f, 0.3f, 0, 0}},   // 体が多い → 体
        {{1, 7, -1, -1}, {0.4f, 0.6f, 0, 0}},   // 範囲外のボーンは無視 → 0.4 で体
        {{1, 1, 0, 0}, {0.3f, 0.3f, 0.2f, 0.2f}}, // 同じボーンが 2 欄 → 0.6 で物理
    };
    const std::vector<unsigned char> got = viewerclash::PhysicsVertices(v, physicsBone);
    const std::vector<unsigned char> want = {1, 0, 1, 0, 0, 1};
    Check(got == want, "classify vertices by physics weight");
}

// 本物の Bullet の世界で、球 4 つを置いて衝突検出だけ回す。
//   0 と 1: 重なる（当たる組）
//   2: 0 と重なるが、衝突グループで 0 と当たらない
//   3: 離れている
// 床（bodies に無い物体）とも 1 が接するが、返さない。
void ReportsOnlyTouchingRigidPairs() {
    btDefaultCollisionConfiguration config;
    btCollisionDispatcher dispatcher(&config);
    btDbvtBroadphase broadphase;
    btSequentialImpulseConstraintSolver solver;
    btDiscreteDynamicsWorld world(&dispatcher, &broadphase, &solver, &config);
    btSphereShape sphere(1.0f);
    btStaticPlaneShape plane(btVector3(0, 1, 0), 0);
    btVector3 inertia;
    sphere.calculateLocalInertia(1, inertia);
    std::vector<std::unique_ptr<btRigidBody>> owned;
    // 半径 1。0-1 は 1.86 離れ（重なる）、0-2 は 1.0（重なる・当たらない設定）、
    // 1 は床に 0.1 めり込む、3 は遠い。
    const float xs[4] = {0.0f, 1.5f, -1.0f, 10.0f};
    const float ys[4] = {2.0f, 0.9f, 2.0f, 3.0f};
    for (int i = 0; i < 4; ++i) {
        owned.push_back(std::make_unique<btRigidBody>(
            btRigidBody::btRigidBodyConstructionInfo(1, nullptr, &sphere, inertia)));
        btTransform t = btTransform::getIdentity();
        t.setOrigin(btVector3(xs[i], ys[i], 0));
        owned.back()->setWorldTransform(t);
    }
    btRigidBody floor(btRigidBody::btRigidBodyConstructionInfo(0, nullptr, &plane));
    world.addRigidBody(owned[0].get(), 1 << 0, ~(1 << 2) & 0xFFFF);
    world.addRigidBody(owned[1].get(), 1 << 1, 0xFFFF);
    world.addRigidBody(owned[2].get(), 1 << 2, ~(1 << 0) & 0xFFFF);
    world.addRigidBody(owned[3].get(), 1 << 1, 0xFFFF);
    world.addRigidBody(&floor, 1 << 15, 0xFFFF);
    world.performDiscreteCollisionDetection();

    std::vector<const btCollisionObject*> bodies;
    for (auto& b : owned)
        bodies.push_back(b.get());
    const auto pairs = viewerclash::TouchingRigidPairs(&dispatcher, bodies);
    Check(pairs.size() == 1, "rigid contacts: one pair");
    Check(!pairs.empty() && pairs[0].a == 0 && pairs[0].b == 1, "rigid contacts: pair 0-1");
}

// 布の範囲よりずっと大きい体の面（床・大きな板）があっても、すぐ終わり、
// 交差も見つかること。
void HugeBodyFaceIsHandledQuickly() {
    Mesh m;
    const float a[3] = {-100, 0, -100}, b[3] = {100, 0, -100}, c[3] = {0, 0, 100};
    m.Tri(a, b, c, false);
    const float p[3] = {0, -0.01f, 0}, q[3] = {0, 0.01f, 0.002f}, r[3] = {0.001f, 0.01f, -0.002f};
    m.Tri(p, q, r, true);
    std::vector<unsigned char> hit;
    const auto t0 = std::chrono::steady_clock::now();
    const int n = m.Run(hit);
    const double sec =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    Check(n == 2, "huge body face: crossing found");
    Check(sec < 0.1, "huge body face: finishes quickly");
}

} // namespace

int main() {
    HugeBodyFaceIsHandledQuickly();
    ReportsOnlyTouchingRigidPairs();
    ClassifiesVerticesByPhysicsWeight();
    ClothThroughBodyMarksBothFaces();
    SeparatedFacesAreNotMarked();
    SameSideCrossingIsIgnored();
    SeamSharingAPointIsIgnored();
    TouchingWithoutPiercingIsIgnored();
    FindsTheOneCrossingAmongMany();
    if (g_failures == 0)
        std::printf("viewer_clash_test: ok\n");
    return g_failures == 0 ? 0 : 1;
}

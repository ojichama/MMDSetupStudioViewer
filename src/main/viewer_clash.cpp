#include "viewer_clash.hpp"

#include "BulletCollision/CollisionDispatch/btCollisionDispatcher.h"
#include "BulletCollision/NarrowPhaseCollision/btPersistentManifold.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace viewerclash {

std::vector<unsigned char> PhysicsVertices(const std::vector<Influence>& vertices,
                                           const std::vector<unsigned char>& physicsBone) {
    std::vector<unsigned char> out(vertices.size(), 0);
    for (std::size_t i = 0; i < vertices.size(); ++i) {
        float sum = 0.0f;
        for (int k = 0; k < 4; ++k) {
            const int bone = vertices[i].bone[k];
            if (bone >= 0 && static_cast<std::size_t>(bone) < physicsBone.size() &&
                physicsBone[bone] != 0)
                sum += vertices[i].weight[k];
        }
        out[i] = sum >= 0.5f - 1.0e-4f ? 1 : 0;
    }
    return out;
}

namespace {

struct V3 {
    float x, y, z;
};

V3 Sub(const V3& a, const V3& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
V3 Cross(const V3& a, const V3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
float Dot(const V3& a, const V3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

struct Box {
    V3 lo, hi;
};

bool Overlap(const Box& a, const Box& b) {
    return a.lo.x <= b.hi.x && b.lo.x <= a.hi.x && a.lo.y <= b.hi.y && b.lo.y <= a.hi.y &&
           a.lo.z <= b.hi.z && b.lo.z <= a.hi.z;
}

// 線分 p→q が三角形 abc の内側を貫くか。端点や縁にかかるだけのものは
// 数えない（接しているだけの組を交差にしないため）。
bool SegmentPiercesTriangle(const V3& p, const V3& q, const V3& a, const V3& b, const V3& c) {
    constexpr float kEps = 1.0e-5f;
    const V3 e1 = Sub(b, a);
    const V3 e2 = Sub(c, a);
    const V3 d = Sub(q, p);
    const V3 h = Cross(d, e2);
    const float det = Dot(e1, h);
    if (std::fabs(det) < 1.0e-12f)
        return false; // 面と平行
    const float inv = 1.0f / det;
    const V3 s = Sub(p, a);
    const float u = Dot(s, h) * inv;
    if (u <= kEps || u >= 1.0f - kEps)
        return false;
    const V3 r = Cross(s, e1);
    const float v = Dot(d, r) * inv;
    if (v <= kEps || u + v >= 1.0f - kEps)
        return false;
    const float t = Dot(e2, r) * inv;
    return t > kEps && t < 1.0f - kEps;
}

// 2 つの三角形が貫き合っているか。交わる線分の端は必ずどちらかの辺が
// もう一方の面を貫く点なので、6 本の辺を調べれば足りる。
bool TrianglesCross(const V3 t[3], const V3 u[3]) {
    for (int i = 0; i < 3; ++i) {
        if (SegmentPiercesTriangle(t[i], t[(i + 1) % 3], u[0], u[1], u[2]))
            return true;
        if (SegmentPiercesTriangle(u[i], u[(i + 1) % 3], t[0], t[1], t[2]))
            return true;
    }
    return false;
}

bool SamePoint(const V3& a, const V3& b, float tol) {
    return std::fabs(a.x - b.x) <= tol && std::fabs(a.y - b.y) <= tol &&
           std::fabs(a.z - b.z) <= tol;
}

// つなぎ目（同じ頂点・同じ位置の頂点を持つ組）か。
bool ShareCorner(const V3 t[3], const V3 u[3], float tol) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (SamePoint(t[i], u[j], tol))
                return true;
    return false;
}

} // namespace

int FindMeshClashes(const float* positions, std::size_t strideBytes, std::size_t vertexCount,
                    const std::uint32_t* indices, std::size_t indexCount,
                    const std::vector<unsigned char>& physicsVertex,
                    std::vector<unsigned char>& hitFaces) {
    const std::size_t faceCount = indexCount / 3;
    hitFaces.assign(faceCount, 0);
    if (positions == nullptr || indices == nullptr || faceCount == 0)
        return 0;

    const auto* base = reinterpret_cast<const unsigned char*>(positions);
    const auto point = [&](std::uint32_t i) {
        V3 v;
        std::memcpy(&v, base + strideBytes * i, sizeof(v));
        return v;
    };

    // 面を物理側と体側に分け、それぞれの外接箱を作る。
    std::vector<int> physFaces, bodyFaces;
    std::vector<Box> boxes(faceCount);
    std::vector<unsigned char> valid(faceCount, 0);
    Box physBounds{{1e30f, 1e30f, 1e30f}, {-1e30f, -1e30f, -1e30f}};
    double physExtent = 0.0;
    for (std::size_t f = 0; f < faceCount; ++f) {
        const std::uint32_t* idx = indices + f * 3;
        if (idx[0] >= vertexCount || idx[1] >= vertexCount || idx[2] >= vertexCount)
            continue;
        V3 p[3] = {point(idx[0]), point(idx[1]), point(idx[2])};
        bool finite = true;
        for (const V3& q : p)
            finite = finite && std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z);
        if (!finite)
            continue;
        Box b{p[0], p[0]};
        for (int k = 1; k < 3; ++k) {
            b.lo = {std::min(b.lo.x, p[k].x), std::min(b.lo.y, p[k].y), std::min(b.lo.z, p[k].z)};
            b.hi = {std::max(b.hi.x, p[k].x), std::max(b.hi.y, p[k].y), std::max(b.hi.z, p[k].z)};
        }
        boxes[f] = b;
        valid[f] = 1;
        int phys = 0;
        for (int k = 0; k < 3; ++k)
            phys += idx[k] < physicsVertex.size() && physicsVertex[idx[k]] != 0 ? 1 : 0;
        if (phys >= 2) {
            physFaces.push_back(static_cast<int>(f));
            physBounds.lo = {std::min(physBounds.lo.x, b.lo.x), std::min(physBounds.lo.y, b.lo.y),
                             std::min(physBounds.lo.z, b.lo.z)};
            physBounds.hi = {std::max(physBounds.hi.x, b.hi.x), std::max(physBounds.hi.y, b.hi.y),
                             std::max(physBounds.hi.z, b.hi.z)};
            physExtent += std::max({b.hi.x - b.lo.x, b.hi.y - b.lo.y, b.hi.z - b.lo.z});
        } else {
            bodyFaces.push_back(static_cast<int>(f));
        }
    }
    if (physFaces.empty() || bodyFaces.empty())
        return 0;

    // 物理の面の範囲にかかる体の面だけを格子に入れる。格子の目は物理の面の
    // 平均の大きさの 2 倍（1 つの面がまたぐ目を数個に抑える）。
    const V3 span = Sub(physBounds.hi, physBounds.lo);
    float cell = static_cast<float>(physExtent / physFaces.size()) * 2.0f;
    const float minCell = std::max({span.x, span.y, span.z, 1e-6f}) / 256.0f;
    cell = std::max(cell, minCell);
    const float inv = 1.0f / cell;
    const auto cellOf = [&](float v, float lo) {
        return static_cast<int>(std::floor((v - lo) * inv));
    };
    const auto key = [](int x, int y, int z) {
        return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x) & 0x1FFFFF) << 42) |
               (static_cast<std::uint64_t>(static_cast<std::uint32_t>(y) & 0x1FFFFF) << 21) |
               (static_cast<std::uint64_t>(static_cast<std::uint32_t>(z) & 0x1FFFFF));
    };
    const V3 o = physBounds.lo;
    // 目の範囲は物理の面の範囲に収める（外の目は誰も引かない）。
    const int maxX = cellOf(physBounds.hi.x, o.x);
    const int maxY = cellOf(physBounds.hi.y, o.y);
    const int maxZ = cellOf(physBounds.hi.z, o.z);
    // 目をたくさんまたぐ大きな面は格子に入れず、外接箱だけで全部と比べる。
    constexpr long long kMaxCellsPerFace = 64;
    std::vector<int> bigBodyFaces;
    std::vector<std::pair<std::uint64_t, int>> grid;
    grid.reserve(bodyFaces.size());
    for (int f : bodyFaces) {
        const Box& b = boxes[f];
        if (!Overlap(b, physBounds))
            continue;
        const int x0 = std::max(cellOf(b.lo.x, o.x), 0), x1 = std::min(cellOf(b.hi.x, o.x), maxX);
        const int y0 = std::max(cellOf(b.lo.y, o.y), 0), y1 = std::min(cellOf(b.hi.y, o.y), maxY);
        const int z0 = std::max(cellOf(b.lo.z, o.z), 0), z1 = std::min(cellOf(b.hi.z, o.z), maxZ);
        const long long cells = static_cast<long long>(x1 - x0 + 1) * (y1 - y0 + 1) * (z1 - z0 + 1);
        if (cells > kMaxCellsPerFace) {
            bigBodyFaces.push_back(f);
            continue;
        }
        for (int x = x0; x <= x1; ++x)
            for (int y = y0; y <= y1; ++y)
                for (int z = z0; z <= z1; ++z)
                    grid.emplace_back(key(x, y, z), f);
    }
    std::sort(grid.begin(), grid.end());

    const float tol = std::max({span.x, span.y, span.z}) * 1.0e-6f;
    std::vector<int> stamp(faceCount, -1);
    for (int pf : physFaces) {
        const Box& b = boxes[pf];
        const std::uint32_t* pi = indices + pf * 3;
        const V3 t[3] = {point(pi[0]), point(pi[1]), point(pi[2])};
        const auto test = [&](int bf) {
            if (stamp[bf] == pf)
                return;
            stamp[bf] = pf;
            if (!Overlap(b, boxes[bf]))
                return;
            const std::uint32_t* bi = indices + bf * 3;
            const V3 u[3] = {point(bi[0]), point(bi[1]), point(bi[2])};
            if (ShareCorner(t, u, tol) || !TrianglesCross(t, u))
                return;
            hitFaces[pf] = 1;
            hitFaces[bf] = 1;
        };
        for (int bf : bigBodyFaces)
            test(bf);
        const int x0 = cellOf(b.lo.x, o.x), x1 = std::min(cellOf(b.hi.x, o.x), maxX);
        const int y0 = cellOf(b.lo.y, o.y), y1 = std::min(cellOf(b.hi.y, o.y), maxY);
        const int z0 = cellOf(b.lo.z, o.z), z1 = std::min(cellOf(b.hi.z, o.z), maxZ);
        const long long cells = static_cast<long long>(x1 - x0 + 1) * (y1 - y0 + 1) * (z1 - z0 + 1);
        if (cells > kMaxCellsPerFace) {
            // 大きな布の面は、格子の中身を順に外接箱で比べる。
            for (const auto& e : grid)
                test(e.second);
            continue;
        }
        for (int x = x0; x <= x1; ++x)
            for (int y = y0; y <= y1; ++y)
                for (int z = z0; z <= z1; ++z) {
                    const std::uint64_t k = key(x, y, z);
                    auto it = std::lower_bound(grid.begin(), grid.end(),
                                               std::make_pair(k, -1));
                    for (; it != grid.end() && it->first == k; ++it)
                        test(it->second);
                }
    }
    int count = 0;
    for (unsigned char h : hitFaces)
        count += h;
    return count;
}

std::vector<RigidPair> TouchingRigidPairs(btCollisionDispatcher* dispatcher,
                                          const std::vector<const btCollisionObject*>& bodies) {
    std::vector<RigidPair> out;
    if (dispatcher == nullptr || bodies.empty())
        return out;
    // 物体 → 剛体番号。数百個なので並べて二分探索で足りる。
    std::vector<std::pair<const btCollisionObject*, int>> lookup;
    lookup.reserve(bodies.size());
    for (std::size_t i = 0; i < bodies.size(); ++i)
        if (bodies[i] != nullptr)
            lookup.emplace_back(bodies[i], static_cast<int>(i));
    std::sort(lookup.begin(), lookup.end());
    const auto find = [&](const void* body) {
        auto it = std::lower_bound(
            lookup.begin(), lookup.end(), body,
            [](const std::pair<const btCollisionObject*, int>& e, const void* b) {
                return static_cast<const void*>(e.first) < b;
            });
        return it != lookup.end() && static_cast<const void*>(it->first) == body ? it->second : -1;
    };

    const int manifolds = dispatcher->getNumManifolds();
    for (int m = 0; m < manifolds; ++m) {
        const btPersistentManifold* pm = dispatcher->getManifoldByIndexInternal(m);
        if (pm == nullptr)
            continue;
        bool touching = false;
        for (int c = 0; c < pm->getNumContacts() && !touching; ++c)
            touching = pm->getContactPoint(c).getDistance() <= 0.0f;
        if (!touching)
            continue;
        int a = find(pm->getBody0());
        int b = find(pm->getBody1());
        if (a < 0 || b < 0 || a == b)
            continue;
        if (a > b)
            std::swap(a, b);
        out.push_back({a, b});
    }
    std::sort(out.begin(), out.end(), [](const RigidPair& x, const RigidPair& y) {
        return x.a != y.a ? x.a < y.a : x.b < y.b;
    });
    out.erase(std::unique(out.begin(), out.end(),
                          [](const RigidPair& x, const RigidPair& y) {
                              return x.a == y.a && x.b == y.b;
                          }),
              out.end());
    return out;
}

} // namespace viewerclash

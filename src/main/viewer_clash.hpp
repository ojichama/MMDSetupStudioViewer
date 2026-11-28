#pragma once

// 物理の干渉を見つける（ビューアの「干渉表示」ボタン用）。D3D は使わない。
//   メッシュの交差: 物理で動く面（布・髪）と、それ以外の面（体）が交差している面。
//   剛体の接触: Bullet がいま実際に当てている剛体の組。

#include <cstddef>
#include <cstdint>
#include <vector>

class btCollisionDispatcher;
class btCollisionObject;

namespace viewerclash {

// 頂点のウェイト。使わない欄は bone = -1。
struct Influence {
    int bone[4];
    float weight[4];
};

// 物理で動く頂点に 1。物理ボーン（physicsBone[bone] != 0）へのウェイトの
// 合計が 0.5 以上なら物理で動く頂点とする。範囲外のボーン番号は無視する。
std::vector<unsigned char> PhysicsVertices(const std::vector<Influence>& vertices,
                                           const std::vector<unsigned char>& physicsBone);

// 面ごとの判定。3 頂点のうち 2 つ以上が物理で動く面を「物理の面」とし、
// 物理の面とそれ以外の面が交差していれば、両方の面に hitFaces = 1 を立てる。
// 物理の面どうし・体の面どうしは見ない。頂点（位置）を共有する組は、つなぎ目
// なので交差に数えない。接しているだけ（貫いていない）の組も数えない。
//   positions  頂点の xyz（先頭の float 3 つ）。stride はバイト単位
//   indices    三角形の頂点番号（3 つで 1 面）
// 戻り値は印の付いた面の数。
int FindMeshClashes(const float* positions, std::size_t strideBytes, std::size_t vertexCount,
                    const std::uint32_t* indices, std::size_t indexCount,
                    const std::vector<unsigned char>& physicsVertex,
                    std::vector<unsigned char>& hitFaces);

// いま接している剛体の組。bodies[i] が剛体 i の Bullet の物体（nullptr 可）。
// 接触点の距離が 0 以下（めり込みか、ぴったり接触）の組だけを返す。
// 当たらない設定（衝突グループ）の組は Bullet が接触を作らないので出てこない。
// a < b、重複なし。bodies に無い物体（床など）との接触は返さない。
struct RigidPair {
    int a;
    int b;
};
std::vector<RigidPair> TouchingRigidPairs(btCollisionDispatcher* dispatcher,
                                          const std::vector<const btCollisionObject*>& bodies);

} // namespace viewerclash

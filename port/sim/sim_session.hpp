// ===========================================================================
// SimSession: 描画なしのコアを「モデルを読む・1 フレーム進める・頂点をもらう」だけで使う窓口
// ===========================================================================
// このヘッダは Windows の型もコアの型も見せない。新しい描画層（SDL_GPU）と
// 画面（ImGui）は、これだけを知っていればよい。
//
// 使い方の決まり:
//   - 同時に作れるのは 1 つだけ（コアが大域の g_Block を 1 つ持つため）。
//   - LoadModel が成功してから LoadMotion / Step / Mesh を呼ぶ。
//   - Mesh() が返すポインタは、次の UpdateMesh か LoadModel / Reload まで有効。
//   - Reload のあとは、ボーン・材質・頂点の数が変わっていることがある
//     （名前の一覧や GPU 側の入れ物は作り直すこと）。
//   - パスは UTF-8。
// ===========================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace mdssim {

// 頂点 1 個の先頭 32 バイトの並び（追加 UV があると stride が 48〜96 に伸びる）。
struct MeshVertex {
    float position[3];
    float normal[3];
    float uv[2];
};

// スフィアマップの合成のしかた（PMX の値と同じ）。
enum class SphereMode : std::uint8_t { None = 0, Multiply = 1, Add = 2, SubTexture = 3 };

// 輪郭線用の頂点 1 個（16 バイト）。位置は法線の向きに少し膨らませてある。
struct EdgeVertex {
    float position[3];
    std::uint8_t bgra[4]; // D3DCOLOR の並び（青・緑・赤・アルファ）
};

struct MeshMaterial {
    float diffuse[4];         // RGBA
    float ambient[3];
    float specular[3];
    float specularPower;
    std::uint32_t indexCount; // この材質が使うインデックスの数（先頭から順に並ぶ）
    bool doubleSided;
    bool drawEdge;           // 輪郭線を描く材質か
    bool groundShadow;       // 地面に影を落とす材質か
    bool castShadow;         // セルフシャドウで、影を落とす材質か
    bool castDoubleSided;    // その影を、面の向きを問わずに落とすか
    bool receiveShadow;      // セルフシャドウで、影を受ける材質か
    std::string texturePath; // UTF-8。無ければ空
    std::string spherePath;  // UTF-8。無ければ空
    SphereMode sphereMode;
    // トゥーン: sharedToon が 0〜10 なら共有の toon00〜toon10、-1 なら toonPath の画像
    //（toonPath も空なら、トゥーンなし＝白）。
    int sharedToon;
    std::string toonPath;
};

struct MeshView {
    const std::uint8_t* vertices = nullptr;
    std::size_t vertexStride = 0;
    std::size_t vertexCount = 0;
    std::uint32_t vertexRevision = 0; // 頂点が書き換わるたびに増える
    // 輪郭線用の頂点（EdgeVertex が vertexCount 個）。インデックスは本体と共通。
    const std::uint8_t* edgeVertices = nullptr;
    const std::uint8_t* indices = nullptr;
    std::size_t indexSize = 0; // 2 か 4
    std::size_t indexCount = 0;
    std::vector<MeshMaterial> materials;
};

// ボーン 1 本の、いまの移動と回転（モデルに対する値。画面の「制御」に出す）。
struct BoneReadout {
    float translation[3];
    float rotationDegrees[3]; // X, Y, Z。向きの決まりは Win32 版の画面と同じ
};

struct IkChainInfo {
    std::string name; // IK ボーンの名前（UTF-8）
    int iterations;
    float maxAngle;
    bool enabled;
};

// ボーンの、画面に印を出すための情報。visible・movable・rotatable は、PMX ではボーンのフラグ、
// PMD ではボーンの種類から決める（PMD にはフラグが無い）。
struct BoneInfo {
    int parent;     // 親のボーンの番号（無ければ -1）
    bool visible;   // 表示するボーンか（PMX のフラグ 0x0008）
    bool movable;   // 移動できるか（0x0004）
    bool rotatable; // 回転できるか（0x0002）
    bool inDisplayFrame; // 表示枠に載っているか
    bool physics;        // 物理で動くか（剛体のモードが「物理演算」のものが付いている）
};

// 剛体の、いまの位置と形。
struct RigidInfo {
    std::string name; // UTF-8
    int group;        // 0〜15
    int shape;        // 0 = 球、1 = 箱、2 = カプセル
    float size[3];    // 球: [0] 半径。箱: 半分の幅・高さ・奥行き。カプセル: [0] 半径、[1] 高さ
    int mode;         // 0 = ボーン追従、1 = 物理、2 = 物理＋ボーン位置合わせ
    float axes[3][3]; // 剛体の X・Y・Z 軸の向き（モデルの座標）
    float position[3];
};

// 干渉の調べた結果（いまの姿勢）。調べなかったほうの列は空。
struct ClashResult {
    // メッシュの交差: 物理で動く面（布・髪）と、それ以外の面（体）が交差している面に 1。
    // 面の番号は Mesh() のインデックスを 3 つずつ区切った順。
    std::vector<unsigned char> hitFaces;
    int hitCount = 0;
    // 剛体の接触: Bullet がいま当てている剛体に 1（contactRigids）。そのうち物理で動く剛体の
    // ボーンに付いた面に 1（contactFaces）。物理を切っている間は調べない。
    std::vector<unsigned char> contactRigids;
    std::vector<unsigned char> contactFaces;
    int contactPairs = 0;
};

// Blender へ送る選択（番号の一覧）。
struct Selection {
    std::vector<int> vertices, bones, rigids, joints;
    // 頂点を「面」として選んだか（面を選ぶ道具で選んだ頂点。Blender 側は面選択モードにする）。
    bool faces = false;
};

// ジョイントの、いまの位置（片側の剛体のボーンに付いて動く）。
struct JointInfo {
    std::string name; // UTF-8
    int rigidA, rigidB;
    float position[3];
};

// ボーンを動かすハンドル（ギズモ）の置き場所と軸。軸はモデルの座標での向き（長さ 1）で、
// ボーンのローカル軸（PMX の「ローカル軸」。無ければ X・Y・Z）を、いまの姿勢で回したもの。
struct BoneGizmo {
    float origin[3];
    float axis[3][3];
    bool movable;   // 移動できるボーンか
    bool rotatable; // 回転できるボーンか
    // 軸制限のあるボーン（PMX の「軸固定」。腕の捩りなど）か。そのときは axis[0] が制限の軸で、
    // axis[1]・axis[2] はそれに直角な 2 本（輪を描くためだけのもの）。回せるのは axis[0] の
    // まわりだけで、RotateBoneAround はどの番号を渡しても axis[0] のまわりに回す。
    bool axisLimited;
};

class SimSession {
public:
    // 失敗したら nullptr。
    static std::unique_ptr<SimSession> Create();
    // 調べもの用: 読み込みの各段階を、この関数へ 1 行ずつ知らせる（nullptr で止める）。
    static void SetTrace(void (*sink)(const char* step));
    ~SimSession();
    SimSession(const SimSession&) = delete;
    SimSession& operator=(const SimSession&) = delete;

    // 途中で切れた PMX（書き出しの最中のファイルなど）は読まずに false を返す。
    bool LoadModel(const std::string& pmxPath);
    bool LoadMotion(const std::string& vmdPath);

    // 1/30 秒ぶん進める（モーション → IK → 物理）。頂点は UpdateMesh で作る。
    void Step();

    // 今の姿勢で頂点を作り直す（スキニング、頂点モーフ、輪郭線）。
    // eye はモデルの座標でのカメラの位置。輪郭線の太さ（カメラが遠いほど太くして、
    // 画面上の太さを保つ）にだけ使う。Step のあとと、カメラを動かしたあとに呼ぶ。
    void UpdateMesh(const float eye[3]);

    // 物理演算の段数（0 = 物理なし、2 = 既定）。
    void SetPhysicsMode(int mode);
    int PhysicsMode() const;

    int Frame() const; // これまでに進めたフレーム数
    // 同じファイルからモデル（とモーション）を読み直す。Blender が PMX を書き出し直したとき用。
    // 見ていたフレームはそのまま（先頭に戻さない）。画面で決めた IK の入り切りは捨てる。
    // 読めなかったら false で、モデルは無い状態になる（もう一度 Reload すれば読み直せる）。
    bool Reload();
    bool HasModel() const;

    // 別のモーションに入れ替える。コアのモーション読み込みは、いまあるキーに「差し込む」作りで
    // 置き換えではないので、モデルを読み直してキーを捨ててから読む（Win32 版と同じ）。
    // 0 フレーム目から始まる。モーションを読めなければ false を返し、前のモーションと
    // 見ていたフレームに戻す（モデルを読めなかったときも false）。
    bool SetMotion(const std::string& vmdPath);
    // 別のモデルに入れ替える（モーションはそのまま。0 フレーム目から）。読めなかったら false で、
    // モデルは無い状態になる（Reload で、そのパスをもう一度読める）。
    bool OpenModel(const std::string& pmxPath);
    // いま読んでいる（読もうとした）モデルのパス。
    const std::string& ModelPath() const;

    // 指定のフレームへ移る（姿勢と物理は、そのフレームへシークした状態になる）。
    void Seek(int frame);
    // 0 フレーム目へ戻す。
    void Rewind();
    // モーションの最後のフレーム（キーのある最後のフレーム）。モーションが無ければ 0。
    int MotionEndFrame() const;
    // 再生の 1 歩。ふつうは Step と同じだが、モーションの最後のフレームを過ぎていたら
    // 0 フレーム目へ戻す（Win32 版のビューアと同じく、終わったら頭から繰り返す）。
    // モーションが無ければ、ただ進める。
    void StepOrLoop();

    // ボーンのいまの値。番号が範囲外なら false。
    bool Bone(int index, BoneReadout& out) const;
    // ボーンの移動と回転を書き換える（画面の「制御」の数値の編集）。姿勢に出すには
    // RefreshPose を呼ぶ。再生を進めると、モーションのあるボーンはモーションの値に戻る
    //（Win32 版と同じ。編集は止めているときのためのもの）。
    void SetBone(int index, const BoneReadout& value);
    // 時間を進めずに、いまの移動・回転から姿勢を計算し直す。
    void RefreshPose();
    // 元に戻す・やり直す（ボーンの移動と回転だけ。64 手まで）。
    // 編集の前に PushUndo で控える。Undo / Redo は姿勢の計算もやり直す。控えが無ければ false。
    // モデルを読み直すと控えは消える。
    void PushUndo();
    bool Undo();
    bool Redo();
    // 初期ポーズ（全部のボーンの移動・回転が 0、モーフも 0）にして 0 フレーム目へ戻す。
    // モーションは読み込んだまま。直前の姿勢は Undo で戻せる。画面で決めたモーフの値は外れる。
    // このあと Step すると、またモーションの姿勢になる（呼ぶ側が再生を止めること）。
    void ResetPose();

    // モーションのうちモーフだけを適用する（顔追従用）。入れると体は初期ポーズになり、
    // 進めても動かない。切ったあとは Seek で、そのフレームのモーションの姿勢に戻すこと。
    void SetMorphOnly(bool on);
    bool MorphOnly() const;
    // 顔の中心（両目の間。目のボーンが無ければ頭のボーンの少し上）の位置と、頭の向き
    //（basis の 0〜2 が頭の右、3〜5 が上、6〜8 が前。どれも長さ 1）。頭のボーン（「頭」
    // 「head」「Head」）が無ければ false。
    bool FacePose(float focus[3], float basis[9]) const;

    // いまのモーション（ボーンとモーフのキー）を VMD に書く。
    bool SaveMotion(const std::string& vmdPath) const;

    // 干渉を調べる（1 回に数ミリ秒〜数十ミリ秒かかる）。メッシュの交差は、最後に UpdateMesh
    // した頂点で調べる。
    ClashResult FindClashes(bool meshClash, bool rigidContact) const;

    // ボーンの、モデルの座標での位置（いまの姿勢）。
    bool BonePosition(int index, float out[3]) const;
    // カメラがモデルを追うときの基準にするボーン（「センター」。無ければコアが選んだ中心）。
    int FollowBone() const;

    // IK の一覧と入り切り。切った IK は、次の Step から効かなくなる。
    // MMD では IK の入り切りはモーションのキーで毎フレーム決まる。ここで決めた入り切りは
    // それより優先され、巻き戻しても変わらない（もう一度 SetIkEnabled するまで）。
    std::vector<IkChainInfo> IkChains() const;
    void SetIkEnabled(int chain, bool enabled);

    // モーフの値（0〜1）。SetMorphValue で決めた値はモーションより優先され、
    // ClearMorphValue するまで変わらない（巻き戻しても）。決めていないモーフはモーションに従う。
    // 見た目に出すには UpdateMesh を呼ぶ（止めていても、頂点モーフはそれで形が変わる）。
    float MorphValue(int index) const;
    void SetMorphValue(int index, float value);
    void ClearMorphValue(int index); // index が負なら全部
    bool MorphValueIsSet(int index) const;

    std::vector<BoneInfo> Bones() const;
    std::vector<RigidInfo> Rigids() const;
    std::vector<JointInfo> Joints() const;
    int JointCount() const;

    // ギズモ: ボーンのローカル軸に沿って動かす・その軸のまわりに回す。姿勢に出すには
    // RefreshPose を呼ぶ。Gizmo が返す軸 axis[n] に対して、
    //   MoveBoneAlong(bone, n, d)     … ボーンの位置が axis[n] × d だけ動く
    //   RotateBoneAround(bone, n, a)  … ボーンが axis[n] のまわりに a ラジアン回る（位置はそのまま）
    // 番号が範囲外なら何もしない（Gizmo は false）。
    bool Gizmo(int bone, BoneGizmo& out) const;
    // ボーンの、いまの X・Y・Z 軸の向き（長さ 1）。ローカル軸の設定は使わず、初期姿勢ではモデルの軸と同じ。
    // .fx が MME から受け取るボーンの行列の 1〜3 行目と同じ。
    bool BoneAxes(int bone, float out[3][3]) const;
    void MoveBoneAlong(int bone, int axis, float distance);
    void RotateBoneAround(int bone, int axis, float radians);

    // 選択を Blender のアドオンが読むファイルに書く（Win32 版と同じ形 mmd_pbe_selection/2）。
    // 置き場所はモデルの隣の <モデル名>.sel.json（SelectionPath）。書いた件数を返す。
    // 頂点は「番号と、読み込んだときの位置」、ボーンと剛体は名前で書く。
    // mode は、ボーンが入っていれば "bone"、剛体なら "rigid"、ジョイントなら "joint"、
    // どれも無ければ "vertex"（faces が立っていれば "face"）。ジョイントも名前で書く。
    std::string SelectionPath() const;
    int WriteSelection(const std::string& path, const Selection& selection) const;

    // 名前の一覧（UTF-8、番号順）。
    std::vector<std::string> BoneNames() const;
    std::vector<std::string> MorphNames() const;

    int BoneCount() const;
    int RigidCount() const;

    MeshView Mesh() const;

private:
    SimSession();
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace mdssim

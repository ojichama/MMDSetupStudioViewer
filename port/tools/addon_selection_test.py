# Blender の中で、新しいビューアが書いた選択のファイル（<モデル名>.sel.json）を、
# アドオン（mmd_setup_studio）の「ビューアの選択を取り込む」でそのまま読ませる。
#   blender -b --python addon_selection_test.py -- <model.pmx> <作業フォルダ> <頂点.json> <ボーン.json> <剛体.json> [ジョイント.json [面.json]]
# アドオンの設定は書き換えない。設定の代わりに、同じ名前の欄を持つ入れ物を渡す。
import importlib
import json
import os
import shutil
import sys
import types

import bpy

arguments = sys.argv[sys.argv.index("--") + 1:]
pmx, work, vertex_file, bone_file, rigid_file = arguments[:5]
joint_file = arguments[5] if len(arguments) > 5 else ""  # あれば、ジョイントも確かめる
face_file = arguments[6] if len(arguments) > 6 else ""   # あれば、面も確かめる
ops = importlib.import_module("bl_ext.user_default.mmd_setup_studio.ops_preview")

# 取り込みの倍率 1.0（ビューアの座標と同じ大きさ）でモデルを読む。
for obj in list(bpy.data.objects):
    bpy.data.objects.remove(obj)
print("TEST import:", bpy.ops.mmd_tools.import_model(filepath=pmx, scale=1.0), flush=True)

prefs = types.SimpleNamespace(out_dir=work, scale=1.0, auto_import_selection=True)
ops._preview_prefs = lambda context=None: prefs  # このプロセスの中だけ。設定のファイルには触れない
root = ops._any_mmd_root()
target = os.path.splitext(os.path.join(work, ops._preview_filename(root)))[0] + ".sel.json"
print("TEST selection file name:", os.path.basename(target).encode("unicode_escape").decode(), flush=True)

model_mod, _rigid, _morph = ops._import_mmd_tools_api()
FnModel = model_mod.FnModel


def to_object_mode():
    if bpy.context.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")


def run(source):
    to_object_mode()
    shutil.copyfile(source, target)
    with open(source, encoding="utf-8") as f:
        data = json.load(f)
    try:
        result = bpy.ops.mmd_pbe.import_selection()
    except RuntimeError as error:
        result = "ERROR %s" % error
    return data, result


# 頂点
data, result = run(vertex_file)
mode_after = bpy.context.mode
to_object_mode()
selected = sum(sum(1 for v in o.data.vertices if v.select) for o in FnModel.iterate_mesh_objects(root))
print("TEST vertex: file=%d selected=%d result=%s mode_after=%s"
      % (len(data["vertices"]), selected, result, mode_after), flush=True)

# ボーン
data, result = run(bone_file)
arm = FnModel.find_armature_object(root)
picked = [pb for pb in arm.pose.bones
          if (pb.select if hasattr(pb, "select") else pb.bone.select)]
names = sorted((getattr(pb.mmd_bone, "name_j", "") or pb.name) for pb in picked)
print("TEST bone: file=%d selected=%d same_names=%s result=%s mode_after=%s"
      % (len(data["names"]), len(picked), names == sorted(data["names"]), result, bpy.context.mode),
      flush=True)
missing = sorted(set(data["names"]) - set(names))
everything = {(getattr(pb.mmd_bone, "name_j", "") or pb.name) for pb in arm.pose.bones}
print("TEST bone missing:", [(m.encode("unicode_escape").decode(), m in everything) for m in missing],
      flush=True)

# 剛体
data, result = run(rigid_file)
picked = [o for o in FnModel.iterate_rigid_body_objects(root) if o.select_get()]
names = sorted(o.mmd_rigid.name_j for o in picked)
print("TEST rigid: file=%d selected=%d same_names=%s result=%s"
      % (len(data["names"]), len(picked), names == sorted(data["names"]), result), flush=True)

# ジョイント
if joint_file:
    data, result = run(joint_file)
    picked = [o for o in FnModel.iterate_joint_objects(root) if o.select_get()]
    names = sorted(o.mmd_joint.name_j for o in picked)
    print("TEST joint: file=%d selected=%d same_names=%s result=%s"
          % (len(data["names"]), len(picked), names == sorted(data["names"]), result), flush=True)

# 面（面として選んだ頂点）
if face_file:
    data, result = run(face_file)
    mode_after = bpy.context.mode
    face_mode = tuple(bpy.context.tool_settings.mesh_select_mode)
    to_object_mode()
    selected = sum(sum(1 for v in o.data.vertices if v.select) for o in FnModel.iterate_mesh_objects(root))
    faces = sum(sum(1 for f in o.data.polygons if f.select) for o in FnModel.iterate_mesh_objects(root))
    print("TEST face: mode=%s file=%d selected_vertices=%d selected_faces=%d result=%s mode_after=%s select_mode=%s"
          % (data["mode"], len(data["vertices"]), selected, faces, result, mode_after, face_mode), flush=True)

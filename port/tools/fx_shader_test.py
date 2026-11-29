# -*- coding: utf-8 -*-
"""アドオンの fx_shader（見た目の設定 → MME の .fx）を確かめる。

使い方:  python fx_shader_test.py [アドオンのフォルダ]
確かめる境目は 2 つ: look.txt の読み書き（parse_look / format_look）と、.fx の生成（build_fx）。
.fx は MME と同じコンパイラ（fx_compile.py）に通して、文法を確かめる。
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ADDON = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
    os.environ["APPDATA"], "Blender Foundation", "Blender", "5.3", "extensions",
    "user_default", "mmd_setup_studio")
sys.path.insert(0, HERE)
sys.path.insert(0, ADDON)

import fx_compile  # noqa: E402
import fx_shader  # noqa: E402

failed = []
# 中身を確かめやすいように、値をまとめる前の文で調べる。コンパイルは、まとめたあとの文（実際に書き出す文）で確かめる。
PACK = fx_shader.pack_values
fx_shader.pack_values = lambda text: text


def check(name, condition, detail=""):
    print("%s  %s%s" % ("ok  " if condition else "FAIL", name, ("  " + detail) if detail else ""))
    if not condition:
        failed.append(name)


def compiles(name, text):
    ok, message, _ = fx_compile.compile_fx(PACK(text).encode("cp932"))
    check(name, ok, message.strip()[:600])


# ---- look.txt ---------------------------------------------------------------
# 何も書いていないファイルは「使わない・既定のグループ 1 つ」。
empty = fx_shader.parse_look("")
check("空のファイルは既定のグループ 1 つ", len(empty["groups"]) == 1 and not empty["enabled"])
check("既定の境目は 0.5", empty["groups"][0]["shade_pos"] == 0.5)

SAMPLE = """mds_look=1
enabled=1
[group]
name=既定
shade_pos=0.400
[group]
name=肌
shade_pos=0.620
shade_soft=9.000
shadow_color=0.900,0.700,0.650
edge_own=1
hint_texture=hint/肌.png
知らない行=1
[materials]
2=1
5=1
7=9
"""
look = fx_shader.parse_look(SAMPLE)
check("使う、が読める", look["enabled"] is True)
check("グループが 2 つ", [g["name"] for g in look["groups"]] == ["既定", "肌"])
check("数値が読める", look["groups"][1]["shade_pos"] == 0.62)
check("範囲の外は丸める", look["groups"][1]["shade_soft"] == 1.0)
check("色が読める", look["groups"][1]["shadow_color"] == (0.9, 0.7, 0.65))
check("入切が読める", look["groups"][1]["edge_own"] is True)
check("画像の名前が読める", look["groups"][1]["hint_texture"] == "hint/肌.png")
check("書いていない値は既定", look["groups"][1]["rim_strength"] == 0.0)
check("材質の割り当て", look["materials"] == {2: 1, 5: 1})  # 無いグループ（9）は捨てる
again = fx_shader.parse_look(fx_shader.format_look(look))
check("書いて読み直しても同じ", again == look)

# C++ 側（viewer/shader_look.cpp）と同じ文字列になること。見本は tests/look_sample.txt。
sample_path = os.path.join(HERE, "..", "tests", "look_sample.txt")
with open(sample_path, encoding="utf-8", newline="") as f:
    reference = f.read()
check("見本と同じ文字列を書く", fx_shader.format_look(fx_shader.parse_look(reference)) == reference)

# ---- .fx ---------------------------------------------------------------------
check("材質の番号をまとめる", fx_shader.subset_text([0, 1, 2, 5, 7, 8]) == "0-2,5,7-8")

compiles("既定のままの fx が通る", fx_shader.build_fx(fx_shader.parse_look(""), 4))

fx = fx_shader.build_fx(look, 8)
compiles("グループ 2 つの fx が通る", fx)
check("肌のグループは材質 2 と 5 だけ", 'string Subset = "2,5";' in fx)
check("ヒント画像の名前が入る", 'string ResourceName = "hint/肌.png";' in fx)

full = fx_shader.parse_look("")
g = dict(full["groups"][0])
g.update(name="全部", shade_soft=0.3, shadow_strength=0.8, shadow_color=(0.8, 0.6, 0.7),
         shadow_self=0.5, toon_mix=0.5, selfshadow=0.7, spec_scale=2.0, spec_power=0.5,
         spec_toon=1.0, sphere_scale=1.5, rim_color=(1.0, 0.9, 0.8), rim_strength=0.6,
         rim_width=0.4, fill_strength=0.3, edge_own=True, edge_width=1.5,
         edge_color=(0.2, 0.1, 0.1), edge_trace=0.5, normal_follow=0.6,
         hint_texture="hint.png", shadow_texture="sdw\\face_sdw.png")
full["groups"].append(g)
full["materials"] = {0: 1, 1: 1, 3: 1}
fx = fx_shader.build_fx(full, 5)
compiles("全部の項目を使った fx が通る", fx)
check("パスの区切りは / にする", 'string ResourceName = "sdw/face_sdw.png";' in fx)
check("自前の輪郭線のパスがある", "pass DrawOwnEdge" in fx)

# 割り当ての無いグループは、fx に出さない（材質が 1 つも無いテクニックは意味が無い）。
lonely = fx_shader.parse_look(SAMPLE)
lonely["materials"] = {}
check("材質の無いグループは出さない", "G1_" not in fx_shader.build_fx(lonely, 8))

# ---- fx フォルダと .emd（モデルの隣に .emd、fx フォルダにグループごとの .fx）----
files = fx_shader.build_files(look, "モデル")   # look: 既定 ＋ 肌（材質 2 と 5）
check("出すのは emd 1 つと、使っているグループの fx", set(files) == {"fx/肌.fx", "fx/既定.fx", "モデル.emd"},
      str(sorted(files)))
emd = files["モデル.emd"]
check("emd は MME の形（Version 3、全体は既定の fx）",
      emd.startswith("[Info]\nVersion = 3\n\n[Effect]\nObj = fx\\既定.fx\nObj.show = true\n"), repr(emd[:90]))
check("emd で材質 2 と 5 を肌の fx に当てる",
      emd.endswith("Obj[2] = fx\\肌.fx\nObj[5] = fx\\肌.fx\n"), repr(emd[-60:]))
for name in ("fx/既定.fx", "fx/肌.fx"):
    compiles("%s が通る" % name, files[name])
    check("%s に Subset は書かない（割り当ては emd がする）" % name, "Subset" not in files[name])
check("肌の fx に肌の値が入る", "G0_ShadePos = 0.620" in files["fx/肌.fx"])

# ファイル名に使えない名前・重なる名前は、番号つきの名前にする。
odd = fx_shader.parse_look(SAMPLE)
odd["groups"].append(dict(odd["groups"][1], name="a/b:c"))
odd["groups"].append(dict(odd["groups"][1], name="肌"))
odd["groups"].append(dict(odd["groups"][1], name="表"))      # Shift_JIS の 2 バイト目が \ になる字
odd["groups"].append(dict(odd["groups"][1], name="鸣"))      # Shift_JIS に無い字
odd["materials"] = {0: 1, 1: 2, 2: 3, 3: 4, 4: 5}
names = sorted(n for n in fx_shader.build_files(odd, "m") if n.startswith("fx/"))
check("使えない名前は置き換え、重なりは番号で分ける",
      set(names) == {"fx/a_b_c.fx", "fx/group4.fx", "fx/group5.fx", "fx/肌.fx", "fx/肌_3.fx", "fx/既定.fx"}, str(names))

# ---- 髪ごしに眉・目を見せる（マスク画像）----
# MME の描く先ではステンシルが使えない（書いても 0 のまま）ので、眉・目だけを別の画像に描いて髪が混ぜる。
see = fx_shader.parse_look(reference)        # 見本: 既定が髪（0.6）、肌（材質 2 と 5）が見せる側
check("髪ごしの項目が読める", see["groups"][0]["through_hair"] == 0.6 and
      see["groups"][1]["through_show"] is True)
files = fx_shader.build_files(see, "m")
check("マスクを描く fx が増える", set(files) == {"m.emd", "fx/既定.fx", "fx/肌.fx", "fx/through_mask.fx"},
      str(sorted(files)))
for name in ("fx/既定.fx", "fx/肌.fx", "fx/through_mask.fx"):
    compiles("%s が通る（髪ごし）" % name, files[name])
hair, shown, mask = files["fx/既定.fx"], files["fx/肌.fx"], files["fx/through_mask.fx"]
check("髪の fx は、自分のモデルのマスクを作らせる",
      "OFFSCREENRENDERTARGET" in hair and '"self = through_mask.fx;"' in hair and '"* = hide;"' in hair)
check("髪の fx に、透かす強さが入る", "G0_Through = 0.600" in hair)
check("見せる側の fx は、マスクを読まない", "OFFSCREENRENDERTARGET" not in shown)
check("マスクでは、見せる側の材質だけ色を描く",
      mask.count('string Subset = "2,5";') == 2 and "pass DrawShown" in mask)
check("マスクでは、髪（この見本では残り全部）を描かない",
      'technique G0_Skip < string MMDPass = "object"; > { }' in mask)
check("どこにもステンシルは使わない", not any("Stencil" in t for t in files.values()))

# 髪が別グループなら、残りの材質（顔・体）は、マスクの中で手前に来たものを隠す。
three = fx_shader.parse_look("[group]\nname=default\n[group]\nname=eye\nthrough_show=1\n"
                             "[group]\nname=hair\nthrough_hair=0.5\n[group]\nname=side\n"
                             "through_hair=0.2\n[materials]\n0=1\n7=2\n8=3\n")
files = fx_shader.build_files(three, "m")
mask = files["fx/through_mask.fx"]
compiles("顔が隠す側になるマスクが通る", mask)
check("残りの材質は、隠すだけ（色は残さない）", "technique OccludeTec" in mask and "pass DrawOccluder" in mask)
# MMD はアルファテストを入れている。切らないと、アルファ 0 で消す画素が捨てられて隠せない。
check("隠す側は、アルファテストを切って描く", mask.count("AlphaTestEnable = FALSE;") == 2)
check("髪のグループは、それぞれ描かない", mask.count("_Skip") == 4)
check("髪ごとに強さを変えられる",
      "G0_Through = 0.500" in files["fx/hair.fx"] and "G0_Through = 0.200" in files["fx/side.fx"])
check("関係ない fx は、マスクを読まない", "OFFSCREENRENDERTARGET" not in files["fx/default.fx"])

# 相手がいなければ、何も足さない。
for text, why in (("[group]\nthrough_hair=0.5\n", "見せる相手がいない"),
                  ("[group]\n[group]\nthrough_show=1\n[materials]\n1=1\n", "透かす髪がない"),
                  ("[group]\n[group]\nthrough_show=1\n[group]\nthrough_hair=0.5\n[materials]\n1=2\n",
                   "見せる側に材質がない")):
    files = fx_shader.build_files(fx_shader.parse_look(text), "m")
    check("%sときは、普通の fx のまま" % why,
          "fx/through_mask.fx" not in files and not any("OFFSCREEN" in t for t in files.values()))

# グループの名前がマスクのファイル名と重なっても、上書きし合わない。
clash = fx_shader.parse_look("[group]\nname=through_mask\nthrough_hair=0.5\n[group]\nname=目\n"
                             "through_show=1\n[materials]\n1=1\n")
check("名前が重なっても 4 つ出る", len(fx_shader.build_files(clash, "m")) == 4)

# Shift_JIS へ直すと別の字になるもの（U+301C の波線など）も、emd から見つけられないので使わない。
wave = fx_shader.parse_look("[group]\nname=a\u301c\n[group]\nname=b\u2212\n[materials]\n0=1\n")
check("Shift_JIS と往復できない字の名前は使わない",
      set(fx_shader.build_files(wave, "m")) == {"m.emd", "fx/group0.fx", "fx/group1.fx"})

# ---- 影の縁の色（表面下散乱・白飛び）----
edge = fx_shader.parse_look(reference)
check("影の縁の項目が読める", edge["groups"][1]["sss_strength"] == 0.8 and
      edge["groups"][1]["sss_color"] == (1.0, 0.4, 0.3) and edge["groups"][1]["sss_bleed"] == 1.0)
fx = fx_shader.build_fx(edge, 8)
compiles("影の縁を使う fx が通る", fx)
check("使うグループにだけ、影の縁の式が入る", fx.count("影の縁の色:") == 1 and "G1_SssStrength = 0.800" in fx)
check("使わなければ、影の縁の式は入らない",
      "影の縁の色:" not in fx_shader.build_fx(fx_shader.parse_look(""), 4))
hinted = fx_shader.parse_look("[group]\nsss_strength=1\nhint_texture=a.png\nshadow_texture=b.png\n")
compiles("ヒント画像・影色の画像と一緒でも通る", fx_shader.build_fx(hinted, 4))
for value in ("0", "-1", "9"):
    narrow = fx_shader.parse_look("[group]\nsss_strength=1\nsss_width=%s\n" % value)
    check("影の縁の幅は 0 にならない（%s）" % value, 0.005 <= narrow["groups"][0]["sss_width"] <= 0.5)

# Shift_JIS の 2 バイト目が円記号になる字（表・ソ など）は、.fx の文字列の中では円記号を足して書く。
odd = fx_shader.parse_look("[group]\nhint_texture=表.png\nblush_strength=1\nblush_morph=ソ表\n")
fx = fx_shader.build_fx(odd, 4)
raw = fx.encode("cp932")
check("画像の名前の円記号を 2 つにする", b'ResourceName = "\x95\x5c\x5c.png"' in raw)
check("モーフの名前の円記号を 2 つにする", b'item = "\x83\x5c\x5c\x95\x5c\x5c"' in raw)
compiles("その .fx が通る", fx)

# ---- 質感（fx_surface.py）----
import fx_surface  # noqa: E402
base = fx_shader.build_fx(fx_shader.parse_look(""), 4)
check("使わなければ、質感の部品は入らない", "lookGgx" not in base and "LookTime" not in base)
names = [block.name for block in fx_surface.BLOCKS]
check("計算式の名前は重ならない", len(set(names)) == len(names))
keys = {key for key, *_rest in fx_shader.FIELDS}
for block in fx_surface.BLOCKS:
    group = fx_shader.default_group("x")
    for key, test in block.conditions:
        if test == ">0":
            group[key] = max(group[key], 0.5)
        elif test == "set":
            group[key] = "a.png" if key.endswith("_texture") else "モーフ"
        elif test == "hue":
            group["shadow_hue"] = 0.1
    check("%s: 条件がそろうと入る" % block.name, fx_surface.enabled(block, group))
    look_one = {"enabled": True, "groups": [group], "materials": {}}
    fx = fx_shader.build_fx(look_one, 4)
    check("%s: 差し込みの印が残らない" % block.name, "@" not in fx and "// %s\n" % block.name in fx)
    compiles("%s が通る" % block.name, fx)
    for mask in (("mask_texture",), ("mask_texture", "mask2_texture")):
        for key in mask:
            group[key] = "m.png"
        compiles("%s がマスクつきで通る" % block.name, fx_shader.build_fx(look_one, 4))
everything = fx_shader.default_group("全部")
for key, kind, default, lo, hi in fx_shader.FIELDS:
    if key.endswith("_strength") or key.startswith("eye_") and kind == "f" or key in ("edge_own", "wet_drops"):
        everything[key] = True if kind == "b" else (default if default > 0 else min(hi, 0.5))
    if kind == "s" and key not in ("blush_morph", "sdf_bone"):
        everything[key] = key + ".png"
everything["shadow_hue"] = 0.1
everything["fake_hide"] = everything["plane_shadow"] = False  # 入れると、本体の計算が丸ごと省かれて、全部入りを確かめたことにならない
everything["through_hair"] = 0.5
shown = fx_shader.default_group("見せる")
shown["through_show"] = True
full = {"enabled": True, "groups": [everything, shown], "materials": {1: 1}}
files = fx_shader.build_files(full, "m")
for name, text in files.items():
    if name.endswith(".fx"):
        compiles("全部入りの %s が通る" % name, text)
        check("%s の画像は 16 枚まで" % name, text.count("sampler_state") + 1 <= 16 + 5, str(text.count("sampler_state")))
many = {"enabled": True, "groups": [everything, dict(everything, name="b"), dict(everything, name="c")],
        "materials": {1: 1, 2: 2}}
compiles("全部入りを 3 グループ、1 本の fx に入れても通る", fx_shader.build_fx(many, 8))
for key, kind, default, lo, hi in fx_surface.FIELDS:
    if kind in "fi":
        check("%s の既定は範囲の中" % key, lo <= default <= hi)

check("コンパイラを落とす書き方（smoothstep の範囲に変数）を、部品で使わない", not __import__("re").search("smoothstep[(]-?[a-z]", fx_surface.LIBRARY))

# ---- 影のぼかし分け ----
def one(**values):
    group = fx_shader.default_group("x")
    group.update(values)
    return fx_shader.build_fx({"enabled": True, "groups": [group], "materials": {}}, 4)


check("描いた影の画像を読む", "tex2D(G0_paint_textureSampler" in one(paint_texture="a.png"))
check("ぼかしの画像を読む", "tex2D(G0_soft_textureSampler" in one(soft_texture="a.png"))
check("落ち影のぼかしは、使うときだけ", "G0_ShadowSoft(" in one(cast_soft=0.5) and "ShadowSoft" not in one())
check("ぼかし分けを使っても、境目の式は 1 つ", one(soft_vary=0.5).count("float lit =") == 1)
compiles("全部のぼかし分けが通る", one(paint_texture="a.png", soft_texture="b.png", soft_vary=1.0, soft_curve=1.0,
                              fade_strength=0.5, cast_soft=1.0, sss_strength=0.5, shade2_strength=0.5))
compiles("ヒント画像と一緒でも通る", one(hint_texture="h.png", paint_texture="a.png", soft_texture="b.png", fade_strength=0.5))

# ---- 髪ごしに見せるグループにも、落ち影をかける（直に見える所も、透けて見える所も）----
pair = fx_shader.parse_look("[group]\nname=a\n[group]\nname=hair\nthrough_hair=0.5\n[group]\nname=brow\nthrough_show=1\nselfshadow=0.6\n[materials]\n1=1\n2=2\n")
pair_files = fx_shader.build_files(pair, "m")
check("髪ごしに見せるグループも、落ち影の濃さがそのまま入る", "G0_SelfShadow = 0.600" in pair_files["fx/brow.fx"])
check("透かす絵にも同じ濃さが入り、影ありの描き方では影をかける", "G2_SelfShadow = 0.600" in pair_files["fx/through_mask.fx"]
      and "ShownPS(true)" in pair_files["fx/through_mask.fx"] and "ShownPS(false)" in pair_files["fx/through_mask.fx"])

# ---- ExcellentShadow（読み込まれているときだけ使う）----
plain = one()
check("ExcellentShadow の影の画像を受け取る", "shared texture2D ScreenShadowMapProcessed" in plain and 'Format = "D3DFMT_R16F"' in plain
      and 'name = "ExcellentShadow.x"' in plain and "ExShadowTerm(IN" in plain)
check("ExShadowSSAO も受け取る", "shared texture2D ExShadowSSAOMapOut" in plain and "ExShadowAo(IN" in plain)
check("無いときは MMD のセルフシャドウ", "ShadowTerm(IN.ZCalcTex)" in plain)
check("落ち影のぼかしは、ExcellentShadow が無いときだけ", "if (selfShadow && !Exist_ExcellentShadow)" in one(cast_soft=0.5))
check("透かす絵（髪の向こう）は、画面の影の画像を使わない", "ScreenShadowMapProcessed" not in pair_files["fx/through_mask.fx"]
      and "ExShadowTerm" not in pair_files["fx/through_mask.fx"])
check("透かす側の本体は使う", "ExShadowTerm(IN" in pair_files["fx/brow.fx"])
check("SDF の顔だけ、面の向きの影を自分で決める", "ExShadowTerm(IN, L, 1.0)" in one(sdf_texture="a.png")
      and "ExShadowTerm(IN, L, 0.0)" in plain and "ExShadowTerm(IN, L, 0.0)" in one(sdf_texture="a.png", sdf_strength=0.0))
# 画像の枠は 16。足りなければ、SSAO、影の順に外す（コンパイルできなくなるよりよい）。
ES_IMAGES = [key for key, address in fx_surface.TEXTS if address] + ["hint_texture", "shadow_texture"]


def with_images(count, **more):
    values = {key: key + ".png" for key in ES_IMAGES[:count]}
    values.update(normal_strength=1.0, detail_strength=1.0, matcap1_strength=0.5, matcap2_strength=0.5, ramp_strength=1.0,
                  ao_strength=1.0, pbr_strength=0.5, sdf_strength=1.0, paint_strength=1.0, **more)
    return one(**values)


check("枠に空きがあれば、どちらも使う", "ExShadowAo(IN" in with_images(11) and "ExShadowTerm(IN" in with_images(11))
check("枠が 1 つなら、影だけ", "ExShadowAo(IN" not in with_images(12) and "ExShadowTerm(IN" in with_images(12))
for count in range(len(ES_IMAGES) + 1):
    compiles("画像 %d 枚と ExcellentShadow が通る" % count, with_images(count))
full_hair = fx_shader.parse_look("[group]\nname=a\n[group]\nname=hair\nthrough_hair=0.5\n[group]\nname=brow\nthrough_show=1\n[materials]\n1=1\n2=2\n")
for key in ES_IMAGES:
    full_hair["groups"][1][key] = key + ".png"
full_hair["groups"][1].update(matcap1_strength=0.5, matcap2_strength=0.5)
hair_fx = fx_shader.build_files(full_hair, "m")["fx/hair.fx"]
check("枠が無ければ使わない", "ExShadowTerm(IN" not in hair_fx and "ShadowTerm(IN.ZCalcTex)" in hair_fx)
compiles("画像を全部使う髪も通る", hair_fx)

# ---- 瞳の場所 ----
two = one(eye_parallax=0.05, eye_mirror=2, eye2_u=0.42)
check("2 つ目の瞳の中心が入る", "G0_eye2_u = 0.420" in two and "G0_eye_mirror = 2.0" in two)
for mode in range(3):
    compiles("瞳の数 %d が通る" % mode, one(eye_parallax=0.05, eye_caustic=1.0, eye_lid=1.0, eye_wobble=0.5, eye_mirror=mode))
check("前の版の look.txt（eye_mirror=1）も読める", fx_shader.parse_look("[group]\neye_mirror=1\n")["groups"][0]["eye_mirror"] == 1)

compiles("瞳の奥行きと SDF を一緒に使っても通る", one(eye_parallax=0.05, sdf_texture="a.png"))
check("瞳の奥行きは顔の向きを使う", "G0_eyeFront" in two and 'item = "頭"' in two)

# ---- 顔の SDF 影 ----
sdf = one(sdf_texture="../tex/sdf.png")
check("SDF の画像を読む", "tex2D(G0_sdf_textureSampler" in sdf and "../tex/sdf.png" in sdf)
check("真上・真下に近い光では SDF を薄めて、ふつうの明暗に戻す", "sdfUse *= saturate((length(L - sdfU * lightUp) - 0.1) * 6.6667);" in sdf)
check("顔の SDF 影の所では、影の側のハイライトを消す", "shine * G0_SpecScale * lerp(1.0, lit, sdfAmount)" in sdf)
check("頭のボーンの名前は、空なら「頭」", 'string item = "頭"' in sdf)
check("頭のボーンの名前を変えられる", 'string item = "首先"' in one(sdf_texture="a.png", sdf_bone="首先"))
check("R と G に分けた 1 枚は、足して 2 で割る", "(sdfHere.r + sdfHere.g) * 0.5" in sdf and "G0_sdf_mode = 5.0" in one(sdf_texture="a.png", sdf_mode=5))
check("SDF の画像が無ければ何も入らない", "sdfHead" not in one(sdf_strength=1.0))
check("強さ 0 なら何も入らない", "sdfHead" not in one(sdf_texture="a.png", sdf_strength=0.0))
sdf_bend = one(sdf_texture="a.png", soft_curve=0.6, sdf_normal=1.0)
check("SDF の割合を、平らな所ほどぼかすに渡す", "sdfAmount = G0_sdf_strength;" in sdf_bend and "1.0 - sdfAmount * G0_sdf_normal" in sdf_bend)
check("SDF の割合は、平らな所ほどぼかすより前に出す", sdf_bend.index("sdfAmount = G0_sdf_strength;") < sdf_bend.index("float bendUse"))
sdf_vary = one(sdf_texture="a.png", soft_vary=0.5)
check("SDF の影は、ぼかしのむらを入れたあとの境目の柔らかさでならす", "float sdfBlur = softAt * 0.5;" in sdf_vary
      and sdf_vary.index("float patch1") < sdf_vary.index("float sdfBlur"))
check("法線を無視する量の値が入る", "G0_sdf_normal = 1.0" in sdf_bend)
check("SDF をならすのは「SDF をならす」を上げたときだけ（既定は画像をそのまま読む）", "if (G0_sdf_smooth > 0.0) {" in sdf_vary
      and "* G0_sdf_smooth;" in sdf_vary and fx_shader.default_group("x")["sdf_smooth"] == 0.0)
compiles("SDF をならすを入れても通る", one(sdf_texture="a.png", sdf_smooth=1.0, soft_vary=0.5, sss_strength=0.5))
edge_cast = one(sss_strength=0.5, sss_cast=0.0, fake_strength=1.0)
check("影の縁の色を落ち影・落とす影に付ける量（0 なら顔の明暗の境目だけ）", "(1.0 - open)) * 0.000);" in edge_cast
      and "saturate(2.0 - 2.0 * fakeLit) * 0.000);" in edge_cast and fx_shader.default_group("x")["sss_cast"] == 1.0)
check("SDF が無ければ、平らな所ほどぼかすはそのまま（sdfAmount は 0）", "sdfAmount = G0_sdf_strength;" not in one(soft_curve=0.6, sdf_normal=1.0))
compiles("SDF と平らな所ほどぼかすを一緒に使っても通る", sdf_bend)
for mode in range(6):
    for value in range(3):
        compiles("SDF の入れ方 %d・値 %d が通る" % (mode, value), one(
            sdf_texture="a.png", sdf_mode=mode, sdf_value=value, sdf_flip=True, sdf_vert=0.5, sdf_blank=True,
            sss_strength=0.5, shade2_strength=0.5, soft_vary=0.5, hint_texture="h.png" if value == 2 else ""))

# ---- 影へ広がる境界の色 ----
border = one(border_strength=1.0, border_range=0.2, sdf_texture="a.png")
check("影へ広がる境界の色は、境目のぼかしを影の側へだけ広げる",
      "float borderMin = G0_ShadePos - softAt * 0.5 - G0_border_range;" in border
      and "(softAt + G0_border_range + 0.001)" in border)
check("影へ広がる境界の色は、落ち影の中では広げない", "facing * open - borderMin" in border)
check("影へ広がる境界の色は、影の色を光の色へ寄せる（明暗の境目は変えない）",
      "dark = lerp(dark, albedo.rgb, borderW * G0_border_color * G0_border_strength);" in border
      and border.index("float borderW") < border.index("float3 color = lerp(dark, albedo.rgb, lit);"))
check("強さ 0 なら影へ広がる境界の色は入らない", "borderW" not in one(border_range=0.2))
compiles("影へ広がる境界の色と SDF を一緒に使っても通る", border)
compiles("影へ広がる境界の色とヒント画像を一緒に使っても通る", one(border_strength=0.5, hint_texture="h.png", sss_strength=0.5))

# ---- 見せない（落とす影の形だけに使う）: 影の板 ------------------------------------
hide_look = fx_shader.parse_look("[group]\nname=rest\nfake_strength=1\nfake_gap=0\n[group]\nname=plane\nfake_cast=1\nfake_hide=1\n"
                                 "fake_offset=0\n[materials]\n1=1\n")
hide_fx = fx_shader.build_fx(hide_look, 2)
plane_ps = hide_fx[hide_fx.index("float4 G1_PS("):]
plane_ps = plane_ps[:plane_ps.index("\n}\n")]
rest_ps = hide_fx[hide_fx.index("float4 G0_PS("):]
rest_ps = rest_ps[:rest_ps.index("\n}\n")]
check("見せないグループは、本体を描かない（最初に clip で捨てる）", plane_ps.splitlines()[1].strip().startswith("clip(-1.0);"))
check("ほかのグループは、そのまま描く", "clip(-1.0)" not in rest_ps)
check("見せないの読み書き", "fake_hide=1" in fx_shader.format_look(hide_look) and fx_shader.default_group("x")["fake_hide"] is False)
compiles("見せない＋影を落とす（影の板）", hide_fx)

# ---- 落とす影を、横を向いた面で消す ------------------------------------
front_look = fx_shader.parse_look("[group]\nname=face\nfake_strength=1\nfake_front=0.5\n[group]\nname=hair\nfake_cast=1\n[materials]\n1=1\n")
front_fx = fx_shader.build_files(front_look, "model")["fx/face.fx"]
check("横を向いた面で消す量が .fx に入る", "G0_FakeFrontOnly = 0.500;" in front_fx)
check("横を向いた面で消す量の既定は 0（今までと同じ絵）", fx_shader.default_group("x")["fake_front"] == 0.0)
compiles("横を向いた面で消す", front_fx)

# ---- 粗さのマップ ------------------------------------
rough_look = fx_shader.parse_look("[group]\nname=metal\npbr_strength=1\nenv_strength=0.5\nrough_texture=r.png\nrough_channel=3\nrough_invert=1\n")
rough_fx = fx_shader.build_fx(rough_look, 1)
check("粗さのマップを読んで、光沢と映り込みの粗さに使う",
      rough_fx.count("float rough = lookRough(tex2D(G0_rough_textureSampler, uv), G0_rough_channel, G0_rough_invert, G0_pbr_rough);") == 2
      and "lookGgx(N, L, V, rough)" in rough_fx and "lookEnv(reflect(-V, N), rough," in rough_fx)
check("読む色と、滑らかさとして読むかが .fx に入る", "G0_rough_channel = 3" in rough_fx and "G0_rough_invert = 1" in rough_fx)
plain_fx = fx_shader.build_fx(fx_shader.parse_look("[group]\nname=metal\npbr_strength=1\nenv_strength=0.5\n"), 1)
check("粗さのマップが無ければ、今までどおり「粗さ」の値を使う（画像も読まない）",
      "lookGgx(N, L, V, G0_pbr_rough)" in plain_fx and "rough_textureSampler" not in plain_fx)
check("粗さのマップの既定: 赤を読む・粗さとして読む",
      fx_shader.default_group("x")["rough_channel"] == 0 and fx_shader.default_group("x")["rough_invert"] is False
      and fx_shader.default_group("x")["rough_texture"] == "")
compiles("粗さのマップつきの fx が通る", rough_fx)

# ---- 影の板として重ねる（乗算）: 板の形のまま、下の色に影色を掛ける ------------------------------------
plane_look = fx_shader.parse_look("[group]\nname=rest\n[group]\nname=plane\nplane_shadow=1\nshadow_color=0.8,0.6,0.58\n[materials]\n1=1\n")
plane_fx = fx_shader.build_fx(plane_look, 2)
plane_ps = plane_fx[plane_fx.index("float4 G1_PS("):]
plane_ps = plane_ps[:plane_ps.index("\n}\n")]
rest_ps = plane_fx[plane_fx.index("float4 G0_PS("):]
rest_ps = rest_ps[:rest_ps.index("\n}\n")]
check("影の板は、影色を返す（強度と、テクスチャのアルファで加減する）",
      "return float4(lerp(float3(1.0, 1.0, 1.0), G1_ShadowColor, planeAmount), 1.0);" in plane_ps
      and "float planeAmount = G1_ShadowStrength * (use_texture ? tex2D(ObjTexSampler, IN.Tex).a : 1.0);" in plane_ps)
plane_tech = plane_fx[plane_fx.index("technique G1_Main"):]
plane_tech = plane_tech[:plane_tech.index("}\n}")]
rest_tech = plane_fx[plane_fx.index("technique G0_Main"):]
rest_tech = rest_tech[:rest_tech.index("}\n}")]
check("影の板は、乗算で重ねて、奥行きを書かない",
      "AlphaBlendEnable = TRUE; SrcBlend = DESTCOLOR; DestBlend = ZERO; ZWriteEnable = FALSE;" in plane_tech)
check("ほかのグループの描き方は変わらない", "DESTCOLOR" not in rest_tech and "planeAmount" not in rest_ps)
check("影の板の既定は切", fx_shader.default_group("x")["plane_shadow"] is False)
compiles("影の板として重ねる fx が通る", plane_fx)

# ---- 「見せない」だけで、影の形に使える ------------------------------------
only_look = fx_shader.parse_look("[group]\nname=rest\nfake_strength=1\n[group]\nname=plane\nfake_hide=1\nedge_own=1\nfake_offset=0\n"
                                 "[group]\nname=hair\nfake_cast=1\n[materials]\n1=1\n2=2\n")
only_files = fx_shader.build_files(only_look, "model")
mask_fx = only_files["fx/fake_mask.fx"]
check("「見せない」だけで、影を落とす側になる", "technique G1_Fake <" in mask_fx and "technique G1_FakeSkip" not in mask_fx
      and "technique G0_FakeSkip" in mask_fx)
check("見せない材質の形は、少し手前に置く（顔のすぐ前の板でも影になる）。ほかは、そのまま",
      "FakeVS(1.0, float2(0.000, 0.000), 0.100)" in mask_fx and "FakeVS(1.0, float2(0.000, 0.600), 0.000)" in mask_fx
      and "Out.Depth = 0.5 - (dot(at, FakeFront) + near) / (2.0 * FAKE_RANGE);" in mask_fx)
check("見せない材質は、薄い板（アルファ 0.3 未満）でも影になる", "FakePS(0.010, 0.010)" in mask_fx and "FakePS(0.300, 0.000)" in mask_fx
      and "clip(alpha - limit);" in mask_fx)
shape_look = fx_shader.parse_look("[group]\nname=rest\nfake_strength=1\n[group]\nname=plane\nfake_hide=1\nfake_alpha=0.5\nfake_offset=0\n"
                                  "[group]\nname=hair\nfake_cast=1\nfake_alpha=0.5\n[materials]\n1=1\n2=2\n")
shape_fx = fx_shader.build_files(shape_look, "model")["fx/fake_mask.fx"]
check("見せない材質の形は、画像のアルファが「形にするアルファ」より薄い所を切る（見せる材質には効かない）",
      "FakePS(0.010, 0.500)" in shape_fx and "FakePS(0.300, 0.000)" in shape_fx and "clip(texColor.a - shape);" in shape_fx)
check("形にするアルファの既定は 0.01（前と同じ形）", fx_shader.default_group("x")["fake_alpha"] == 0.01)
compiles("形にするアルファを変えた fake_mask.fx が通る", shape_fx)
light_look = fx_shader.parse_look("[group]\nname=rest\nfake_strength=1\n[group]\nname=nose\nfake_hide=1\nfake_light=1\nfake_offset=0\n"
                                  "sdf_texture=../t/n.png\nsdf_mode=5\nsdf_flip=1\n[group]\nname=plate\nfake_hide=1\nfake_light=1\n"
                                  "[group]\nname=dark\nfake_hide=1\n[materials]\n1=1\n2=2\n3=3\n")
light_fx = fx_shader.build_files(light_look, "model")["fx/fake_mask.fx"]
check("照明を受ける影の板は、自分のグループの明暗で光の当たる所を影の形から抜く",
      "PixelShader = compile ps_3_0 G1_FakeLightPS(0.010, 0.010);" in light_fx and "PixelShader = compile ps_3_0 G2_FakeLightPS(0.010, 0.010);" in light_fx
      and "PixelShader = compile ps_3_0 FakePS(0.010, 0.010);" in light_fx and "lookPlateDark(" in light_fx)
check("照明を受ける影の板は、グループの SDF の画像・頭のボーン・値を使う（SDF が無ければ法線だけ）",
      'texture G1_PlateTexture < string ResourceName = "../t/n.png"; >;' in light_fx and "float4(5.000, 0.000, 1.000, 0.060)" in light_fx
      and 'float4x4 G2_PlateHead : CONTROLOBJECT < string name = "(self)"; string item = "頭"; >;' in light_fx
      and "G2_PlateTexture" not in light_fx and "lookPlateDark(normalize(IN.Normal), normalize(-LightDirection), IN.At, 0.0," in light_fx)
check("照明を受けないなら、明暗の式は入らない", "lookPlateDark" not in shape_fx and "G1_FakeLightPS" not in shape_fx)
compiles("照明を受ける影の板の fake_mask.fx が通る", light_fx)
shift_fx = fx_shader.build_files(fx_shader.parse_look("[group]\nname=rest\nfake_strength=1\n[group]\nname=nose\nfake_hide=1\nfake_light=1\n"
                                                      "fake_light_shift=0.2\n[materials]\n1=1\n"), "model")["fx/fake_mask.fx"]
check("照明の影の出やすさは、照明を受ける影の板の影の範囲にだけ足す", "float4(0.000, 1.000, 0.000, 0.700)" in shift_fx)
angle_fx = fx_shader.build_files(fx_shader.parse_look("[group]\nname=rest\nfake_strength=1\n[group]\nname=nose\nfake_hide=1\nfake_light=1\n"
                                                      "fake_light_mode=1\nfake_light_angle=25\n[materials]\n1=1\n"), "model")["fx/fake_mask.fx"]
check("照明の決め方「光の角度（左右）」と角度が、影の板の式に渡る", "float2(1.000, 25.000)" in angle_fx and "float2(0.000, 10.000)" in light_fx)
compiles("光の角度で決める影の板の fake_mask.fx が通る", angle_fx)
hidden_fx = only_files["fx/plane.fx"]
check("見せない材質は、輪郭線・地面の影・セルフシャドウも出さない",
      'technique G0_NoEdge < string MMDPass = "edge"; > { }' in hidden_fx and 'technique G0_NoShadow < string MMDPass = "shadow"; > { }' in hidden_fx
      and 'technique G0_NoZplot < string MMDPass = "zplot"; > { }' in hidden_fx and "pass DrawOwnEdge" not in hidden_fx)
check("ほかの材質には、入らない", "NoShadow" not in only_files["fx/hair.fx"] and "NoZplot" not in only_files["fx/rest.fx"])
through_look = fx_shader.parse_look("[group]\nname=rest\n[group]\nname=brow\nthrough_show=1\n[group]\nname=hair\nthrough_hair=1\n"
                                    "[group]\nname=plane\nfake_hide=1\n[materials]\n1=1\n2=2\n3=3\n")
through_mask = fx_shader.build_files(through_look, "model")["fx/through_mask.fx"]
check("見せない材質は、髪ごしのマスクで目を隠さない", "technique G3_Skip <" in through_mask and "technique G3_Mask" not in through_mask)
for only_name, only_text in sorted(only_files.items()):
    if only_name.endswith(".fx"):
        compiles("%s が通る（見せないだけ）" % only_name, only_text)
compiles("髪ごしのマスクが通る（見せない材質つき）", through_mask)

# ---- 金属度のマップ ------------------------------------
metal_look = fx_shader.parse_look("[group]\nname=metal\npbr_strength=1\nenv_strength=0.5\npbr_metal=1\nmetal_texture=m.png\nmetal_channel=2\n")
metal_fx = fx_shader.build_fx(metal_look, 1)
check("金属度のマップを読んで、光沢と環境光の反射の金属度に掛ける",
      metal_fx.count("float metal = G0_pbr_metal * maskA.g * lookPick(tex2D(G0_metal_textureSampler, uv), G0_metal_channel);") == 2
      and "G0_metal_channel = 2" in metal_fx and "lookGgx(N, L, V, G0_pbr_rough)" in metal_fx)
both_fx = fx_shader.build_fx(fx_shader.parse_look("[group]\nname=m\npbr_strength=1\nenv_strength=0.5\npbr_metal=1\nmetal_texture=m.png\n"
                                                  "rough_texture=r.png\n"), 1)
check("粗さのマップと一緒に使える", both_fx.count("lookPick(tex2D(G0_metal_textureSampler, uv)") == 2
      and both_fx.count("lookRough(tex2D(G0_rough_textureSampler, uv)") == 2)
same_fx = fx_shader.build_fx(fx_shader.parse_look("[group]\nname=m\npbr_strength=1\nenv_strength=0.5\npbr_metal=1\nmetal_texture=orm.png\n"
                                                  "metal_channel=2\nrough_texture=orm.png\nrough_channel=1\n"), 1)
check("粗さと金属度が同じ画像なら、1 枚として読む（画像の枠を節約する）",
      "G0_metal_textureSampler" not in same_fx and same_fx.count("lookPick(tex2D(G0_rough_textureSampler, uv), G0_metal_channel)") == 2)
check("金属度のマップが無ければ、今までどおり", "float metal = G0_pbr_metal * maskA.g;" in plain_fx and "metal_texture" not in plain_fx)
check("金属度のマップの既定: なし・赤を読む", fx_shader.default_group("x")["metal_texture"] == "" and fx_shader.default_group("x")["metal_channel"] == 0)
for metal_name, metal_text in (("金属度", metal_fx), ("金属度と粗さ", both_fx), ("同じ画像", same_fx)):
    compiles("金属度のマップの fx が通る（%s）" % metal_name, metal_text)

# ---- 画像が多すぎるとき: 1 つの材質で 16 枚まで。優先度の低い画像から外す ------------------------------------
crowd = fx_shader.default_group("全部入り")
for crowd_key, crowd_kind, crowd_default, _crowd_lo, crowd_hi in fx_shader.FIELDS:
    if crowd_kind in "fb" and crowd_key not in ("fake_hide", "plane_shadow"):
        crowd[crowd_key] = True if crowd_kind == "b" else (crowd_default if crowd_default > 0 else min(crowd_hi, 0.5))
    if crowd_kind == "s" and crowd_key not in ("blush_morph", "sdf_bone"):
        crowd[crowd_key] = crowd_key + ".png"
crowd["through_hair"] = 0.5
crowd_files = fx_shader.build_files({"enabled": True, "groups": [crowd, shown], "materials": {1: 1}}, "m")
crowd_fx = crowd_files["fx/全部入り.fx"]
check("多すぎる画像を外して、外したものを .fx に書く", "画像が多すぎるので外したもの（MME は 1 つの材質で 16 枚まで）: detail_texture" in crowd_fx
      and "G0_detail_textureSampler" not in crowd_fx)
check("大事な画像は残す", all("G0_%sSampler" % k in crowd_fx for k in ("normal_texture", "metal_texture", "rough_texture", "mask_texture", "sdf_texture")))
for crowd_name, crowd_text in sorted(crowd_files.items()):
    if crowd_name.endswith(".fx"):
        compiles("画像が多すぎても %s が通る" % crowd_name, crowd_text)
check("足りているときは、外さない", "外したもの" not in metal_fx and "外したもの" not in with_images(len(ES_IMAGES) - 1, pbr_metal=1.0))

# ---- ハイライトの色を自分で決める（材質のスペキュラが 0 でも出る） ------------------------------------
own_fx = one(spec_own=True, spec_color=(1.0, 0.5, 0.25), spec_scale=2.0)
check("自前の色のハイライト: 決めた色と、決まった鋭さを使う",
      "float3 specColor = G0_SpecOwn * LightSpecular;" in own_fx and "G0_SpecOwn = float3(1.000, 0.500, 0.250);" in own_fx
      and "float specPower = 20.0;" in own_fx and "color += specColor * (shine * G0_SpecScale * lerp(1.0, lit, sdfAmount));" in own_fx)
check("切ってあれば、材質のスペキュラを使う", "float3 specColor = SpecularColor;" in plain and "float specPower = SpecularPower;" in plain
      and fx_shader.default_group("x")["spec_own"] is False)
compiles("自前の色のハイライトの fx が通る", own_fx)

# ---- 値は、定数ではなくパラメーターで渡す（定数だと、MME のコンパイラが値の組み合わせで失敗する） -----------------
packed = PACK("a\nstatic const float G0_X = 0.500;  // 説明\nstatic const float3 G0_C = float3(0.000, 1.000, 0.250);\n"
              "static const float G0_Y = -2.000;\nstatic const float2 spots[2] = { 1 };\nstatic const float Other = 1.0;\n")
check("値を 4 つずつまとめ、名前はそのまま使える",
      packed == "a\n// 値は 4 つずつまとめて渡す（定数で書くと、MME のコンパイラが組み合わせによって失敗する）。\n"
      "float4 LookPack0 = float4(0.500, -2.000, 0.000, 0.000); // G0_X, G0_Y\n"
      "float4 LookPack1 = float4(0.000, 1.000, 0.250, 0.000); // G0_C\n"
      "static float G0_X = LookPack0.x;  // 説明\nstatic float3 G0_C = LookPack1.xyz;\nstatic float G0_Y = LookPack0.y;\n"
      "static const float2 spots[2] = { 1 };\nstatic const float Other = 1.0;\n")
check("値が無ければ、何もしない", PACK("float4 a;\n") == "float4 a;\n")
# 実際に失敗した値: グラデーションの終わりの色の赤が 0。
grad_fail = dict(shade_pos=0.55, shade_soft=0.1, shadow_color=(0.6, 0.45, 0.7), toon_mix=0.0, selfshadow=0.0, spec_scale=0.0, sphere_scale=0.0,
                 grad_strength=0.9, grad_start=(0.2, 1.0, 0.4), grad_end=(0.0, 0.2, 1.0))
check("前は失敗していた値（定数のとき）", not fx_compile.compile_fx(one(**grad_fail).encode("cp932"))[0])
compiles("前は失敗していた値が通る", one(**grad_fail))

# ---- 凹みの影: 色を暗くしない使い方 ------------------------------------------------
ao_look = fx_shader.parse_look("[group]\nname=cloth\nmask_texture=m.png\nao_strength=1\nao_dark=0\n")
ao_fx = fx_shader.build_fx(ao_look, 1)
check("凹みの影は、色を暗くする割合を別に決められる（0 なら、影になりやすくするだけ）", ao_look["groups"][0]["ao_dark"] == 0.0
      and "G0_ao_dark = 0.000" in ao_fx and "lerp(1.0, 0.5 + 0.5 * maskA.b, G0_ao_strength * G0_ao_dark)" in ao_fx
      and "facing -= (1.0 - maskA.b) * 0.6 * G0_ao_strength;" in ao_fx)
check("凹みで色も暗くする割合の既定は 1（今までと同じ絵）", fx_shader.parse_look("[group]\nname=a\n")["groups"][0]["ao_dark"] == 1.0)
compiles("色を暗くしない凹みの影の fx が通る", ao_fx)

# ---- 影の縁の途切れ ------------------------------------------------------------
cut_look = fx_shader.parse_look("[group]\nname=skin\nsss_strength=0.8\nsss_break=0.5\nsss_break_scale=6\n")
cut_fx = fx_shader.build_fx(cut_look, 1)
check("影の縁の色を、所どころ途切れさせられる", "saturate((cut1 - G0_sss_break * 0.58) * 4.0 + 0.5)" in cut_fx
      and "G0_SssStrength * edgeCut);" in cut_fx and "sssOwnReach * lerp(0.35, 1.0, edgeCut) + sssBlur * 0.5" in cut_fx and "edgeCut = lerp(1.0, edgeCut, sssThin * sssThin);" in cut_fx and "G0_sss_break_scale = 6.000" in cut_fx)
plain_fx = fx_shader.build_fx(fx_shader.parse_look("[group]\nname=skin\nsss_strength=0.8\n"), 1)
check("途切れを使わないときは、その計算は入らない（縁はそのまま）", "cut1" not in plain_fx and "float edgeCut = 1.0;" in plain_fx)
compiles("影の縁の途切れの fx が通る", cut_fx)
hint_edge_fx = fx_shader.build_fx(fx_shader.parse_look("[group]\nname=skin\nsss_strength=0.8\nhint_texture=h.png\n"), 1)
check("ヒント画像があるときは、影の縁をヒント画像の境目に置く（境目の位置の値は使わない）", "sssEdge += tex2Dlod(G0_HintSampler" in hint_edge_fx
      and "sssEdge = G0_ShadePos" not in hint_edge_fx and "tex2Dlod(G0_HintSampler" not in cut_fx)
compiles("ヒント画像と影の縁の fx が通る", hint_edge_fx)

# ---- 髪の落とす影-------------------------------------------------
fake_look = fx_shader.parse_look("[group]\nname=default\n[group]\nname=face\nfake_strength=0.8\nfake_offset=2.0\nfake_x=0.7\n"
                                 "fake_y=-0.2\nfake_soft=0.4\n[group]\nname=hair\nfake_cast=1\nfake_offset=0.5\nfake_x=0.1\n[group]\nname=skin\n"
                                 "fake_strength=0.5\n[materials]\n0=1\n3=2\n4=2\n6=3\n")
check("髪の落とす影の項目が読める", fake_look["groups"][1]["fake_strength"] == 0.8 and fake_look["groups"][2]["fake_cast"] is True
      and fake_look["groups"][2]["fake_x"] == 0.1 and fake_look["groups"][0]["fake_offset"] == 0.6)
check("無くした項目（fake_y）の行は、読み飛ばす", "fake_y" not in fake_look["groups"][1] and "fake_y" not in fx_shader.format_look(fake_look))
check("書いて読んでも同じ", fx_shader.parse_look(fx_shader.format_look(fake_look)) == fake_look)
fake_files = fx_shader.build_files(fake_look, "model")
check("形を描く fake_mask.fx が出る", "fx/fake_mask.fx" in fake_files, str(sorted(fake_files)))
for name in sorted(fake_files):
    if name.endswith(".fx"):
        compiles("%s が通る（髪の落とす影）" % name, fake_files[name])
face_fx, hair_fx, base_fx = fake_files["fx/face.fx"], fake_files["fx/hair.fx"], fake_files["fx/default.fx"]
check("受ける側は、画像を作らせて読む", 'texture FakeRT : OFFSCREENRENDERTARGET' in face_fx and '"self = fake_mask.fx;"' in face_fx
      and "G0_FakeStrength = 0.800" in face_fx and "G0_FakeSoft = 0.400" in face_fx and "fakeAmount = G0_FakeStrength * fakeFacing;" in face_fx
      and "float FakeCover(float2 at, float mine, float2 reach, float2 slope)" in face_fx)
check("影の画像は、顔の正面から見た決まった大きさの絵（カメラに関係しない）", "int Width = FAKE_SIZE;" in face_fx and "#define FAKE_SIZE 4096" in face_fx
      and "#define FAKE_RANGE 3.0" in face_fx and "ViewPortRatio" not in face_fx.split("texture FakeRT")[1].split(">;")[0]
      and "dot(fakeP, FakeRight), -dot(fakeP, FakeUp)" in face_fx and "IN.ScreenPos" not in face_fx.split("// 落とす影: 顔の正面")[1].split("lit = min")[0])
check("縁のぎざぎざを減らす: 1 点ごとに隣の 4 画素をならして読む", "float FakeHit(float2 at, float mine)" in face_fx
      and "return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);" in face_fx and face_fx.count("FakeHit(at + off, mine + dot(off, slope))") == 2)
check("まわりの点は、面の傾きの分だけ直した奥行きと比べる（落とす影・セルフシャドウの縁）", "fakeSlope = clamp(LookSlope(fakeAt, fakeMine), -4.0, 4.0);" in face_fx
      and "float mine = z.z + clamp(dot(off, slope), -0.004, 0.004);" in face_fx and "float2 LookSlope(float2 at, float z)" in face_fx)
check("顔の正面を向いていない面と、画像の外には落とさない", "smoothstep(lerp(-0.1, 0.45, G0_FakeFrontOnly), lerp(0.2, 0.8, G0_FakeFrontOnly), dot(normalize(IN.Normal), FakeFront))" in face_fx
      and "if (any(saturate(fakeAt) != fakeAt))" in face_fx)
check("落とす側と、関係ないグループには入らない", "FakeRT" not in hair_fx and "FakeCover" not in hair_fx and "FakeRT" not in base_fx)
check("ずらす向きは、顔の下と横（頭のボーンから）", 'string item = "頭"' in fake_files["fx/fake_mask.fx"]
      and "float3 way = -FakeRight * shift.x - FakeUp * shift.y;" in fake_files["fx/fake_mask.fx"])
check("形を描く側は、カメラの行列を使わない", "WorldViewProjMatrix" not in fake_files["fx/fake_mask.fx"].split("// ---- 落とす影")[1]
      and "ViewProjMatrix" not in fake_files["fx/fake_mask.fx"].split("// ---- 落とす影")[1])
check("落とす影は、照明の向きを使わない", "LightDirection" not in fake_files["fx/fake_mask.fx"].split("// ---- 落とす影")[1])
edge_look = fx_shader.parse_look("[group]\nname=rest\n[group]\nname=face\nfake_strength=0.8\nsss_strength=0.6\nsss_width=0.1\n[group]\nname=hair\n"
                                 "fake_cast=1\n[group]\nname=plain\nfake_strength=0.5\n[materials]\n0=1\n3=2\n5=3\n")
edge_files = fx_shader.build_files(edge_look, "model")
check("影の縁の色は、落ち影と落とす影のふちにも付く", "openWide = ShadowWide(IN.ZCalcTex, 0.02 * G0_SssWidth * (1.0 + 14.0 * G0_SssBleed) + 0.003 * 0.000, openSlope);" in edge_files["fx/face.fx"]
      and "fakeWide = 1.0 - FakeCoverWide(" in edge_files["fx/face.fx"] and "float3(sssOwn, sssCast, sssFake) - sssSolid" in edge_files["fx/face.fx"])
check("縁の色は影の側にだけ置き、影の内側へにじませる（光の側には出さない）", "max(sssGlow * sssDark, sssPaint);" in edge_files["fx/face.fx"].split("float sssBand")[1].split("\n")[0]
      and "float sssEdge = G0_ShadePos, sssSoft = softAt," in edge_files["fx/face.fx"]
      and "sssSolid = 0.9 * pow(1.0 - G0_SssBleed, 4.0) / (1.0 + 14.0 * G0_SssBleed) * (sssReach / (sssReach + sssBlur));" in edge_files["fx/face.fx"]
      and "FakeCoverWide(fakeAt" in edge_files["fx/face.fx"] and "LookWideSpots[24]" in edge_files["fx/face.fx"] and "sssGlow" not in edge_files["fx/plain.fx"])
check("影の縁の色を使わないグループでは、ふちの場所を読まない", "ShadowWide(IN" not in edge_files["fx/plain.fx"] and "fakeWide = 1.0 - FakeCover" not in edge_files["fx/plain.fx"]
      and "sssBand" not in edge_files["fx/plain.fx"])
for name in sorted(edge_files):
    if name.endswith(".fx"):
        compiles("%s が通る（影の縁＋落とす影）" % name, edge_files[name])
mask_fx = fake_files["fx/fake_mask.fx"]
check("ずらす量は、影を落とす側のグループのもの（受ける側の値は使わない）",
      "FakeVS(1.0, float2(0.100, 0.500), 0.000)" in mask_fx and "2.000" not in mask_fx.split("// ---- 落とす影")[1]
      and "0.700" not in mask_fx.split("// ---- 落とす影")[1])
check("落とす側の材質だけを描く", 'technique G2_Fake < string MMDPass = "object"; string Subset = "3-4"; > {' in mask_fx
      and 'technique G1_FakeSkip < string MMDPass = "object"; string Subset = "0"; > { }' in mask_fx
      and 'technique G0_FakeSkip < string MMDPass = "object"; > { }' in mask_fx and mask_fx.count("pass DrawFakeStretch") == 2, mask_fx[-900:])
check("形は、引き伸ばしたもの・全体・半分の 3 回描く", mask_fx.count("compile vs_3_0 FakeVS(-1.0, float2(0.100, 0.500), 0.000)") == 2
      and mask_fx.count("compile vs_3_0 FakeVS(1.0, float2(0.100, 0.500), 0.000)") == 2
      and mask_fx.count("compile vs_3_0 FakeVS(0.5, float2(0.100, 0.500), 0.000)") == 2 and "CullMode = NONE" in mask_fx)
check("奥行きは、ずらす前の、顔の前後の位置を描く", "Out.Depth = 0.5 - (dot(at, FakeFront) + near) / (2.0 * FAKE_RANGE);" in mask_fx
      and "return float4(IN.Depth, 0.0, 0.0, 1.0);" in mask_fx)
check("受ける側は、決めた距離より手前の物だけを影にする", "G0_FakeGap = 0.050" in face_fx
      and "float fakeMine = 0.5 - (dot(fakeP, FakeFront) + G0_FakeGap) / (2.0 * FAKE_RANGE);" in face_fx)
two_look = fx_shader.parse_look("[group]\nname=rest\n[group]\nname=face\nfake_strength=0.8\n[group]\nname=hair\nfake_cast=1\nfake_offset=0.4\n"
                                "[group]\nname=hat\nfake_cast=1\nfake_offset=1.2\nfake_x=-0.3\nsdf_bone=上半身2\n[materials]\n0=1\n3=2\n5=3\n")
two_files = fx_shader.build_files(two_look, "model")
two_fx = two_files["fx/fake_mask.fx"]
check("影を落とすグループごとに、ずらす量を持つ。基準のボーンは、番号のいちばん小さい落とすグループのもの",
      "FakeVS(1.0, float2(0.000, 0.400), 0.000)" in two_fx and "FakeVS(1.0, float2(-0.300, 1.200), 0.000)" in two_fx
      and 'string item = "頭"' in two_fx and 'string item = "上半身2"' not in two_fx
      and 'string item = "頭"' in two_files["fx/face.fx"])
bone_look = fx_shader.parse_look("[group]\nname=rest\n[group]\nname=face\nfake_strength=0.8\n[group]\nname=hat\nfake_cast=1\nsdf_bone=首\n[materials]\n0=1\n3=2\n")
bone_files = fx_shader.build_files(bone_look, "model")
check("受ける側と形を描く側は、同じボーンを基準にする", 'string item = "首"' in bone_files["fx/fake_mask.fx"]
      and 'float4x4 FakeHead : CONTROLOBJECT < string name = "(self)"; string item = "首"; >;' in bone_files["fx/face.fx"])
compiles("落とすグループが 2 つの fake_mask.fx が通る", two_fx)
self_look = fx_shader.parse_look("[group]\nname=rest\n[group]\nname=face\nfake_cast=1\nfake_strength=0.6\nfake_gap=0.3\n[group]\nname=eye\n"
                                 "fake_strength=0.9\n[materials]\n2=1\n5=2\n")
self_files = fx_shader.build_files(self_look, "model")
check("同じグループが、落とす側と受ける側の両方になれる", "FakeRT" in self_files["fx/face.fx"] and "G0_FakeGap = 0.300" in self_files["fx/face.fx"]
      and 'technique G1_Fake < string MMDPass = "object"; string Subset = "2"; > {' in self_files["fx/fake_mask.fx"])
check("受ける側は何グループでもよい（目にもかかる）", "FakeRT" in self_files["fx/eye.fx"] and "G0_FakeStrength = 0.900" in self_files["fx/eye.fx"])
for name in sorted(self_files):
    if name.endswith(".fx"):
        compiles("%s が通る（落とす側と受ける側が同じ）" % name, self_files[name])
for text, why in (("[group]\n[group]\nfake_strength=0.8\n[materials]\n0=1\n", "落とす側がいない"),
                  ("[group]\n[group]\nfake_cast=1\n[materials]\n0=1\n", "受ける側がいない"),
                  ("[group]\n[group]\nfake_cast=1\n[group]\nfake_strength=0.5\n[materials]\n0=1\n", "受ける側に材質が無い")):
    files_none = fx_shader.build_files(fx_shader.parse_look(text), "model")
    check("%sときは、何も足さない" % why, "fx/fake_mask.fx" not in files_none and all("FakeRT" not in v for v in files_none.values()))
default_cast = fx_shader.parse_look("[group]\nname=rest\nfake_cast=1\n[group]\nname=face\nfake_strength=1\n[materials]\n2=1\n")
files_default = fx_shader.build_files(default_cast, "model")
check("既定のグループ（残り全部）も、落とす側になれる", 'technique G0_Fake < string MMDPass = "object"; > {' in files_default.get("fx/fake_mask.fx", ""))
clash_fake = fx_shader.parse_look("[group]\nname=fake_mask\nfake_cast=1\n[group]\nname=face\nfake_strength=1\n[materials]\n2=1\n")
check("グループの名前が fake_mask でも、ファイルがぶつからない", len(fx_shader.build_files(clash_fake, "model")) == 4,
      str(sorted(fx_shader.build_files(clash_fake, "model"))))
check("1 本だけの fx には入らない（別の fx が要るので）", "FakeRT" not in fx_shader.build_fx(fake_look, 8))
both_look = fx_shader.parse_look("[group]\nname=a\n[group]\nname=hair\nthrough_hair=0.5\nfake_cast=1\n[group]\nname=brow\nthrough_show=1\n"
                                 "[group]\nname=face\nfake_strength=0.7\nsdf_texture=a.png\n[materials]\n1=1\n2=2\n3=3\n")
both_files = fx_shader.build_files(both_look, "model")
check("髪ごしと一緒に使える", "fx/fake_mask.fx" in both_files and "fx/through_mask.fx" in both_files)
for name in sorted(both_files):
    if name.endswith(".fx"):
        compiles("%s が通る（髪ごし＋髪の落とす影＋SDF）" % name, both_files[name])
# Mac（Metal）用のシェーダーが、今の HLSL から作ってあるか（変えたら gen_msl.py で作り直す）。
import subprocess  # noqa: E402
_msl = subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "gen_msl.py"), "--check"],
                      capture_output=True, text=True, encoding="utf-8", errors="replace")
check("Mac 用のシェーダー（msl_gen.hpp）が新しい", _msl.returncode == 0, _msl.stdout.strip())
print("\n%d 件失敗" % len(failed) if failed else "\n全部通った")
sys.exit(1 if failed else 0)

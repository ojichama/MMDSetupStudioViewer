# -*- coding: utf-8 -*-
"""アドオンの fx_shader.py・fx_surface.py にある、.fx のひな形・項目・計算式を、ビューアへ写す。

    python gen_fx_templates.py [アドオンのフォルダ]

書き直すファイル:
    viewer/fx_templates.inc        .fx のひな形と、質感の計算式の表（書き出し用）
    viewer/look_fields.inc         項目の表（名前・範囲・既定・シェーダーへ渡す場所）
    viewer/look_ui.inc             画面の見出し・説明・素材のひな形（tools/look_ui.py から）
    viewer/shaders/gen/*.hlsli     質感の計算式（D3D12）
    viewer/shaders/msl_gen.hpp     Mac（Metal）用。最後に gen_msl.py を呼んで、上の HLSL から作る

正本はアドオン側。アドオンを変えたら、これを走らせてから fx_export_parity.py で
「ビューアの書き出しがアドオンと 1 文字も違わない」ことを確かめる。
"""
import io
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ADDON = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
    os.environ["APPDATA"], "Blender Foundation", "Blender", "5.3", "extensions",
    "user_default", "mmd_setup_studio")
sys.path.insert(0, HERE)
sys.path.insert(0, ADDON)
sys.stdout.reconfigure(encoding="utf-8", errors="replace")
import fx_shader  # noqa: E402
import fx_surface  # noqa: E402
import look_ui  # noqa: E402

VIEWER = os.path.normpath(os.path.join(HERE, "..", "viewer"))
NOTE = "// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。\n"
CHUNK = 4000  # 1 つの文字列の上限（MSVC は約 16000 バイトまで）


def write(name, text):
    path = os.path.join(VIEWER, name)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    old = io.open(path, encoding="utf-8", newline="").read() if os.path.exists(path) else None
    if old != text:  # 変わらなければ触らない（作り直しを増やさない）
        with io.open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        print("wrote", name, len(text))


def literal(text):
    """raw 文字列に分けて並べる（改行の所で切る）。"""
    assert ')FX"' not in text
    out, part = [], ""
    for line in text.splitlines(True):
        if part and len((part + line).encode("utf-8")) > CHUNK:
            out.append(part)
            part = ""
        part += line
    out.append(part)
    return "\n    ".join('R"FX(%s)FX"' % p for p in out)


def quoted(text):
    assert '"' not in text and "\\" not in text
    return '"%s"' % text


def number(value):
    text = repr(float(value))
    return text + "f"


def camel(key):
    return {"selfshadow": "SelfShadow"}.get(key, "".join(w.capitalize() for w in key.split("_")))


# ---- 1. .fx のひな形 -------------------------------------------------------------
NAMES = ("_HEADER", "_GROUP_VALUES", "_TEXTURE", "_GROUP_PS", "_LIT_NUMBER", "_LIT_HINT", "_EDGE_NUMBER", "_EDGE_HINT", "_DARK_NUMBER",
         "_DARK_TEXTURE", "_SSS_MIX", "_GROUP_EDGE_PS", "_TECHNIQUE", "_MAIN_PASS", "_EDGE_PASS", "_EDGE_OFF", "_HIDE_OFF",
         "_FOOTER", "_EXCELLENT", "_OPEN_MMD", "_OPEN_EXCELLENT", "_SHADE_EXCELLENT", "_AO_EXCELLENT", "_THROUGH_TARGET", "_THROUGH_MIX", "_MASK_SHOWN_PS", "_MASK_SHOWN_PASS", "_MASK_OCCLUDER",
         "_MASK_OCCLUDER_PASS", "_MASK_FOOTER", "_FAKE_TARGET", "_FAKE_VALUES", "_FAKE_MIX", "_FAKE_MASK", "_FAKE_PASS", "_FAKE_LIGHT", "_OPEN_WIDE", "_FAKE_WIDE")
lines = [NOTE]
for name in NAMES:
    lines.append("const char k%s[] =\n    %s;\n" % (
        "".join(w.capitalize() for w in name.strip("_").split("_")), literal(getattr(fx_shader, name))))
lines.append("const char kFxLibrary[] =\n    %s;\n" % literal(fx_shader.fx_library))
lines.append("// 質感の計算式。conditions は「項目:判定」を空白で並べたもの。\n"
             "struct FxBlock {\n    const char *name, *marker, *conditions, *text, *declare;\n};\n"
             "const FxBlock kFxBlocks[] = {")
for block in fx_surface.BLOCKS:
    lines.append("    {%s, %s, %s,\n    %s,\n    %s}," % (
        quoted(block.name), quoted(block.marker), quoted(" ".join("%s:%s" % c for c in block.conditions)),
        literal(block.text), literal(block.declare)))
lines.append("};\nconst char* const kFxMarkers[] = {%s};\n" % ", ".join(quoted(m) for m in fx_surface.MARKERS))
write("fx_templates.inc", "\n".join(lines))

# ---- 2. 項目の表 ------------------------------------------------------------------
numbers = [f for f in fx_shader.FIELDS if f[1] != "s"]
texts = [f for f in fx_shader.FIELDS if f[1] == "s"]
addresses = dict(fx_surface.TEXTS, hint_texture="CLAMP", shadow_texture="WRAP")
surface = {f[0] for f in fx_surface.FIELDS}
missing = [f[0] for f in fx_shader.FIELDS if f[0] not in look_ui.LABELS]
assert not missing, missing
# シェーダーへ渡す場所（float の番号）。色は 4 つの組の頭にそろえる。
slots, at = {}, 0
for key, kind, *_rest in numbers:
    if kind == "c":
        at = (at + 3) // 4 * 4
        slots[key] = at
        at += 4  # 4 つ目は空けておく（Metal と D3D で並びが変わらないように）
    else:
        slots[key] = at
        at += 1
for key, *_rest in texts:
    slots[key] = at
    at += 1
vectors = (at + 3) // 4
lines = [NOTE, "// LOOK_FIELD(列挙の名前, 項目名, 画面の名前, 種類, 既定 3 つ, 最小, 最大, シェーダーの場所, 選ぶもの, 質感か)"]
for key, kind, default, lo, hi in numbers:
    label, _bar, choices = look_ui.LABELS[key].partition("|")
    value = default if kind == "c" else (float(default), 0.0, 0.0)
    lines.append("LOOK_FIELD(%s, %s, %s, '%s', %s, %s, %s, %d, %s, %s)" % (
        camel(key), quoted(key), quoted(label), kind, ", ".join(number(v) for v in value), number(lo), number(hi),
        slots[key], quoted(choices), "true" if (key in surface and not key.startswith(("soft_", "fade_", "paint_", "cast_", "sdf_")))
        or key.startswith(("sss_", "spec_")) else "false"))
lines.append("// LOOK_TEXT(列挙の名前, 項目名, 画面の名前, 画像か, 繰り返すか, シェーダーの場所)")
for key, *_rest in texts:
    lines.append("LOOK_TEXT(%s, %s, %s, %s, %s, %d)" % (
        camel(key), quoted(key), quoted(look_ui.LABELS[key]), "true" if addresses[key] else "false",
        "true" if addresses[key] == "WRAP" else "false", slots[key]))
write("look_fields.inc", "\n".join(lines) + "\n")
write("look_data.inc", NOTE + "constexpr int kLookDataVectors = %d; // シェーダーへ渡す 4 つ組の数\n" % vectors +
      "constexpr int kLookImageCount = %d; // 画像の数（文字だけの項目を除く）\n" % sum(1 for f in texts if addresses[f[0]]))

# ---- 3. 画面 ----------------------------------------------------------------------
text_keys = {f[0] for f in texts}
kinds = {f[0]: f[1] for f in fx_shader.FIELDS}
placed = []
lines = [NOTE, "const SectionInfo kSections[] = {"]
for title, keys in look_ui.SECTIONS:
    keys = keys.split()
    placed += keys
    lines.append("    {%s, %s, {%s}}," % (
        quoted(title.lstrip("*")), "true" if title.startswith("*") else "false",
        ", ".join(("~kText%s" if k in text_keys else "kLook%s") % camel(k) for k in keys)))
lines.append("};")
placed += look_ui.HIDDEN.split()  # 画面に出さない項目も、どこかに決めてあること
assert sorted(placed) == sorted(f[0] for f in fx_shader.FIELDS), set(placed) ^ {f[0] for f in fx_shader.FIELDS}
lines.append("struct TipInfo {\n    const char *key, *tip;\n};\nconst TipInfo kTips[] = {")
lines += ["    {%s, %s}," % (quoted(k), quoted(v)) for k, v in look_ui.TIPS.items()]
lines.append("};\nconst PresetInfo kPresets[] = {")
for title, values in look_ui.PRESETS:
    items = []
    for key, value in values.items():
        value = value if isinstance(value, tuple) else (value, 0.0, 0.0)
        items.append("{kLook%s, {%s}}" % (camel(key), ", ".join(number(v) for v in value)))
    lines.append("    {%s, {%s}}," % (quoted(title), ", ".join(items)))
lines.append("};")
write("look_ui.inc", "\n".join(lines) + "\n")

# ---- 4. シェーダー ----------------------------------------------------------------
images = [key for key, *_rest in texts if addresses[key]]
assert images == ["hint_texture", "shadow_texture"] + [k for k, a in fx_surface.TEXTS if a]


def to_shader(text, sample):
    text = text.replace("@G@_blushAmount", "1.0").replace("@G@_ShadePos", "look_shade_pos").replace("@G@_ShadeSoft", "look_shade_soft")
    text = re.sub("@G@_([a-z0-9_]+)", r"look_\1", text)
    grad = sample if "sample(" in sample else sample.replace(".Sample(", ".SampleGrad(")  # 細かさを指定して読む（MSL は引数で）
    text = re.sub("@TG_([a-z0-9_]+)@", lambda m: grad % {"k": m.group(1)}, text)
    return re.sub("@T_([a-z0-9_]+)@", lambda m: sample % {"k": m.group(1)}, text)


def condition(block):
    parts = []
    for key, test in block.conditions:
        parts.append({">0": "look_%s > 0.0", "set": "look_has_%s > 0.5", "unset": "look_has_%s < 0.5",
                      "hue": "(look_%s != 0.0 || look_shadow_sat != 1.0)"}[test] % key)
    return " && ".join(parts)


def macros(prefix):
    out = []
    for key, kind, *_rest in numbers:
        out.append("#define look_%s %slookData[%d].%s" % (
            key, prefix, slots[key] // 4, "xyz" if kind == "c" else "xyzw"[slots[key] % 4]))
    for key, *_rest in texts:
        out.append("#define look_has_%s %slookData[%d].%s" % (key, prefix, slots[key] // 4, "xyzw"[slots[key] % 4]))
    # 顔の向き（頭のボーンから。値は描くときに入れる）。
    for name in ("Front", "Up", "Right", "Center"):
        out.append("#define look_sdf%s %shead%s.xyz" % (name, prefix, name))
    out.append("#define look_eyeFront %sheadFront.xyz" % prefix)
    return "\n".join(out) + "\n"


def marker_code(marker, sample):
    out = []
    for block in fx_surface.BLOCKS:
        if block.marker == marker:
            out.append("    if (%s) { // %s\n%s    }\n" % (condition(block), block.name, to_shader(block.text, sample)))
    return "".join(out)


first = 3  # 0〜2 はトゥーン・主テクスチャ・スフィア（髪ごしのマスクは、サンプラーなしで読む枠にある）
# サンプラーつきの画像は、1 つのシェーダーで 16 枚まで。明暗のヒント画像（横 1 列を読むだけ）は、サンプラーなしで読む枠に置く。
images = [key for key in images if key != "hint_texture"]
assert first + len(images) <= 16, len(images)
hlsl = [NOTE, "#define LOOK_DATA_VECTORS %d" % vectors, macros("")]
for i, key in enumerate(images):
    hlsl.append("Texture2D<float4> lookImage_%s : register(t%d, space2);\nSamplerState lookSampler_%s : register(s%d, space2);"
                % (key, first + i, key, first + i))
write(os.path.join("shaders", "gen", "declare.hlsli"), "\n".join(hlsl) + "\n")
write(os.path.join("shaders", "gen", "library.hlsli"), NOTE + fx_surface.LIBRARY)
HLSL_SAMPLE = "lookImage_%(k)s.Sample(lookSampler_%(k)s,"
VIEWER_MARKERS = [m for m in fx_surface.MARKERS if m not in fx_surface.FX_ONLY]
for marker in VIEWER_MARKERS:
    write(os.path.join("shaders", "gen", marker.lower() + ".hlsli"), NOTE + marker_code(marker, HLSL_SAMPLE))

print("fields", len(numbers), "texts", len(texts), "images", len(images), "vectors", vectors)

# Mac（Metal）用は、ここで書いた HLSL から gen_msl.py が作る（変換の道具が無ければ、作り直すよう知らせるだけ）。
import subprocess  # noqa: E402
r = subprocess.run([sys.executable, os.path.join(HERE, "gen_msl.py")], capture_output=True, text=True, encoding="utf-8", errors="replace")
print((r.stdout.strip().splitlines() or [""])[-1] if r.returncode == 0 else "Mac 用のシェーダーを作れません（gen_msl.py）:\n" + r.stdout + r.stderr)

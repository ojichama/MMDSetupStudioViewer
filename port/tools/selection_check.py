# selection_test が書いた .sel.json を、JSON として読んで中身を確かめる。
#   python selection_check.py <model.pmx> <out.sel.json>
# 頂点の位置は、PMX をここで読み直した値と突き合わせる。
import json
import struct
import sys

pmx, out = sys.argv[1], sys.argv[2]


def pmx_vertices(path, wanted):
    d = open(path, 'rb').read()
    o = 4 + 4
    n = d[o]
    g = d[o + 1:o + 1 + n]
    o += 1 + n
    add, bone = g[1], g[5]
    for _ in range(4):
        length, = struct.unpack_from('<i', d, o)
        o += 4 + length
    count, = struct.unpack_from('<i', d, o)
    o += 4
    found = {}
    for i in range(count):
        if i in wanted:
            found[i] = struct.unpack_from('<3f', d, o)
        o += 12 + 12 + 8 + 16 * add
        kind = d[o]
        o += 1 + {0: bone, 1: 2 * bone + 4, 2: 4 * bone + 16, 3: 2 * bone + 4 + 36, 4: 4 * bone + 16}[kind] + 4
    return found


failed = 0


def check(ok, what):
    global failed
    print(('ok  ' if ok else 'FAIL') + ': ' + what)
    failed += 0 if ok else 1


v = json.load(open(out, encoding='utf-8'))
check(v['format'] == 'mmd_pbe_selection/2', '形式の名前が mmd_pbe_selection/2')
check(v['mode'] == 'vertex', '頂点だけのときの mode は vertex')
check([row[0] for row in v['vertices']] == [0, 5, 17], '頂点の番号が 0, 5, 17')
expected = pmx_vertices(pmx, {0, 5, 17})
close = all(abs(row[1 + k] - expected[row[0]][k]) < 1e-5 for row in v['vertices'] for k in range(3))
check(close, '頂点の位置が、PMX に書かれている位置と同じ')
check(v['names'] == [] and v['count'] == 3, '名前は空で、件数は 3')

b = json.load(open(out + '.bone.json', encoding='utf-8'))
check(b['mode'] == 'bone', 'ボーンが入っていれば mode は bone')
check(len(b['names']) == 4 and all(isinstance(n, str) and n for n in b['names']),
      'ボーン 3 つと剛体 1 つの名前が、文字列で入っている')
check(b['count'] == 7, '件数は 頂点 3 + 名前 4')
print('      names:', b['names'])

r = json.load(open(out + '.rigid.json', encoding='utf-8'))
check(r['mode'] == 'rigid' and len(r['names']) == 1 and r['vertices'] == [], '剛体だけなら mode は rigid')

e = json.load(open(out + '.empty.json', encoding='utf-8'))
check(e['count'] == 0 and e['vertices'] == [] and e['names'] == [], '空の選択も、読める JSON になる')
print('selection_check: ' + ('ALL OK' if failed == 0 else '%d FAILED' % failed))
sys.exit(1 if failed else 0)

# vmd_list_test が出した VMD の概要を、ここで読み直した値と突き合わせる。
#   python vmd_info_check.py <vmd_list_test の実行ファイル> <motion.vmd>
import re
import struct
import subprocess
import sys

exe, vmd = sys.argv[1], sys.argv[2]
d = open(vmd, 'rb').read()
v2 = d[:25] == b'Vocaloid Motion Data 0002'
o = 30
name = d[o:o + (20 if v2 else 10)].split(b'\0')[0].decode('cp932', 'replace')
o += 20 if v2 else 10
last = 0
counts = []
for name_bytes, rest in ((15, 92), (15, 4), (0, 57), (0, 24), (0, 5)):
    n, = struct.unpack_from('<I', d, o)
    o += 4
    counts.append(n)
    for _ in range(n):
        frame, = struct.unpack_from('<I', d, o + name_bytes)
        last = max(last, frame)
        o += name_bytes + 4 + rest
display, = struct.unpack_from('<I', d, o) if o + 4 <= len(d) else (0,)

out = subprocess.run([exe, vmd], capture_output=True).stdout.decode('utf-8', 'replace')
m = re.search(r'INFO version=(.+?) bones=(\d+) morphs=(\d+) cameras=(\d+) lights=(\d+) display=(\d+) last=(\d+)', out)
got_name = re.search(r'NAME (.*)', out).group(1).strip()
want = ('2.0 (MMD3)' if v2 else '1.0', counts[0], counts[1], counts[2], counts[3], display, last)
got = (m.group(1),) + tuple(int(x) for x in m.groups()[1:])
ok = want == got and got_name == name
print('expected', want, repr(name))
print('got     ', got, repr(got_name))
print('vmd_info_check: ' + ('ALL OK' if ok else 'FAILED'))
sys.exit(0 if ok else 1)

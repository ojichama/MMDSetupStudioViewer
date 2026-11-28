# -*- coding: utf-8 -*-
"""MME のコンパイラ（D3DCompiler_43）を落とす .fx が無いかを、ランダムな設定で確かめる。

    python fx_fuzz.py [設定の数]

質感の計算式を足したら走らせる（1000 で 2〜3 分）。組み合わせによってコンパイラ自身が落ちることがあり、
そうなると MMD ごと落ちる（2026-11-24、smoothstep(-soft, soft, x) を 2 か所から呼ぶ形で起きた）。
落ちたものは、このフォルダの fx_fuzz_bad_*.fx に残す。
"""
import multiprocessing as mp
import os
import random
import sys
import time

T = S = os.path.dirname(os.path.abspath(__file__))
A = os.path.join(os.environ["APPDATA"], "Blender Foundation", "Blender", "5.3", "extensions", "user_default", "mmd_setup_studio")
sys.path[:0] = [T, A]
import fx_compile
import fx_shader


def worker(q, out):
    while True:
        job = q.get()
        if job is None:
            return
        n, name, text = job
        try:
            ok, msg, _ = fx_compile.compile_fx(text.encode("cp932", "replace"))
            out.put((n, name, ok, msg[:200] if not ok else ""))
        except OSError as e:
            out.put((n, name, False, "CRASH " + str(e)))
            out.close()
            out.join_thread()
            os._exit(1)


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    src = open(os.path.join(T, "fx_export_parity.py"), encoding="utf-8").read()
    scope = {"random": random, "fx_shader": fx_shader}
    exec(src[src.index("NAMES = "):src.index("bad = compiled")], scope)
    q, out = mp.Queue(40), mp.Queue()
    procs = [mp.Process(target=worker, args=(q, out)) for _ in range(8)]
    for p in procs:
        p.start()
    sent = done = 0
    bad = []
    kept = {}

    def collect():
        global done
        while True:
            try:
                m = out.get_nowait()
            except Exception:
                break
            done += 1
            text = kept.pop((m[0], m[1]), "")
            if not m[2]:
                bad.append(m)
                open(os.path.join(S, "fx_fuzz_bad_%d_%d.fx" % (m[0], len(bad))), "wb").write(text.encode("cp932", "replace"))
        for i, p in enumerate(procs):
            if not p.is_alive():
                procs[i] = mp.Process(target=worker, args=(q, out))
                procs[i].start()

    for n in range(int(sys.argv[1]) if len(sys.argv) > 1 else 1000):
        look = scope["random_look"]()
        scope["rng"].choice("abc")
        for name, text in fx_shader.build_files(look, "m").items():
            if name.endswith(".fx"):
                kept[(n, name)] = text
                while q.full():
                    collect()
                    time.sleep(0.01)
                q.put((n, name, text))
                sent += 1
        collect()
    end = time.time() + 30
    while done < sent and time.time() < end:
        collect()
        time.sleep(0.05)
    for p in procs:
        p.terminate()
    print("sent", sent, "done", done, "bad", len(bad), "crash", sum(1 for b in bad if b[3].startswith("CRASH")))
    for b in bad[:10]:
        print(b[0], b[1], b[3][:150])
    sys.exit(1 if bad or done < sent else 0)

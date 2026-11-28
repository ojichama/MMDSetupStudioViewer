# -*- coding: utf-8 -*-
"""MME のエフェクト（.fx）が文法として通るかを確かめる道具。

MME は D3DX9 の D3DXCreateEffect で .fx を読む。その中身は D3DCompiler_43.dll の
「fx_2_0」なので、同じ DLL を直接呼んで同じ結果を得る（MMD を起動しなくてよい）。

使い方:  python fx_compile.py some.fx [more.fx ...]
          通れば 0、通らなければ 1 を返し、コンパイラの文をそのまま出す。
"""
import ctypes
import os
import sys

_DLL_NAMES = ("D3DCompiler_43.dll", "D3DCompiler_47.dll")


def _load():
    for name in _DLL_NAMES:
        try:
            return ctypes.WinDLL(name), name
        except OSError:
            continue
    raise OSError("D3DCompiler が見つからない")


def _blob_bytes(blob):
    """ID3DBlob の中身を取り出して、解放する。"""
    if not blob:
        return b""
    vtable = ctypes.cast(ctypes.cast(blob, ctypes.POINTER(ctypes.c_void_p))[0],
                         ctypes.POINTER(ctypes.c_void_p))
    get_pointer = ctypes.WINFUNCTYPE(ctypes.c_void_p, ctypes.c_void_p)(vtable[3])
    get_size = ctypes.WINFUNCTYPE(ctypes.c_size_t, ctypes.c_void_p)(vtable[4])
    release = ctypes.WINFUNCTYPE(ctypes.c_ulong, ctypes.c_void_p)(vtable[2])
    data = ctypes.string_at(get_pointer(blob), get_size(blob))
    release(blob)
    return data


def compile_fx(source, name="memory.fx"):
    """source（bytes。Shift_JIS のまま）を fx_2_0 でコンパイルする。

    返すのは (通ったか, コンパイラの文, 使った DLL の名前)。
    """
    dll, dll_name = _load()
    fn = dll.D3DCompile
    fn.restype = ctypes.c_long
    fn.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_char_p, ctypes.c_void_p,
                   ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint,
                   ctypes.c_uint, ctypes.POINTER(ctypes.c_void_p),
                   ctypes.POINTER(ctypes.c_void_p)]
    code = ctypes.c_void_p()
    errors = ctypes.c_void_p()
    result = fn(source, len(source), name.encode("mbcs", "replace"), None, None, None,
                b"fx_2_0", 0, 0, ctypes.byref(code), ctypes.byref(errors))
    message = _blob_bytes(errors.value).decode("mbcs", "replace").rstrip("\x00")
    _blob_bytes(code.value)
    return result >= 0, message, dll_name


def main(argv):
    bad = 0
    for path in argv[1:]:
        with open(path, "rb") as f:
            ok, message, dll_name = compile_fx(f.read(), os.path.basename(path))
        print("%s  %s  (%s)" % ("OK " if ok else "NG ", path, dll_name))
        if message:
            print(message)
        bad += 0 if ok else 1
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

// unknwn.h の差し替え（mds_sim_compat 用）: COM の最小限。
// コアは D3D9 / DirectSound のオブジェクトを COM のインターフェース越しに呼ぶ。
// ここではその形（仮想関数の表）だけを持ち、中身は sim 側の実装クラスが用意する。
#pragma once
#include "windows.h"

struct GUID {
    DWORD Data1;
    WORD Data2;
    WORD Data3;
    BYTE Data4[8];
};
using IID = GUID;
using CLSID = GUID;
using REFIID = const IID&;
using REFGUID = const GUID&;
using REFCLSID = const CLSID&;

struct IUnknown {
    virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void** object) {
        if (object)
            *object = nullptr;
        return E_NOINTERFACE;
    }
    virtual ULONG STDMETHODCALLTYPE AddRef() = 0;
    virtual ULONG STDMETHODCALLTYPE Release() = 0;

protected:
    virtual ~IUnknown() = default;
};
using LPUNKNOWN = IUnknown*;

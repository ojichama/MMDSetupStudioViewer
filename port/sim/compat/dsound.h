// dsound.h の差し替え（mds_sim_compat 用）
// コアの音声スレッド（src/app/subsystem_init.cpp）が呼ぶメソッドだけ。sim は音を
// 出さないので、バッファは作られず（WaveStartPlayback が false を返す）、ここが
// 実際に呼ばれることはない。型が通れば足りる。
#pragma once
#include "mmsystem.h"
#include "unknwn.h"

#define DS_OK S_OK
#define DSERR_BUFFERLOST MAKE_HRESULT(1, 0x878, 150)
#define DSBPLAY_LOOPING 0x00000001
#define DSBSTATUS_PLAYING 0x00000001

struct IDirectSoundBuffer : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetCurrentPosition(LPDWORD play, LPDWORD write) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetStatus(LPDWORD status) = 0;
    virtual HRESULT STDMETHODCALLTYPE Lock(DWORD offset, DWORD bytes, LPVOID* p1, LPDWORD l1,
                                           LPVOID* p2, LPDWORD l2, DWORD flags) = 0;
    virtual HRESULT STDMETHODCALLTYPE Play(DWORD reserved, DWORD priority, DWORD flags) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetCurrentPosition(DWORD position) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetVolume(LONG volume) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetFrequency(DWORD frequency) = 0;
    virtual HRESULT STDMETHODCALLTYPE Stop() = 0;
    virtual HRESULT STDMETHODCALLTYPE Unlock(LPVOID p1, DWORD l1, LPVOID p2, DWORD l2) = 0;
    virtual HRESULT STDMETHODCALLTYPE Restore() = 0;
};
using LPDIRECTSOUNDBUFFER = IDirectSoundBuffer*;

struct IDirectSound : IUnknown {};
using LPDIRECTSOUND = IDirectSound*;

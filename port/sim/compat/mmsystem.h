// mmsystem.h の差し替え（mds_sim_compat 用）: 時計と WAVEFORMATEX だけ。
#pragma once
#include "windows.h"

using MMRESULT = UINT;
#define TIMERR_NOERROR 0
#define WAVE_FORMAT_PCM 1

inline DWORD timeGetTime() { return mdscompat::TickMilliseconds(); }
inline MMRESULT timeBeginPeriod(UINT) { return TIMERR_NOERROR; }
inline MMRESULT timeEndPeriod(UINT) { return TIMERR_NOERROR; }

// SDK と同じく 1 バイト詰め（18 バイト）。WaveAudioContext に埋め込まれている。
#pragma pack(push, 1)
struct WAVEFORMATEX {
    WORD wFormatTag;
    WORD nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    WORD nBlockAlign;
    WORD wBitsPerSample;
    WORD cbSize;
};
#pragma pack(pop)
using LPWAVEFORMATEX = WAVEFORMATEX*;
static_assert(sizeof(WAVEFORMATEX) == 18, "WAVEFORMATEX is packed in the SDK");

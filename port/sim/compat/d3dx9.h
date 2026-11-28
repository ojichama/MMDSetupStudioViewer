// d3dx9.h の差し替え（mds_sim_compat 用）
// include/mikudancestudio/d3dx_dyn.hpp が名前を引く D3DX の型と関数の宣言。
// 数学 13 個の実体は sim/d3dx_math.cpp。それ以外（テクスチャ・メッシュ・
// エフェクト）は sim では呼ばれないので宣言だけ。
#pragma once
#include "d3d9.h"

struct D3DXVECTOR3 {
    float x, y, z;
};
struct D3DXVECTOR4 {
    float x, y, z, w;
};
struct D3DXQUATERNION {
    float x, y, z, w;
};
struct D3DXMATRIX : D3DMATRIX {};
static_assert(sizeof(D3DXMATRIX) == 64, "D3DXMATRIX layout");

enum D3DXIMAGE_FILEFORMAT : int {
    D3DXIFF_BMP = 0,
    D3DXIFF_JPG = 1,
    D3DXIFF_TGA = 2,
    D3DXIFF_PNG = 3,
    D3DXIFF_DDS = 4,
    D3DXIFF_FORCE_DWORD = 0x7fffffff
};
struct D3DXIMAGE_INFO {
    UINT Width;
    UINT Height;
    UINT Depth;
    UINT MipLevels;
    D3DFORMAT Format;
    D3DRESOURCETYPE ResourceType;
    D3DXIMAGE_FILEFORMAT ImageFileFormat;
};
static_assert(sizeof(D3DXIMAGE_INFO) == 28, "D3DXIMAGE_INFO layout");
struct D3DXMACRO {
    LPCSTR Name;
    LPCSTR Definition;
};
struct ID3DXBuffer : IUnknown {
    virtual LPVOID STDMETHODCALLTYPE GetBufferPointer() = 0;
    virtual DWORD STDMETHODCALLTYPE GetBufferSize() = 0;
};
struct ID3DXInclude;
struct ID3DXEffectPool;
struct ID3DXEffect;
struct ID3DXMesh;
#define D3DX_DEFAULT ((UINT)-1)

D3DXMATRIX* WINAPI D3DXMatrixMultiply(D3DXMATRIX*, const D3DXMATRIX*, const D3DXMATRIX*);
D3DXMATRIX* WINAPI D3DXMatrixInverse(D3DXMATRIX*, FLOAT*, const D3DXMATRIX*);
D3DXMATRIX* WINAPI D3DXMatrixPerspectiveFovLH(D3DXMATRIX*, FLOAT, FLOAT, FLOAT, FLOAT);
D3DXMATRIX* WINAPI D3DXMatrixLookAtLH(D3DXMATRIX*, const D3DXVECTOR3*, const D3DXVECTOR3*,
                                      const D3DXVECTOR3*);
D3DXMATRIX* WINAPI D3DXMatrixRotationQuaternion(D3DXMATRIX*, const D3DXQUATERNION*);
D3DXMATRIX* WINAPI D3DXMatrixRotationX(D3DXMATRIX*, FLOAT);
D3DXMATRIX* WINAPI D3DXMatrixRotationY(D3DXMATRIX*, FLOAT);
D3DXMATRIX* WINAPI D3DXMatrixRotationZ(D3DXMATRIX*, FLOAT);
D3DXMATRIX* WINAPI D3DXMatrixTranslation(D3DXMATRIX*, FLOAT, FLOAT, FLOAT);
D3DXMATRIX* WINAPI D3DXMatrixScaling(D3DXMATRIX*, FLOAT, FLOAT, FLOAT);
D3DXVECTOR4* WINAPI D3DXVec3Transform(D3DXVECTOR4*, const D3DXVECTOR3*, const D3DXMATRIX*);
D3DXVECTOR3* WINAPI D3DXVec3Normalize(D3DXVECTOR3*, const D3DXVECTOR3*);
D3DXQUATERNION* WINAPI D3DXQuaternionMultiply(D3DXQUATERNION*, const D3DXQUATERNION*,
                                              const D3DXQUATERNION*);
D3DXQUATERNION* WINAPI D3DXQuaternionNormalize(D3DXQUATERNION*, const D3DXQUATERNION*);
D3DXQUATERNION* WINAPI D3DXQuaternionInverse(D3DXQUATERNION*, const D3DXQUATERNION*);
D3DXQUATERNION* WINAPI D3DXQuaternionRotationMatrix(D3DXQUATERNION*, const D3DXMATRIX*);
D3DXQUATERNION* WINAPI D3DXQuaternionRotationAxis(D3DXQUATERNION*, const D3DXVECTOR3*, FLOAT);
void WINAPI D3DXQuaternionToAxisAngle(const D3DXQUATERNION*, D3DXVECTOR3*, FLOAT*);

HRESULT WINAPI D3DXCreateTextureFromFileInMemoryEx(LPDIRECT3DDEVICE9, LPCVOID, UINT, UINT, UINT,
                                                   UINT, DWORD, D3DFORMAT, D3DPOOL, DWORD, DWORD,
                                                   D3DCOLOR, D3DXIMAGE_INFO*, PALETTEENTRY*,
                                                   LPDIRECT3DTEXTURE9*);
HRESULT WINAPI D3DXCreateTextureFromFileExA(LPDIRECT3DDEVICE9, LPCSTR, UINT, UINT, UINT, DWORD,
                                            D3DFORMAT, D3DPOOL, DWORD, DWORD, D3DCOLOR,
                                            D3DXIMAGE_INFO*, PALETTEENTRY*, LPDIRECT3DTEXTURE9*);
HRESULT WINAPI D3DXCreateTextureFromFileExW(LPDIRECT3DDEVICE9, LPCWSTR, UINT, UINT, UINT, DWORD,
                                            D3DFORMAT, D3DPOOL, DWORD, DWORD, D3DCOLOR,
                                            D3DXIMAGE_INFO*, PALETTEENTRY*, LPDIRECT3DTEXTURE9*);
HRESULT WINAPI D3DXCreateTexture(LPDIRECT3DDEVICE9, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL,
                                 LPDIRECT3DTEXTURE9*);
HRESULT WINAPI D3DXCreateEffectFromResourceA(LPDIRECT3DDEVICE9, HMODULE, LPCSTR,
                                             const D3DXMACRO*, ID3DXInclude*, DWORD,
                                             ID3DXEffectPool*, ID3DXEffect**, ID3DXBuffer**);
HRESULT WINAPI D3DXLoadMeshFromXInMemory(LPCVOID, DWORD, DWORD, LPDIRECT3DDEVICE9, ID3DXBuffer**,
                                         ID3DXBuffer**, ID3DXBuffer**, DWORD*, ID3DXMesh**);
HRESULT WINAPI D3DXLoadMeshFromXW(LPCWSTR, DWORD, LPDIRECT3DDEVICE9, ID3DXBuffer**, ID3DXBuffer**,
                                  ID3DXBuffer**, DWORD*, ID3DXMesh**);
HRESULT WINAPI D3DXComputeNormals(ID3DXMesh*, const DWORD*);
HRESULT WINAPI D3DXSaveSurfaceToFileW(LPCWSTR, int /*D3DXIMAGE_FILEFORMAT*/, LPDIRECT3DSURFACE9,
                                      const void* /*PALETTEENTRY*/, const RECT*);

// ===========================================================================
// CPU デバイス: D3D9 デバイスの代わりに、頂点・インデックスを普通のメモリに持つ
// ===========================================================================
// コアは読み込み時に CreateVertexBuffer / CreateIndexBuffer で入れ物を作り、
// 毎フレーム Lock して CPU スキニングの結果を書き込む。ここではその入れ物を
// ただのバイト列にする。新しい描画層（SDL_GPU）は CpuBuffer::Data() を読んで
// GPU に送ればよい。
// テクスチャは作らない（E_FAIL）。画像は描画層が自分で読む。
// ===========================================================================
#pragma once
#include <d3d9.h>

#include <cstdint>
#include <vector>

namespace mdssim {

// 入れ物の中身を読むための共通の窓口（描画層が使う）。
struct CpuBuffer {
    virtual ~CpuBuffer() = default;
    virtual const std::uint8_t* Data() const = 0;
    virtual std::size_t Size() const = 0;
    // Unlock のたびに 1 増える。描画層が「書き換わったか」を見るため。
    virtual std::uint32_t Revision() const = 0;
};

template <class Interface, class Descriptor>
class CpuBufferImpl final : public Interface, public CpuBuffer {
    std::vector<std::uint8_t> bytes_;
    Descriptor descriptor_{};
    ULONG references_ = 1;
    std::uint32_t revision_ = 0;

public:
    explicit CpuBufferImpl(const Descriptor& descriptor)
        : bytes_(descriptor.Size), descriptor_(descriptor) {}
    ULONG STDMETHODCALLTYPE AddRef() override { return ++references_; }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG left = --references_;
        if (left == 0)
            delete this;
        return left;
    }
    D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override { return descriptor_.Type; }
    HRESULT STDMETHODCALLTYPE Lock(UINT offset, UINT size, void** data, DWORD) override {
        if (data == nullptr || offset > bytes_.size() || size > bytes_.size() - offset)
            return D3DERR_INVALIDCALL;
        *data = bytes_.data() + offset;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Unlock() override {
        ++revision_;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetDesc(Descriptor* descriptor) override {
        if (descriptor == nullptr)
            return D3DERR_INVALIDCALL;
        *descriptor = descriptor_;
        return S_OK;
    }
    const std::uint8_t* Data() const override { return bytes_.data(); }
    std::size_t Size() const override { return bytes_.size(); }
    std::uint32_t Revision() const override { return revision_; }
};
using CpuVertexBuffer = CpuBufferImpl<IDirect3DVertexBuffer9, D3DVERTEXBUFFER_DESC>;
using CpuIndexBuffer = CpuBufferImpl<IDirect3DIndexBuffer9, D3DINDEXBUFFER_DESC>;

class CpuDevice final : public IDirect3DDevice9 {
    ULONG references_ = 1;

public:
    D3DMATRIX projection{};
    D3DLIGHT9 light{};

    ULONG STDMETHODCALLTYPE AddRef() override { return ++references_; }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG left = --references_;
        if (left == 0)
            delete this;
        return left;
    }
    HRESULT STDMETHODCALLTYPE CreateTexture(UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL,
                                            IDirect3DTexture9** texture, HANDLE*) override {
        if (texture)
            *texture = nullptr;
        return E_FAIL;
    }
    HRESULT STDMETHODCALLTYPE CreateVertexBuffer(UINT length, DWORD usage, DWORD fvf, D3DPOOL pool,
                                                 IDirect3DVertexBuffer9** buffer,
                                                 HANDLE*) override {
        D3DVERTEXBUFFER_DESC d{};
        d.Format = D3DFMT_VERTEXDATA;
        d.Type = D3DRTYPE_VERTEXBUFFER;
        d.Usage = usage;
        d.Pool = pool;
        d.Size = length;
        d.FVF = fvf;
        *buffer = new CpuVertexBuffer(d);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE CreateIndexBuffer(UINT length, DWORD usage, D3DFORMAT format,
                                                D3DPOOL pool, IDirect3DIndexBuffer9** buffer,
                                                HANDLE*) override {
        D3DINDEXBUFFER_DESC d{};
        d.Format = format;
        d.Type = D3DRTYPE_INDEXBUFFER;
        d.Usage = usage;
        d.Pool = pool;
        d.Size = length;
        *buffer = new CpuIndexBuffer(d);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetTransform(D3DTRANSFORMSTATETYPE state,
                                           const D3DMATRIX* matrix) override {
        if (state == D3DTS_PROJECTION && matrix)
            projection = *matrix;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetTransform(D3DTRANSFORMSTATETYPE, D3DMATRIX* matrix) override {
        if (matrix)
            *matrix = projection;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetLight(DWORD, const D3DLIGHT9* value) override {
        if (value)
            light = *value;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE LightEnable(DWORD, BOOL) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE SetViewport(const D3DVIEWPORT9*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE SetRenderState(D3DRENDERSTATETYPE, DWORD) override { return S_OK; }
};

} // namespace mdssim

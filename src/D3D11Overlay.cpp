// Realistic Radio
// Copyright (c) 2026 ScufyKing
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
#include "D3D11Overlay.h"
#include <cmath>
#include "Logger.h"
#include <d3d11_1.h>
#include <psapi.h>
#include "MinHook.h"
#include <dxgi1_2.h>
#include <d3dcommon.h>
#include <map>
#include <algorithm>

namespace {
typedef HRESULT(STDMETHODCALLTYPE* PresentFn)(IDXGISwapChain*, UINT, UINT);
typedef HRESULT(STDMETHODCALLTYPE* Present1Fn)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);
typedef HRESULT(WINAPI* D3DCompileFn)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);

void** g_vtable = nullptr;
PresentFn g_origPresent = nullptr;
Present1Fn g_origPresent1 = nullptr;
bool g_hasPresent1 = false;
std::atomic<bool> g_enabled{false};
std::atomic<float> g_alpha{0.f};
std::atomic<int> g_anchor{1};
std::atomic<float> g_offX{0.f}, g_offY{0.07f};
std::atomic<long long> g_d3d11Frames{0}, g_otherFrames{0};
std::atomic<long long> g_imageFrames{0};
std::atomic<long long> g_screenFrames{0};   // 1.8.0: times the radio's screen picture (layer 0) was drawn into the game's screen   // frames in which the overlay picture (pop-up / menu / phone) was drawn
std::atomic<int> g_screenH{0};
std::vector<char> g_vsCode, g_psCode;

std::mutex g_imgMtx;
std::shared_ptr<const OverlayImage> g_img;
std::atomic<unsigned> g_imgVersion{0};
thread_local bool t_inHook = false;
// Code hooks (MinHook) as a fallback for graphics tools that call Windows' Present / OMSetRenderTargets directly instead of
// through the function tables (e.g. Snowymoon: the table hook then never sees a frame). t_chain*: this call already went
// through a table hook, so the code hook further down does not handle it a second time.
thread_local bool t_chainPresent = false, t_chainRt = false;
std::atomic<bool> g_detours{false};
std::atomic<bool> g_presentBehind{false};   // 1.8.0: Present of another plugin in the slot: code hook on Windows' Present behind it
std::atomic<ULONGLONG> g_installAt{0};
bool g_toolDetected = false;

// --- screen (render target) layer
typedef void(STDMETHODCALLTYPE* OMSetRTFn)(ID3D11DeviceContext*, UINT, ID3D11RenderTargetView* const*, ID3D11DepthStencilView*);
typedef void(STDMETHODCALLTYPE* OMSetRTUAVFn)(ID3D11DeviceContext*, UINT, ID3D11RenderTargetView* const*, ID3D11DepthStencilView*,
                                              UINT, UINT, ID3D11UnorderedAccessView* const*, const UINT*);
// one entry per context vtable we patched (the runtime may use more than one context class)
struct VtHook { void** vt; OMSetRTFn rt; OMSetRTUAVFn rtuav; bool raw; };   // raw: rt / rtuav are Direct3D's own functions
VtHook g_vts[8]; std::atomic<int> g_nVts{0};
// 1.8.1: the Direct3D table last seen on the game's context. Another tool may put a method table of its own over it (TM Real
// Walk in the cab, Shift + R) and forward each call through Direct3D's table - which holds the radio's hook: that call
// goes on to this table's original function.
std::atomic<int> g_baseVt{0};
thread_local int t_rtDepth = 0;
thread_local unsigned t_rtUsed = 0;   // 1.8.3: the tables whose original this thread is inside right now (bit = index)
inline int FindVt(ID3D11DeviceContext* c) {
    void** vt = *(void***)c; int n = g_nVts.load();
    for (int i = 0; i < n; ++i) if (g_vts[i].vt == vt) return i;
    return n ? g_baseVt.load() : -1;
}
// The table entry to chain to. 1.8.3: called again from inside our own chain (a tool in front of us forwards through a
// table that holds this hook again) the same original would close a circle without end (stack overflow): then the
// oldest entry not used in this chain yet, Direct3D's own functions first.
inline int ChainVt(ID3D11DeviceContext* c) {
    int i = FindVt(c);
    if (i < 0 || !(t_rtUsed & (1u << i))) return i;
    const int n = g_nVts.load();
    for (int k = 0; k < n; ++k) if (!(t_rtUsed & (1u << k)) && g_vts[k].raw) return k;
    for (int k = 0; k < n; ++k) if (!(t_rtUsed & (1u << k))) return k;
    return 0;   // every one already used: Direct3D's first table (nothing better is left)
}
bool g_wantScreenHook = false;
std::atomic<bool> g_screenHooked{false};
void* g_foreignVt[8] = {}; int g_nForeign = 0;   // context tables of other tools, left alone (checked once each)
std::atomic<float> g_screenDim{0.f};   // 0 = full brightness (the cab screen dims at night like a real display)
// Screen layers: 0 = Realistic Radio, 1 = Trucker Chat (separate plugin, PluginApi.cpp). Each has its own picture, target size and area;
// both are drawn into a matching render target in this order.
constexpr int kLayers = 2;
std::atomic<float> g_scrAlpha[kLayers];
std::atomic<int> g_scrW[kLayers], g_scrH[kLayers], g_scrFmt[kLayers];
// several textures of the screen's size can be rendered per frame (e.g. navigation and instrument display): which one
// to draw into, in the order the game renders them each frame (0 = all of them)
std::atomic<int> g_scrTargetIdx{1}, g_lastFrameTargets[kLayers];
ID3D11Resource* g_frameTargets[kLayers][8] = {}; int g_nFrameTargets[kLayers] = {};   // render thread only, identity only (no reference)
std::atomic<float> g_areaX[kLayers], g_areaY[kLayers], g_areaW[kLayers], g_areaH[kLayers];
std::atomic<bool> g_flipY[kLayers], g_flipX[kLayers];
// back-buffer picture of the chat (layer 1), drawn below the radio overlay / menu
std::mutex g_img2Mtx;
std::shared_ptr<const OverlayImage> g_img2;
std::atomic<unsigned> g_img2Version{0};
std::atomic<float> g_alpha2{0.f};
std::atomic<int> g_anchor2{1};
std::atomic<float> g_offX2{0.f}, g_offY2{0.07f};
std::atomic<bool> g_collect{false};
std::atomic<long long> g_rtCalls{0};
std::mutex g_scrImgMtx[kLayers];
std::shared_ptr<const OverlayImage> g_scrImg[kLayers];
std::atomic<unsigned> g_scrImgVersion[kLayers];
std::mutex g_statMtx;
struct StatEntry { int w, h, fmt; long long binds; };
std::map<long long, StatEntry> g_stats;
std::atomic<int> g_bbW{0};
// mouse cursor of the settings menu (drawn as its own small quad, position updated by the input thread)
std::mutex g_curImgMtx;
std::shared_ptr<const OverlayImage> g_curImg;
std::atomic<unsigned> g_curImgVersion{0};
std::atomic<bool> g_cursorOn{false};
std::atomic<float> g_cursorX{0}, g_cursorY{0};
std::atomic<float> g_imgX{0}, g_imgY{0}, g_imgW{0}, g_imgH{0};   // where the overlay image was drawn last (back-buffer pixels)
// auto-detection of the visible screen area (beta): one copy of the game's own picture in the screen target
std::atomic<int> g_capState{0};       // 0 idle, 1 requested, 2 done, 3 failed: multisampled, 4 failed: format, 5 failed: empty
std::atomic<float> g_capRect[4];
// render-thread only
ID3D11RenderTargetView* g_curRtv = nullptr;
int g_curW = 0, g_curH = 0;
int g_curMask = 0;   // layers that draw into g_curRtv

// Render resources (only touched on the game's render thread, or after the hook is removed)
struct Res {
    ID3D11Device* dev = nullptr;   // not AddRef'd, identity only
    ID3D11VertexShader* vs = nullptr; ID3D11PixelShader* ps = nullptr; ID3D11Buffer* cb = nullptr;
    ID3D11SamplerState* samp = nullptr; ID3D11BlendState* blend = nullptr; ID3D11RasterizerState* rast = nullptr;
    ID3DDeviceContextState* state = nullptr;
    ID3D11Texture2D* tex = nullptr; ID3D11ShaderResourceView* srv = nullptr; unsigned texVersion = 0; int texW = 0, texH = 0, texScreenH = 1080;
    ID3D11Texture2D* stex[kLayers] = {}; ID3D11ShaderResourceView* ssrv[kLayers] = {}; unsigned stexVersion[kLayers] = {};
    ID3D11Texture2D* tex2 = nullptr; ID3D11ShaderResourceView* srv2 = nullptr; unsigned tex2Version = 0; int tex2W = 0, tex2H = 0, tex2ScreenH = 1080;
    ID3D11Texture2D* ctex = nullptr; ID3D11ShaderResourceView* csrv = nullptr; unsigned ctexVersion = 0; int cW = 0, cH = 0;
    bool failed = false;
    template <class T> static void R(T*& p) { if (p) { p->Release(); p = nullptr; } }
    void ReleaseAll() {
        R(vs); R(ps); R(cb); R(samp); R(blend); R(rast); R(state); R(tex); R(srv); R(ctex); R(csrv); R(tex2); R(srv2);
        for (int l = 0; l < kLayers; ++l) { R(stex[l]); R(ssrv[l]); stexVersion[l] = 0; }
        dev = nullptr; texVersion = 0; ctexVersion = 0; tex2Version = 0; failed = false;
    }
} g_res;

const char* kShader = R"(
cbuffer CB : register(b0) { float4 rect; float4 alpha; };
Texture2D tex : register(t0); SamplerState smp : register(s0);
struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VO vs_main(uint id : SV_VertexID) {
    VO o; float2 uv = float2(id & 1, id >> 1);
    o.pos = float4(lerp(rect.x, rect.z, uv.x), lerp(rect.y, rect.w, uv.y), 0, 1); o.uv = uv; return o; }
float4 ps_main(VO i) : SV_Target { float4 c = tex.Sample(smp, i.uv) * alpha.x; c.rgb *= 1 - alpha.y; return c; }   // alpha.y: dimming of the cab screen
)";

bool CompileShaders() {
    if (!g_vsCode.empty()) return true;
    HMODULE m = LoadLibraryW(L"d3dcompiler_47.dll");   // part of Windows 10/11
    if (!m) { Log::Write("Overlay: d3dcompiler_47.dll not found"); return false; }
    auto compile = (D3DCompileFn)GetProcAddress(m, "D3DCompile");
    if (!compile) return false;
    auto one = [&](const char* entry, const char* target, std::vector<char>& out) {
        ID3DBlob* code = nullptr; ID3DBlob* err = nullptr;
        HRESULT hr = compile(kShader, strlen(kShader), "overlay", nullptr, nullptr, entry, target, 0, 0, &code, &err);
        if (FAILED(hr)) { Log::Write("Overlay shader error: %s", err ? (const char*)err->GetBufferPointer() : "?"); if (err) err->Release(); return false; }
        out.assign((char*)code->GetBufferPointer(), (char*)code->GetBufferPointer() + code->GetBufferSize());
        code->Release(); if (err) err->Release(); return true;
    };
    return one("vs_main", "vs_4_0", g_vsCode) && one("ps_main", "ps_4_0", g_psCode);
}

bool EnsureResources(ID3D11Device* dev) {
    if (g_res.dev == dev && !g_res.failed && g_res.vs) return true;
    if (g_res.dev == dev && g_res.failed) return false;
    g_res.ReleaseAll(); g_res.dev = dev;
    bool ok = SUCCEEDED(dev->CreateVertexShader(g_vsCode.data(), g_vsCode.size(), nullptr, &g_res.vs));
    ok = ok && SUCCEEDED(dev->CreatePixelShader(g_psCode.data(), g_psCode.size(), nullptr, &g_res.ps));
    D3D11_BUFFER_DESC bd{}; bd.ByteWidth = 32; bd.Usage = D3D11_USAGE_DYNAMIC; bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER; bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ok = ok && SUCCEEDED(dev->CreateBuffer(&bd, nullptr, &g_res.cb));
    D3D11_SAMPLER_DESC sd{}; sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP; sd.MaxLOD = D3D11_FLOAT32_MAX;
    ok = ok && SUCCEEDED(dev->CreateSamplerState(&sd, &g_res.samp));
    D3D11_BLEND_DESC bl{}; auto& rt = bl.RenderTarget[0];
    rt.BlendEnable = TRUE; rt.SrcBlend = D3D11_BLEND_ONE; rt.DestBlend = D3D11_BLEND_INV_SRC_ALPHA; rt.BlendOp = D3D11_BLEND_OP_ADD;
    rt.SrcBlendAlpha = D3D11_BLEND_ONE; rt.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA; rt.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ok = ok && SUCCEEDED(dev->CreateBlendState(&bl, &g_res.blend));
    D3D11_RASTERIZER_DESC rd{}; rd.FillMode = D3D11_FILL_SOLID; rd.CullMode = D3D11_CULL_NONE; rd.DepthClipEnable = TRUE;
    ok = ok && SUCCEEDED(dev->CreateRasterizerState(&rd, &g_res.rast));
    if (!ok) { Log::Write("Overlay: could not create D3D11 resources"); g_res.ReleaseAll(); g_res.dev = dev; g_res.failed = true; return false; }
    Log::Write("Overlay: D3D11 renderer ready (feature level 0x%x)", (unsigned)dev->GetFeatureLevel());
    return true;
}

bool EnsureTexture(ID3D11Device* dev) {
    unsigned v = g_imgVersion.load();
    if (g_res.srv && g_res.texVersion == v) return true;
    std::shared_ptr<const OverlayImage> img;
    { std::unique_lock<std::mutex> l(g_imgMtx, std::try_to_lock); if (!l.owns_lock()) return g_res.srv != nullptr; img = g_img; }
    Res::R(g_res.srv); Res::R(g_res.tex);
    g_res.texVersion = v;
    if (!img || img->width <= 0) return false;
    std::vector<uint32_t> rgba(img->pixels.size());   // BGRA -> RGBA (R8G8B8A8 is mandatory for every D3D11 GPU)
    for (size_t i = 0; i < rgba.size(); ++i) { uint32_t p = img->pixels[i]; rgba[i] = (p & 0xFF00FF00u) | ((p >> 16) & 0xFFu) | ((p & 0xFFu) << 16); }
    D3D11_TEXTURE2D_DESC td{}; td.Width = img->width; td.Height = img->height; td.MipLevels = 1; td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM; td.SampleDesc.Count = 1; td.Usage = D3D11_USAGE_IMMUTABLE; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA init{rgba.data(), (UINT)img->width * 4, 0};
    if (FAILED(dev->CreateTexture2D(&td, &init, &g_res.tex)) || FAILED(dev->CreateShaderResourceView(g_res.tex, nullptr, &g_res.srv))) {
        Res::R(g_res.tex); Res::R(g_res.srv); return false;
    }
    g_res.texW = img->width; g_res.texH = img->height; g_res.texScreenH = img->renderedForScreenHeight;
    return true;
}

// Draws one textured quad into rtv. The game's pipeline state is saved and restored by hand (like Dear ImGui's
// DX11 backend). SwapDeviceContextState is NOT used: it can switch the context's vtable and silently remove hooks.
struct StateBackup {
    UINT nVp = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE, nSc = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    D3D11_VIEWPORT vp[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]; D3D11_RECT sc[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    ID3D11RasterizerState* rs = nullptr; ID3D11BlendState* bs = nullptr; FLOAT bf[4]; UINT mask = 0;
    ID3D11DepthStencilState* dss = nullptr; UINT stencilRef = 0;
    ID3D11RenderTargetView* rtv[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {}; ID3D11DepthStencilView* dsv = nullptr;
    ID3D11ShaderResourceView* psSrv = nullptr; ID3D11SamplerState* psSmp = nullptr;
    ID3D11PixelShader* ps = nullptr; ID3D11VertexShader* vs = nullptr; ID3D11GeometryShader* gs = nullptr;
    ID3D11HullShader* hs = nullptr; ID3D11DomainShader* ds = nullptr;
    ID3D11ClassInstance* psI[256]; ID3D11ClassInstance* vsI[256]; ID3D11ClassInstance* gsI[256]; ID3D11ClassInstance* hsI[256]; ID3D11ClassInstance* dsI[256];
    UINT psN = 256, vsN = 256, gsN = 256, hsN = 256, dsN = 256;
    D3D11_PRIMITIVE_TOPOLOGY topo; ID3D11InputLayout* il = nullptr;
    ID3D11Buffer* vsCb = nullptr; ID3D11Buffer* psCb = nullptr;
    ID3D11Buffer* vb = nullptr; UINT vbStride = 0, vbOffset = 0; ID3D11Buffer* ib = nullptr; DXGI_FORMAT ibFmt; UINT ibOffset = 0;
    void Save(ID3D11DeviceContext* c) {
        c->RSGetViewports(&nVp, vp); c->RSGetScissorRects(&nSc, sc); c->RSGetState(&rs);
        c->OMGetBlendState(&bs, bf, &mask); c->OMGetDepthStencilState(&dss, &stencilRef);
        c->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtv, &dsv);
        c->PSGetShaderResources(0, 1, &psSrv); c->PSGetSamplers(0, 1, &psSmp);
        c->PSGetShader(&ps, psI, &psN); c->VSGetShader(&vs, vsI, &vsN); c->GSGetShader(&gs, gsI, &gsN);
        c->HSGetShader(&hs, hsI, &hsN); c->DSGetShader(&ds, dsI, &dsN);
        c->VSGetConstantBuffers(0, 1, &vsCb); c->PSGetConstantBuffers(0, 1, &psCb);
        c->IAGetPrimitiveTopology(&topo); c->IAGetIndexBuffer(&ib, &ibFmt, &ibOffset);
        c->IAGetVertexBuffers(0, 1, &vb, &vbStride, &vbOffset); c->IAGetInputLayout(&il);
    }
    void Restore(ID3D11DeviceContext* c) {
        c->RSSetScissorRects(nSc, sc); c->RSSetViewports(nVp, vp); c->RSSetState(rs); if (rs) rs->Release();
        c->OMSetBlendState(bs, bf, mask); if (bs) bs->Release();
        c->OMSetDepthStencilState(dss, stencilRef); if (dss) dss->Release();
        c->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtv, dsv);
        for (auto*& r : rtv) if (r) r->Release(); if (dsv) dsv->Release();
        c->PSSetShaderResources(0, 1, &psSrv); if (psSrv) psSrv->Release();
        c->PSSetSamplers(0, 1, &psSmp); if (psSmp) psSmp->Release();
        c->PSSetShader(ps, psI, psN); if (ps) ps->Release(); for (UINT i = 0; i < psN; ++i) if (psI[i]) psI[i]->Release();
        c->VSSetShader(vs, vsI, vsN); if (vs) vs->Release(); for (UINT i = 0; i < vsN; ++i) if (vsI[i]) vsI[i]->Release();
        c->GSSetShader(gs, gsI, gsN); if (gs) gs->Release(); for (UINT i = 0; i < gsN; ++i) if (gsI[i]) gsI[i]->Release();
        c->HSSetShader(hs, hsI, hsN); if (hs) hs->Release(); for (UINT i = 0; i < hsN; ++i) if (hsI[i]) hsI[i]->Release();
        c->DSSetShader(ds, dsI, dsN); if (ds) ds->Release(); for (UINT i = 0; i < dsN; ++i) if (dsI[i]) dsI[i]->Release();
        c->VSSetConstantBuffers(0, 1, &vsCb); if (vsCb) vsCb->Release();
        c->PSSetConstantBuffers(0, 1, &psCb); if (psCb) psCb->Release();
        c->IASetPrimitiveTopology(topo);
        c->IASetIndexBuffer(ib, ibFmt, ibOffset); if (ib) ib->Release();
        c->IASetVertexBuffers(0, 1, &vb, &vbStride, &vbOffset); if (vb) vb->Release();
        c->IASetInputLayout(il); if (il) il->Release();
    }
};

void DrawQuad(ID3D11DeviceContext* c, ID3D11RenderTargetView* rtv, float vpW, float vpH, ID3D11ShaderResourceView* srv, const float cbdata[8]) {
    StateBackup* b = new StateBackup();   // ~10 KB, keep it off the game's stack
    b->Save(c);
    D3D11_MAPPED_SUBRESOURCE m;
    if (SUCCEEDED(c->Map(g_res.cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { memcpy(m.pData, cbdata, 8 * sizeof(float)); c->Unmap(g_res.cb, 0); }
    D3D11_VIEWPORT vp{0, 0, vpW, vpH, 0, 1};
    c->OMSetRenderTargets(1, &rtv, nullptr);
    float bf[4] = {0, 0, 0, 0};
    c->OMSetBlendState(g_res.blend, bf, 0xFFFFFFFF);
    c->OMSetDepthStencilState(nullptr, 0);
    c->RSSetViewports(1, &vp); c->RSSetState(g_res.rast);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    c->IASetInputLayout(nullptr);
    c->IASetIndexBuffer(nullptr, DXGI_FORMAT_R16_UINT, 0);
    ID3D11Buffer* noVb = nullptr; UINT zero = 0; c->IASetVertexBuffers(0, 1, &noVb, &zero, &zero);
    c->VSSetShader(g_res.vs, nullptr, 0); c->VSSetConstantBuffers(0, 1, &g_res.cb);
    c->PSSetShader(g_res.ps, nullptr, 0); c->PSSetConstantBuffers(0, 1, &g_res.cb);
    c->GSSetShader(nullptr, nullptr, 0); c->HSSetShader(nullptr, nullptr, 0); c->DSSetShader(nullptr, nullptr, 0);
    c->PSSetShaderResources(0, 1, &srv); c->PSSetSamplers(0, 1, &g_res.samp);
    c->Draw(4, 0);
    b->Restore(c);
    delete b;
}

bool MakeTexture(ID3D11Device* dev, const OverlayImage& img, ID3D11Texture2D*& tex, ID3D11ShaderResourceView*& srv) {
    std::vector<uint32_t> rgba(img.pixels.size());
    for (size_t i = 0; i < rgba.size(); ++i) { uint32_t p = img.pixels[i]; rgba[i] = (p & 0xFF00FF00u) | ((p >> 16) & 0xFFu) | ((p & 0xFFu) << 16); }
    D3D11_TEXTURE2D_DESC td{}; td.Width = img.width; td.Height = img.height; td.MipLevels = 1; td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM; td.SampleDesc.Count = 1; td.Usage = D3D11_USAGE_IMMUTABLE; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA init{rgba.data(), (UINT)img.width * 4, 0};
    if (FAILED(dev->CreateTexture2D(&td, &init, &tex)) || FAILED(dev->CreateShaderResourceView(tex, nullptr, &srv))) { Res::R(tex); Res::R(srv); return false; }
    return true;
}

bool EnsureScreenTexture(ID3D11Device* dev, int L) {
    unsigned v = g_scrImgVersion[L].load();
    if (g_res.ssrv[L] && g_res.stexVersion[L] == v) return true;
    std::shared_ptr<const OverlayImage> img;
    { std::unique_lock<std::mutex> l(g_scrImgMtx[L], std::try_to_lock); if (!l.owns_lock()) return g_res.ssrv[L] != nullptr; img = g_scrImg[L]; }
    Res::R(g_res.ssrv[L]); Res::R(g_res.stex[L]);
    g_res.stexVersion[L] = v;
    if (!img || img->width <= 0) return false;
    return MakeTexture(dev, *img, g_res.stex[L], g_res.ssrv[L]);
}

bool EnsureTexture2(ID3D11Device* dev) {   // chat picture on the back buffer
    unsigned v = g_img2Version.load();
    if (g_res.srv2 && g_res.tex2Version == v) return true;
    std::shared_ptr<const OverlayImage> img;
    { std::unique_lock<std::mutex> l(g_img2Mtx, std::try_to_lock); if (!l.owns_lock()) return g_res.srv2 != nullptr; img = g_img2; }
    Res::R(g_res.srv2); Res::R(g_res.tex2);
    g_res.tex2Version = v;
    if (!img || img->width <= 0) return false;
    g_res.tex2W = img->width; g_res.tex2H = img->height; g_res.tex2ScreenH = img->renderedForScreenHeight;
    return MakeTexture(dev, *img, g_res.tex2, g_res.srv2);
}

bool EnsureCursorTexture(ID3D11Device* dev) {
    unsigned v = g_curImgVersion.load();
    if (g_res.csrv && g_res.ctexVersion == v) return true;
    std::shared_ptr<const OverlayImage> img;
    { std::unique_lock<std::mutex> l(g_curImgMtx, std::try_to_lock); if (!l.owns_lock()) return g_res.csrv != nullptr; img = g_curImg; }
    Res::R(g_res.csrv); Res::R(g_res.ctex);
    g_res.ctexVersion = v;
    if (!img || img->width <= 0) return false;
    g_res.cW = img->width; g_res.cH = img->height;
    return MakeTexture(dev, *img, g_res.ctex, g_res.csrv);
}

// Copies the target the game has just finished (before our own picture is drawn on it) and finds the part the game
// actually drew into: rows and columns that differ from the background colour (the most common corner colour).
void CaptureTarget(ID3D11DeviceContext* ctx, ID3D11RenderTargetView* rtv) {
    if (g_capState.load() != 1) return;
    ID3D11Resource* res = nullptr; rtv->GetResource(&res);
    ID3D11Texture2D* tex = nullptr;
    if (!res || FAILED(res->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&tex)) || !tex) { if (res) res->Release(); return; }
    D3D11_TEXTURE2D_DESC d; tex->GetDesc(&d);
    static const int k4[] = {24, 25, 26, 27, 28, 29, 87, 88, 90, 91, 92, 93};
    bool fourBytes = std::find(std::begin(k4), std::end(k4), (int)d.Format) != std::end(k4);
    int state = 0;
    if (d.SampleDesc.Count > 1) state = 3;
    else if (!fourBytes) state = 4;
    else {
        D3D11_TEXTURE2D_DESC sd = d; sd.Usage = D3D11_USAGE_STAGING; sd.BindFlags = 0; sd.CPUAccessFlags = D3D11_CPU_ACCESS_READ; sd.MiscFlags = 0;
        ID3D11Device* dev = nullptr; ctx->GetDevice(&dev);
        ID3D11Texture2D* st = nullptr;
        if (dev && SUCCEEDED(dev->CreateTexture2D(&sd, nullptr, &st)) && st) {
            ctx->CopyResource(st, tex);
            D3D11_MAPPED_SUBRESOURCE m;
            if (SUCCEEDED(ctx->Map(st, 0, D3D11_MAP_READ, 0, &m))) {
                const int W = d.Width, H = d.Height;
                auto px = [&](int x, int y) { return ((const uint32_t*)((const uint8_t*)m.pData + (size_t)y * m.RowPitch))[x]; };
                uint32_t corners[4] = {px(0, 0), px(W - 1, 0), px(0, H - 1), px(W - 1, H - 1)};
                uint32_t bg = corners[0]; int best = 0;
                for (uint32_t c : corners) { int n = 0; for (uint32_t o : corners) n += o == c; if (n > best) { best = n; bg = c; } }
                auto differs = [&](uint32_t p) {
                    int s = 0; for (int k = 0; k < 32; k += 8) s += std::abs((int)((p >> k) & 255) - (int)((bg >> k) & 255));
                    return s > 40;
                };
                std::vector<int> rows(H, 0), cols(W, 0);
                for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (differs(px(x, y))) { ++rows[y]; ++cols[x]; }
                int minR = std::max(2, W / 100), minC = std::max(2, H / 100);
                int y0 = 0, y1 = H - 1, x0 = 0, x1 = W - 1;
                while (y0 < H && rows[y0] < minR) ++y0;
                while (y1 > y0 && rows[y1] < minR) --y1;
                while (x0 < W && cols[x0] < minC) ++x0;
                while (x1 > x0 && cols[x1] < minC) --x1;
                ctx->Unmap(st, 0);
                if (y0 >= H || x0 >= W || (x1 - x0) < W / 10 || (y1 - y0) < H / 10) state = 5;
                else {
                    g_capRect[0] = (float)x0 / W; g_capRect[1] = (float)y0 / H;
                    g_capRect[2] = (float)(x1 + 1 - x0) / W; g_capRect[3] = (float)(y1 + 1 - y0) / H;
                    state = 2;
                }
                Log::Write("Screen detect: target %dx%d fmt %d, background 0x%08x, content x %d..%d y %d..%d", W, H, (int)d.Format, bg, x0, x1, y0, y1);
            }
            st->Release();
        }
        if (dev) dev->Release();
        if (!state) state = 4;
    }
    tex->Release(); res->Release();
    g_capState = state;
}

// Draws the screen image into the given render target (one the game has just finished rendering into)
void DrawIntoTarget(ID3D11DeviceContext* ctx, int L, ID3D11RenderTargetView* rtv, int w, int h) {
    float alpha = g_scrAlpha[L].load();
    if (alpha <= 0.003f || !rtv) return;
    ID3D11Device* dev = nullptr; ctx->GetDevice(&dev);
    if (!dev) return;
    if (EnsureResources(dev) && EnsureScreenTexture(dev, L) && g_res.ssrv[L]) {
        float ax = g_areaX[L], ay = g_areaY[L], aw = g_areaW[L], ah = g_areaH[L];
        float x0 = ax * 2 - 1, x1 = (ax + aw) * 2 - 1, yTop = 1 - ay * 2, yBot = 1 - (ay + ah) * 2;
        if (g_flipY[L]) std::swap(yTop, yBot);
        if (g_flipX[L]) std::swap(x0, x1);
        float cbdata[8] = {x0, yTop, x1, yBot, alpha, std::clamp(g_screenDim.load(), 0.f, 0.9f), 0, 0};
        DrawQuad(ctx, rtv, (float)w, (float)h, g_res.ssrv[L], cbdata);
        if (L == 0) ++g_screenFrames;
    }
    dev->Release();
}

// Called for every render-target change of the immediate context (hot path: keep cheap when inactive)
void OnRenderTargetChange(ID3D11DeviceContext* ctx, UINT num, ID3D11RenderTargetView* const* views) {
    ++g_rtCalls;
    bool drawL[kLayers];
    bool drawing = false;
    for (int l = 0; l < kLayers; ++l) { drawL[l] = g_scrAlpha[l].load() > 0.003f && g_scrW[l].load() > 0; drawing = drawing || drawL[l]; }
    bool collect = g_collect.load();
    bool capture = g_capState.load() == 1 && g_scrW[0].load() > 0;
    if (!drawing && !collect && !capture && !g_curRtv) return;
    ID3D11RenderTargetView* next = (num > 0 && views) ? views[0] : nullptr;
    if (next == g_curRtv) return;
    if (g_curRtv) {
        if ((g_curMask & 1) && capture) CaptureTarget(ctx, g_curRtv);   // the game's own picture, before ours
        for (int l = 0; l < kLayers; ++l)
            if ((g_curMask & (1 << l)) && drawL[l]) DrawIntoTarget(ctx, l, g_curRtv, g_curW, g_curH);   // the game is done with it
        g_curRtv->Release(); g_curRtv = nullptr; g_curMask = 0;
    }
    if (!next || (!drawing && !collect && !capture)) return;
    ID3D11Resource* res = nullptr; next->GetResource(&res);
    ID3D11Texture2D* tex = nullptr;
    if (res && SUCCEEDED(res->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&tex)) && tex) {
        D3D11_TEXTURE2D_DESC d; tex->GetDesc(&d);
        // skip the back buffer and full-scene buffers (render scaling can make them larger than the back buffer)
        long long bbArea = (long long)g_bbW.load() * g_screenH.load();
        long long limit = std::max(bbArea * 9 / 10, 2600000LL);   // never drop 2048x1024-class textures (screen atlases)
        bool sceneSized = bbArea > 0 && (long long)d.Width * d.Height >= limit;
        bool backBufferSized = (int)d.Width == g_bbW.load() && (int)d.Height == g_screenH.load();   // the game image itself
        if (bbArea > 0 && !sceneSized && !backBufferSized && d.Width >= 64 && d.Height >= 64) {
            if (collect) {
                long long key = ((long long)d.Width << 32) | ((long long)d.Height << 12) | (long long)d.Format;
                std::lock_guard<std::mutex> l(g_statMtx);
                auto& e = g_stats[key]; e.w = d.Width; e.h = d.Height; e.fmt = d.Format; ++e.binds;
            }
            int mask = 0;
            for (int l = 0; l < kLayers; ++l) {
                int fmt = g_scrFmt[l].load();
                if (!(drawL[l] || (l == 0 && capture)) || (int)d.Width != g_scrW[l].load() || (int)d.Height != g_scrH[l].load() || (fmt != 0 && fmt != (int)d.Format)) continue;
                int pos = 0;
                while (pos < g_nFrameTargets[l] && g_frameTargets[l][pos] != res) ++pos;
                if (pos == g_nFrameTargets[l] && g_nFrameTargets[l] < 8) g_frameTargets[l][g_nFrameTargets[l]++] = res;
                int want = g_scrTargetIdx.load();
                if (want <= 0 || pos + 1 == want) mask |= 1 << l;
            }
            if (mask) { g_curRtv = next; g_curRtv->AddRef(); g_curW = d.Width; g_curH = d.Height; g_curMask = mask; }
        }
        tex->Release();
    }
    if (res) res->Release();
}

void STDMETHODCALLTYPE HookOMSetRT(ID3D11DeviceContext* ctx, UINT num, ID3D11RenderTargetView* const* views, ID3D11DepthStencilView* dsv) {
    if (!t_inHook && !t_chainRt && ctx->GetType() == D3D11_DEVICE_CONTEXT_IMMEDIATE) { t_inHook = true; OnRenderTargetChange(ctx, num, views); t_inHook = false; }
    bool was = t_chainRt; t_chainRt = true;
    const int idx = ChainVt(ctx); const VtHook* h = &g_vts[idx < 0 ? 0 : idx];
    const unsigned used = t_rtUsed; t_rtUsed |= 1u << (idx < 0 ? 0 : idx); ++t_rtDepth;
    h->rt(ctx, num, views, dsv);
    --t_rtDepth; t_rtUsed = used;
    t_chainRt = was;
}
void STDMETHODCALLTYPE HookOMSetRTUAV(ID3D11DeviceContext* ctx, UINT num, ID3D11RenderTargetView* const* views, ID3D11DepthStencilView* dsv,
                                      UINT uavStart, UINT numUav, ID3D11UnorderedAccessView* const* uavs, const UINT* counts) {
    if (num != D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL && !t_inHook && !t_chainRt && ctx->GetType() == D3D11_DEVICE_CONTEXT_IMMEDIATE) {
        t_inHook = true; OnRenderTargetChange(ctx, num, views); t_inHook = false;
    }
    bool was = t_chainRt; t_chainRt = true;
    const int idx = ChainVt(ctx); const VtHook* h = &g_vts[idx < 0 ? 0 : idx];
    const unsigned used = t_rtUsed; t_rtUsed |= 1u << (idx < 0 ? 0 : idx); ++t_rtDepth;
    h->rtuav(ctx, num, views, dsv, uavStart, numUav, uavs, counts);
    --t_rtDepth; t_rtUsed = used;
    t_chainRt = was;
}
// code hooks on the render-target functions of the game's immediate context (fallback, see g_detours)
OMSetRTFn g_trampRt = nullptr;
OMSetRTUAVFn g_trampRtUav = nullptr;
void* g_detRtTarget = nullptr;
void STDMETHODCALLTYPE DetOMSetRT(ID3D11DeviceContext* ctx, UINT num, ID3D11RenderTargetView* const* views, ID3D11DepthStencilView* dsv) {
    if (!t_inHook && !t_chainRt && ctx->GetType() == D3D11_DEVICE_CONTEXT_IMMEDIATE) { t_inHook = true; OnRenderTargetChange(ctx, num, views); t_inHook = false; }
    g_trampRt(ctx, num, views, dsv);
}
void STDMETHODCALLTYPE DetOMSetRTUAV(ID3D11DeviceContext* ctx, UINT num, ID3D11RenderTargetView* const* views, ID3D11DepthStencilView* dsv,
                                     UINT uavStart, UINT numUav, ID3D11UnorderedAccessView* const* uavs, const UINT* counts) {
    if (num != D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL && !t_inHook && !t_chainRt && ctx->GetType() == D3D11_DEVICE_CONTEXT_IMMEDIATE) {
        t_inHook = true; OnRenderTargetChange(ctx, num, views); t_inHook = false;
    }
    g_trampRtUav(ctx, num, views, dsv, uavStart, numUav, uavs, counts);
}
// one code hook (MinHook); false if the function cannot be hooked
template <class F> bool Detour(void* target, void* det, F& tramp, const char* what) {
    MH_STATUS st = MH_CreateHook(target, det, (LPVOID*)&tramp);
    if (st == MH_OK) st = MH_EnableHook(target);
    if (st != MH_OK) { Log::Write("Overlay: code hook on %s failed (%s)", what, MH_StatusToString(st)); tramp = nullptr; return false; }
    return true;
}

DXGI_FORMAT RtvFormat(DXGI_FORMAT f) {
    switch (f) {
    case DXGI_FORMAT_R8G8B8A8_TYPELESS: return DXGI_FORMAT_R8G8B8A8_UNORM;
    case DXGI_FORMAT_B8G8R8A8_TYPELESS: return DXGI_FORMAT_B8G8R8A8_UNORM;
    case DXGI_FORMAT_R10G10B10A2_TYPELESS: return DXGI_FORMAT_R10G10B10A2_UNORM;
    case DXGI_FORMAT_R16G16B16A16_TYPELESS: return DXGI_FORMAT_R16G16B16A16_FLOAT;
    default: return f;
    }
}

bool PatchSlot(void** vt, int idx, void* fn, void** orig);
// Hooks the immediate context the game really uses. Its vtable can differ from a self-created device
// (e.g. single-threaded vs. multithreaded devices use different context classes), so take it from the game.
// --- graphics proxies (ReShade, Snowymoon and other post-processing tools) -----------------------------------------
// Such tools put their own d3d11.dll / dxgi.dll next to the game and hand the game WRAPPED device / swap chain
// objects. A dummy swap chain created through those DLLs is a wrapper too, so its Present slot runs BEFORE the tool's
// post-processing (TAA, sharpening, upscaling, motion blur): the overlay and the settings menu would be smeared,
// flicker or vanish. So the real swap chain of Windows' own dxgi.dll is hooked: the tool calls it last, after its effects.
std::wstring SystemDll(const wchar_t* name) {
    wchar_t dir[MAX_PATH] = {0};
    UINT n = GetSystemDirectoryW(dir, MAX_PATH);
    return std::wstring(dir, n) + L"\\" + name;
}
std::wstring ModulePathOf(const void* addr) {
    HMODULE m = nullptr; wchar_t p[MAX_PATH] = {0};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)addr, &m) || !m) return L"?";
    GetModuleFileNameW(m, p, MAX_PATH);
    return p;
}
bool IsD3d11Path(const std::wstring& path) {   // a d3d11.dll (Windows', DXVK's ...)
    size_t slash = path.find_last_of(L"\\/");
    std::wstring base = slash == std::wstring::npos ? path : path.substr(slash + 1);
    return _wcsicmp(base.c_str(), L"d3d11.dll") == 0;
}
bool InModule(const void* addr, HMODULE mod) {
    HMODULE m = nullptr;
    return mod && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)addr, &m) && m == mod;
}
std::string Narrow(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0'); WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}
// Logs graphics DLLs that do not come from Windows (post-processing tools)
void LogGraphicsProxies() {
    std::wstring sys = SystemDll(L"");
    {   // every DLL loaded from the game's folder (bin\\win_x64, not the plugins): graphics tools, loaders, ...
        wchar_t exe[MAX_PATH] = {0}; GetModuleFileNameW(nullptr, exe, MAX_PATH);
        std::wstring dir = exe; dir = dir.substr(0, dir.find_last_of(L"\\/") + 1);
        std::wstring ld = dir; for (auto& c : ld) c = towlower(c);
        HMODULE mods[1024]; DWORD need = 0;
        if (EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &need)) {
            std::string list;
            for (DWORD k = 0; k < std::min<DWORD>(need / sizeof(HMODULE), 1024); ++k) {
                wchar_t p[MAX_PATH] = {0}; GetModuleFileNameW(mods[k], p, MAX_PATH);
                std::wstring lp = p; for (auto& c : lp) c = towlower(c);
                if (lp.rfind(ld, 0) != 0 || lp.find(L"\\plugins\\") != std::wstring::npos || lp.find(L".exe") != std::wstring::npos) continue;
                list += (list.empty() ? "" : ", ") + Narrow(lp.substr(ld.size()));
            }
            Log::Write("Overlay: DLLs from the game folder: %s", list.empty() ? "none" : list.c_str());
        }
    }
    for (const wchar_t* n : {L"d3d11.dll", L"dxgi.dll", L"dinput8.dll", L"d3d9.dll", L"d3d12.dll", L"opengl32.dll"}) {
        HMODULE m = GetModuleHandleW(n);
        if (!m) continue;
        wchar_t p[MAX_PATH] = {0}; GetModuleFileNameW(m, p, MAX_PATH);
        std::wstring path = p, lp = path, ls = sys;
        for (auto& c : lp) c = towlower(c);
        for (auto& c : ls) c = towlower(c);
        if (lp.rfind(ls, 0) != 0) g_toolDetected = true;
        if (lp.rfind(ls, 0) != 0) Log::Write("Overlay: graphics tool detected - %s is loaded from %s (e.g. ReShade / Snowymoon); drawing after its post-processing",
                                             Narrow(n).c_str(), Narrow(path).c_str());
    }
}
// Swap chain vtable of Windows' own dxgi.dll (nullptr if that is not possible)
void** RealSwapChainVtable(HWND hwnd, bool& hasPresent1) {
    HMODULE d3d = LoadLibraryW(SystemDll(L"d3d11.dll").c_str());
    HMODULE dxgi = LoadLibraryW(SystemDll(L"dxgi.dll").c_str());
    if (!d3d || !dxgi) return nullptr;
    auto createDevice = (PFN_D3D11_CREATE_DEVICE)(void*)GetProcAddress(d3d, "D3D11CreateDevice");
    typedef HRESULT(WINAPI* CreateFactory1Fn)(REFIID, void**);
    auto createFactory = (CreateFactory1Fn)(void*)GetProcAddress(dxgi, "CreateDXGIFactory1");
    if (!createDevice || !createFactory) return nullptr;
    void** vt = nullptr;
    ID3D11Device* dev = nullptr; ID3D11DeviceContext* ctx = nullptr; IDXGIFactory1* f = nullptr; IDXGISwapChain* sc = nullptr;
    HRESULT hr = E_FAIL;
    for (D3D_DRIVER_TYPE t : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP}) {
        hr = createDevice(nullptr, t, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &dev, nullptr, &ctx);
        if (SUCCEEDED(hr)) break;
    }
    if (SUCCEEDED(hr) && SUCCEEDED(createFactory(__uuidof(IDXGIFactory1), (void**)&f)) && f) {
        DXGI_SWAP_CHAIN_DESC sd{}; sd.BufferCount = 1; sd.BufferDesc.Width = 64; sd.BufferDesc.Height = 64;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = hwnd; sd.SampleDesc.Count = 1; sd.Windowed = TRUE; sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
        if (SUCCEEDED(f->CreateSwapChain(dev, &sd, &sc)) && sc) {
            void** v = *(void***)sc;
            // Windows' own swap chain: its code lies in system32\dxgi.dll (a hook of another tool may sit in the slot already)
            if (InModule(v[2], dxgi) || InModule(v[8], dxgi)) {
                vt = v;
                IDXGISwapChain1* sc1 = nullptr;
                hasPresent1 = SUCCEEDED(sc->QueryInterface(__uuidof(IDXGISwapChain1), (void**)&sc1));
                if (sc1) sc1->Release();
                if (!InModule(v[8], dxgi)) Log::Write("Overlay: Present is already hooked by %s (chaining to it)", Narrow(ModulePathOf(v[8])).c_str());
            }
        }
    }
    if (sc) sc->Release(); if (f) f->Release(); if (ctx) ctx->Release(); if (dev) dev->Release();
    return vt;   // the DLLs stay loaded (the game uses them anyway)
}

// 1.8.0: the function a slot of dxgi.dll's swap chain vtable had before any tool changed it - read from the DLL file
// itself (mapped as an image, not run). nullptr if the file does not match the loaded DLL.
void* OriginalDxgiSlot(void** vt, int idx) {
    HMODULE dxgi = GetModuleHandleW(SystemDll(L"dxgi.dll").c_str());
    if (!dxgi || !InModule(&vt[idx], dxgi)) return nullptr;
    auto ntOf = [](uintptr_t b) -> const IMAGE_NT_HEADERS64* {
        auto dos = (const IMAGE_DOS_HEADER*)b;
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) return nullptr;
        auto nt = (const IMAGE_NT_HEADERS64*)(b + dos->e_lfanew);
        return nt->Signature == IMAGE_NT_SIGNATURE && nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC ? nt : nullptr;
    };
    const uintptr_t base = (uintptr_t)dxgi;
    const IMAGE_NT_HEADERS64* live = ntOf(base);
    HMODULE file = LoadLibraryExW(SystemDll(L"dxgi.dll").c_str(), nullptr, LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if (!live || !file) { if (file) FreeLibrary(file); return nullptr; }
    const uintptr_t fbase = (uintptr_t)file & ~(uintptr_t)3;
    const IMAGE_NT_HEADERS64* disk = ntOf(fbase);
    void* fn = nullptr;
    const uintptr_t size = live->OptionalHeader.SizeOfImage;
    // the pointer in the mapped file: not relocated (preferred base), or already relocated by Windows (to the loaded
    // DLL's base or to the mapping's own address)
    auto fromFile = [&](int i) -> uintptr_t {
        const uintptr_t rva = (uintptr_t)&vt[i] - base;
        if (rva + sizeof(void*) > size) return 0;
        const uintptr_t v = (uintptr_t)*(const uint64_t*)(fbase + rva);
        const uintptr_t pref = (uintptr_t)disk->OptionalHeader.ImageBase;
        if (v >= base && v < base + size) return v;
        if (v >= fbase && v < fbase + size) return base + (v - fbase);
        if (v >= pref && v < pref + size) return base + (v - pref);
        return 0;
    };
    if (disk && disk->FileHeader.TimeDateStamp == live->FileHeader.TimeDateStamp && disk->OptionalHeader.SizeOfImage == size) {
        // the way of reading must give the right value for a slot nobody hooks (GetBuffer, AddRef)
        bool checked = false;
        for (int i : {9, 1}) if (i != idx && InModule(vt[i], dxgi)) { checked = fromFile(i) == (uintptr_t)vt[i]; break; }
        uintptr_t real = checked ? fromFile(idx) : 0;
        if (real && InModule((void*)real, dxgi)) fn = (void*)real;
    }
    FreeLibrary(file);
    return fn;
}


// 1.9.1: the hook is set, but is it still there and does the game go through it? Seen with some players: "screen hook on,
// 0 render-target changes" for the whole session. Two ways out, both checked at the end of a frame:
//  1. our entry in the table was overwritten with Direct3D's own function (table restored): put it in again
//  2. nothing arrives for many frames although the entry is there (a tool or the runtime calls Direct3D's functions
//     without the table): code hook on these functions themselves
std::atomic<bool> g_refix{false};   // "Fix Radio Overlay": do not wait
void CheckScreenHook(void** cvt) {
    static long long lastCalls = 0; static int quiet = 0, restored = 0; static bool gaveUp = false;
    const bool now = g_refix.exchange(false);
    int cur = -1; const int n = g_nVts.load();
    for (int i = 0; i < n; ++i) if (g_vts[i].vt == cvt) cur = i;
    if (cur >= 0 && restored < 50 && (cvt[33] != (void*)&HookOMSetRT || cvt[34] != (void*)&HookOMSetRTUAV)) {
        bool again = false;   // only over Direct3D's own function; another tool in the slot has ours behind it
        if (cvt[33] != (void*)&HookOMSetRT && IsD3d11Path(ModulePathOf(cvt[33]))) { OMSetRTFn was = nullptr; if (PatchSlot(cvt, 33, (void*)&HookOMSetRT, (void**)&was)) { g_vts[cur].rt = was; again = true; } }
        if (cvt[34] != (void*)&HookOMSetRTUAV && IsD3d11Path(ModulePathOf(cvt[34]))) { OMSetRTUAVFn was = nullptr; if (PatchSlot(cvt, 34, (void*)&HookOMSetRTUAV, (void**)&was)) { g_vts[cur].rtuav = was; again = true; } }
        if (again && (++restored <= 3 || restored == 50)) Log::Write("Screen: the hook in the render context's table was gone (table restored) - set again (%d)", restored);
    }
    const long long calls = g_rtCalls.load();
    if (calls != lastCalls) { lastCalls = calls; quiet = 0; return; }
    if (n == 0 || gaveUp || (++quiet < 300 && !(now && quiet >= 10))) return;
    quiet = 0;
    int raw = -1;
    for (int i = 0; i < n; ++i) if (IsD3d11Path(ModulePathOf((void*)g_vts[i].rt)) && IsD3d11Path(ModulePathOf((void*)g_vts[i].rtuav))) { raw = i; if (i == cur) break; }
    Log::Write("Screen: no render-target change reaches the hook (table %s, OMSetRenderTargets there: %s, code hook %s)", cur >= 0 ? "known" : "not hooked",
               cvt[33] == (void*)&HookOMSetRT ? "the radio's" : Narrow(ModulePathOf(cvt[33])).c_str(), g_detRtTarget ? "already on" : "off");
    {   // which plugins are there - to find the one that causes it
        std::string list; HMODULE mods[1024]; DWORD need = 0;
        if (EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &need))
            for (DWORD k = 0; k < std::min<DWORD>(need / sizeof(HMODULE), 1024); ++k) {
                wchar_t p[MAX_PATH] = {0}; GetModuleFileNameW(mods[k], p, MAX_PATH); std::wstring lp = p; for (auto& ch : lp) ch = towlower(ch);
                if (lp.find(L"\\plugins\\") != std::wstring::npos || lp.find(L"overlay") != std::wstring::npos || lp.find(L"hook") != std::wstring::npos) list += (list.empty() ? "" : ", ") + Narrow(lp.substr(lp.find_last_of(L'\\') + 1));
            }
        Log::Write("Screen: plugins and overlays loaded: %s", list.empty() ? "none" : list.c_str());
    }
    gaveUp = true;
    if (g_detRtTarget || raw < 0) return;
    MH_STATUS st = MH_Initialize();
    if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) { Log::Write("Screen: code hooks not available (%s)", MH_StatusToString(st)); return; }
    void *rt = (void*)g_vts[raw].rt, *uav = (void*)g_vts[raw].rtuav;
    g_detRtTarget = rt;
    const bool a = Detour(rt, (void*)&DetOMSetRT, g_trampRt, "OMSetRenderTargets");
    const bool b = a && Detour(uav, (void*)&DetOMSetRTUAV, g_trampRtUav, "OMSetRenderTargetsAndUnorderedAccessViews");
    if (a) Log::Write("Screen: code hooks on the render-target functions are on%s", b ? "" : " (first one only)");
}

void HookGameContext(IDXGISwapChain* sc) {
    if (!g_wantScreenHook) return;
    ID3D11Device* d = nullptr;
    if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&d)) || !d) return;
    ID3D11DeviceContext* c = nullptr; d->GetImmediateContext(&c);
    if (c) {
        void** cvt = *(void***)c;
        bool known = false;
        for (int i = 0; i < g_nVts.load(); ++i) if (g_vts[i].vt == cvt) { known = true; g_baseVt = i; }
        // 1.8.1: Direct3D's own tables (in a d3d11.dll), and tables of other tools only where our two slots still hold
        // Direct3D's functions. A tool's own function there (TM Real Walk puts its own table over Direct3D's in the cab)
        // forwards through Direct3D's table and our hook in it: hooking that, too, made the two call each other without
        // end - the game crashed (stack overflow).
        bool foreign = false;
        for (int i = 0; i < g_nForeign && !known; ++i) if (g_foreignVt[i] == cvt) foreign = true;
        bool outside = false;        // a table outside d3d11.dll, but with Direct3D's own functions in our two slots
        bool firstForeign = false;   // 1.8.4: a tool's table, and no table of Direct3D hooked yet
        if (!known && !foreign) {
            auto isD3d11 = IsD3d11Path;
            std::wstring mod = ModulePathOf(cvt);
            outside = !isD3d11(mod);   // 1.8.3: not "the same module as the first table" - both in memory of their own matched
            // 1.8.1: such a table is hooked only when OMSetRenderTargets in it is still Direct3D's own function (then
            // our hook goes straight on to Direct3D). A function of another tool there (one that forwards through
            // Direct3D's table and our hook in it) is left alone - hooking it made the two call each other without end.
            // 1.8.4: but only while a table of Direct3D is hooked already - the tool forwards to it. Is a tool's table
            // the first one the radio sees (Snowymoon / ReShade as dxgi.dll puts its own over the context before the
            // game's first picture), nothing else ever gets the calls: hook it (the guard in ChainVt ends any circle).
            firstForeign = outside && !(isD3d11(ModulePathOf(cvt[33])) && isD3d11(ModulePathOf(cvt[34]))) && g_nVts.load() == 0;
            foreign = outside && !(isD3d11(ModulePathOf(cvt[33])) && isD3d11(ModulePathOf(cvt[34]))) && !firstForeign;
            if (foreign) {
                if (g_nForeign < 8) g_foreignVt[g_nForeign++] = cvt;
                Log::Write("Screen: the game's render context uses a method table of another tool now (%s, its OMSetRenderTargets in %s, "
                           "e.g. TM Real Walk in the cab) - left to it: it forwards to Direct3D's table and the radio's hook there",
                           mod == L"?" ? "in its own memory" : Narrow(mod).c_str(), Narrow(ModulePathOf(cvt[33])).c_str());
            }
        }
        if (!known && !foreign && cvt[33] != (void*)&HookOMSetRT && g_nVts.load() < 8) {   // new context class: hook it (checked every frame)
            VtHook h{cvt, nullptr, nullptr, false};
            if (PatchSlot(cvt, 33, (void*)&HookOMSetRT, (void**)&h.rt) && PatchSlot(cvt, 34, (void*)&HookOMSetRTUAV, (void**)&h.rtuav)) {
                const int idx = g_nVts.load();
                h.raw = IsD3d11Path(ModulePathOf((void*)h.rt)) && IsD3d11Path(ModulePathOf((void*)h.rtuav));
                g_vts[idx] = h; ++g_nVts; g_baseVt = idx; g_screenHooked = true;
                Log::Write("Screen: hooked the game's render context #%d (device flags 0x%x)%s", g_nVts.load(), d->GetCreationFlags(),
                           firstForeign ? (" - the method table of another tool (" + Narrow(ModulePathOf((void*)h.rt)) + ", e.g. Snowymoon / ReShade) is the first one: hooked, guarded against circles").c_str()
                           : outside ? " - its method table lies outside d3d11.dll (e.g. TM Real Walk's own), but OMSetRenderTargets in it is Direct3D's" : "");
                if (g_detours && !g_presentBehind && !g_detRtTarget && h.rt && h.rtuav) {   // the graphics tool may call these directly, too
                    g_detRtTarget = (void*)h.rt;
                    if (Detour((void*)h.rt, (void*)&DetOMSetRT, g_trampRt, "OMSetRenderTargets") &&
                        Detour((void*)h.rtuav, (void*)&DetOMSetRTUAV, g_trampRtUav, "OMSetRenderTargetsAndUnorderedAccessViews"))
                        Log::Write("Screen: code hooks on the render-target functions are on");
                }
            }
        }
        CheckScreenHook(cvt);
        c->Release();
    }
    d->Release();
}

void Diagnose(IDXGISwapChain* sc) {   // log once what presents the game's picture, and a status after 20 s
    static bool first = true;
    static ULONGLONG statusAt = 0;
    ULONGLONG now = GetTickCount64();
    if (first) {
        first = false; statusAt = now + 20000;
        ID3D11Device* d = nullptr;
        bool d3d11 = SUCCEEDED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&d)) && d;
        if (d) d->Release();
        DXGI_SWAP_CHAIN_DESC sd{};
        sc->GetDesc(&sd);
        Log::Write("Overlay: first frame - swap chain implemented in %s, %s, %ux%u format %d, swap effect %d, %u buffer(s)",
                   Narrow(ModulePathOf((*(void***)sc)[2])).c_str(),
                   d3d11 ? "Direct3D 11 device" : "NOT a Direct3D 11 device (overlay and screen cannot be drawn)",
                   sd.BufferDesc.Width, sd.BufferDesc.Height, (int)sd.BufferDesc.Format, (int)sd.SwapEffect, sd.BufferCount);
    } else if (statusAt && now >= statusAt) {
        statusAt = 0;
        Log::Write("Overlay: status after 20 s - %lld D3D11 frames, %lld other frames, screen hook %s, %lld render-target changes seen",
                   g_d3d11Frames.load(), g_otherFrames.load(), g_screenHooked ? "on" : "off", g_rtCalls.load());
    }
}

void Draw(IDXGISwapChain* sc) {
    Diagnose(sc);
    HookGameContext(sc);
    for (int l = 0; l < kLayers; ++l)   // end of frame
        if (g_nFrameTargets[l] > 0) { g_lastFrameTargets[l] = g_nFrameTargets[l]; g_nFrameTargets[l] = 0; }
    if (g_curRtv) {   // a matching screen target was still bound at the end of the frame
        ID3D11Device* d = nullptr;
        if (SUCCEEDED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&d)) && d) {
            ID3D11DeviceContext* c = nullptr; d->GetImmediateContext(&c);
            if (c) {
                if (g_curMask & 1) CaptureTarget(c, g_curRtv);
                for (int l = 0; l < kLayers; ++l) if ((g_curMask & (1 << l)) && g_scrAlpha[l].load() > 0.003f) DrawIntoTarget(c, l, g_curRtv, g_curW, g_curH);
                c->Release();
            }
            d->Release();
        }
        g_curRtv->Release(); g_curRtv = nullptr; g_curMask = 0;
    }
    if (!g_enabled) return;
    ID3D11Device* dev = nullptr;
    if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&dev)) || !dev) { ++g_otherFrames; return; }
    ++g_d3d11Frames;
    ID3D11Texture2D* bb = nullptr;
    if (FAILED(sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb)) || !bb) { dev->Release(); return; }
    D3D11_TEXTURE2D_DESC bd; bb->GetDesc(&bd);
    if (bd.Height >= 200) { g_screenH = (int)bd.Height; g_bbW = (int)bd.Width; }
    float alpha2 = g_alpha2.load();   // Trucker Chat (PluginApi), below the radio overlay and the menu
    if (alpha2 > 0.003f && bd.Width >= 320 && bd.Height >= 200 && EnsureResources(dev) && EnsureTexture2(dev) && g_res.srv2) {
        D3D11_RENDER_TARGET_VIEW_DESC rvd{}; rvd.Format = RtvFormat(bd.Format);
        rvd.ViewDimension = bd.SampleDesc.Count > 1 ? D3D11_RTV_DIMENSION_TEXTURE2DMS : D3D11_RTV_DIMENSION_TEXTURE2D;
        ID3D11RenderTargetView* rtv = nullptr;
        ID3D11DeviceContext* ctx = nullptr; dev->GetImmediateContext(&ctx);
        if (ctx && SUCCEEDED(dev->CreateRenderTargetView(bb, &rvd, &rtv))) {
            float k = (float)bd.Height / (float)std::max(1, g_res.tex2ScreenH);
            float w = g_res.tex2W * k, h = g_res.tex2H * k;
            float sw = (float)bd.Width, sh = (float)bd.Height, ox = g_offX2 * sh, oy = g_offY2 * sh;
            int a = g_anchor2; float x, y;
            x = (a % 3 == 0) ? ox : (a % 3 == 1) ? (sw - w) / 2 + ox : sw - w - ox;
            y = (a < 3) ? oy : sh - h - oy;
            x = std::floor(x); y = std::floor(y);
            float cbdata[8] = {x / sw * 2 - 1, 1 - y / sh * 2, (x + w) / sw * 2 - 1, 1 - (y + h) / sh * 2, alpha2, 0, 0, 0};
            DrawQuad(ctx, rtv, sw, sh, g_res.srv2, cbdata);
        }
        if (rtv) rtv->Release();
        if (ctx) ctx->Release();
    }
    float alpha = g_alpha.load();
    if (alpha > 0.003f && bd.Width >= 320 && bd.Height >= 200 && EnsureResources(dev) && EnsureTexture(dev) && g_res.srv) {
        D3D11_RENDER_TARGET_VIEW_DESC rvd{}; rvd.Format = RtvFormat(bd.Format);
        rvd.ViewDimension = bd.SampleDesc.Count > 1 ? D3D11_RTV_DIMENSION_TEXTURE2DMS : D3D11_RTV_DIMENSION_TEXTURE2D;
        ID3D11RenderTargetView* rtv = nullptr;
        ID3D11DeviceContext* ctx = nullptr; dev->GetImmediateContext(&ctx);
        if (ctx && SUCCEEDED(dev->CreateRenderTargetView(bb, &rvd, &rtv))) {
            float k = (float)bd.Height / (float)std::max(1, g_res.texScreenH);
            float w = g_res.texW * k, h = g_res.texH * k;
            float sw = (float)bd.Width, sh = (float)bd.Height, ox = g_offX * sh, oy = g_offY * sh;
            int a = g_anchor; float x, y;
            x = (a % 3 == 0) ? ox : (a % 3 == 1) ? (sw - w) / 2 + ox : sw - w - ox;
            y = (a < 3) ? oy : sh - h - oy;
            x = std::floor(x); y = std::floor(y);
            g_imgX = x; g_imgY = y; g_imgW = w; g_imgH = h;
            float cbdata[8] = {x / sw * 2 - 1, 1 - y / sh * 2, (x + w) / sw * 2 - 1, 1 - (y + h) / sh * 2, alpha, 0, 0, 0};
            DrawQuad(ctx, rtv, sw, sh, g_res.srv, cbdata);
            ++g_imageFrames;
            if (g_cursorOn && EnsureCursorTexture(dev) && g_res.csrv) {   // menu cursor on top
                float cx = std::floor(g_cursorX.load()), cy = std::floor(g_cursorY.load()), cw = (float)g_res.cW, ch = (float)g_res.cH;
                float cc[8] = {cx / sw * 2 - 1, 1 - cy / sh * 2, (cx + cw) / sw * 2 - 1, 1 - (cy + ch) / sh * 2, 1.f, 0, 0, 0};
                DrawQuad(ctx, rtv, sw, sh, g_res.csrv, cc);
            }
        }
        if (rtv) rtv->Release();
        if (ctx) ctx->Release();
    }
    bb->Release(); dev->Release();
}

HRESULT STDMETHODCALLTYPE HookPresent(IDXGISwapChain* sc, UINT sync, UINT flags) {
    if (!t_inHook && !t_chainPresent && !(flags & DXGI_PRESENT_TEST)) { t_inHook = true; Draw(sc); t_inHook = false; }
    bool was = t_chainPresent; t_chainPresent = true;
    HRESULT r = g_origPresent(sc, sync, flags);
    t_chainPresent = was;
    return r;
}
HRESULT STDMETHODCALLTYPE HookPresent1(IDXGISwapChain1* sc, UINT sync, UINT flags, const DXGI_PRESENT_PARAMETERS* p) {
    if (!t_inHook && !t_chainPresent && !(flags & DXGI_PRESENT_TEST)) { t_inHook = true; Draw(sc); t_inHook = false; }
    bool was = t_chainPresent; t_chainPresent = true;
    HRESULT r = g_origPresent1(sc, sync, flags, p);
    t_chainPresent = was;
    return r;
}
// --- code hooks (fallback, see g_detours) ---
PresentFn g_trampPresent = nullptr;
Present1Fn g_trampPresent1 = nullptr;
HRESULT STDMETHODCALLTYPE DetPresent(IDXGISwapChain* sc, UINT sync, UINT flags) {
    if (!t_inHook && !t_chainPresent && !(flags & DXGI_PRESENT_TEST)) { t_inHook = true; Draw(sc); t_inHook = false; }
    return g_trampPresent(sc, sync, flags);
}
HRESULT STDMETHODCALLTYPE DetPresent1(IDXGISwapChain1* sc, UINT sync, UINT flags, const DXGI_PRESENT_PARAMETERS* p) {
    if (!t_inHook && !t_chainPresent && !(flags & DXGI_PRESENT_TEST)) { t_inHook = true; Draw(sc); t_inHook = false; }
    return g_trampPresent1(sc, sync, flags, p);
}

bool PatchSlot(void** vt, int idx, void* fn, void** orig) {
    DWORD old;
    if (!VirtualProtect(&vt[idx], sizeof(void*), PAGE_EXECUTE_READWRITE, &old)) return false;
    if (orig) *orig = vt[idx];
    InterlockedExchangePointer(&vt[idx], fn);
    VirtualProtect(&vt[idx], sizeof(void*), old, &old);
    FlushInstructionCache(GetCurrentProcess(), &vt[idx], sizeof(void*));
    return true;
}
} // namespace

namespace D3D11Overlay {
bool Install() {
    static std::mutex installMtx;   // radio and chat thread (combined DLL) may call this at the same time
    std::lock_guard<std::mutex> lock(installMtx);
    if (g_vtable) { g_enabled = true; return true; }
    if (!CompileShaders()) return false;
    WNDCLASSEXW wc{sizeof(wc)}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"RealisticRadioDummyD3D";
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPED, 0, 0, 64, 64, nullptr, nullptr, wc.hInstance, nullptr);
    DXGI_SWAP_CHAIN_DESC sd{}; sd.BufferCount = 1; sd.BufferDesc.Width = 64; sd.BufferDesc.Height = 64;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd; sd.SampleDesc.Count = 1; sd.Windowed = TRUE; sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    IDXGISwapChain* sc = nullptr; ID3D11Device* dev = nullptr; ID3D11DeviceContext* ctx = nullptr;
    HRESULT hr = E_FAIL;
    LogGraphicsProxies();
    bool real1 = false;
    void** realVt = RealSwapChainVtable(hwnd, real1);   // Windows' own swap chain: after any post-processing tool
    if (!realVt) {   // fallback: through whatever d3d11.dll the game uses
        Log::Write("Overlay: Windows' own swap chain not available - using the default way");
        for (D3D_DRIVER_TYPE t : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP}) {
            hr = D3D11CreateDeviceAndSwapChain(nullptr, t, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, &ctx);
            if (SUCCEEDED(hr)) break;
        }
    }
    bool ok = false;
    if (realVt || (SUCCEEDED(hr) && sc)) {
        void** vt = realVt ? realVt : *(void***)sc;
        if (realVt) g_hasPresent1 = real1;
        else {
            IDXGISwapChain1* sc1 = nullptr;
            g_hasPresent1 = SUCCEEDED(sc->QueryInterface(__uuidof(IDXGISwapChain1), (void**)&sc1));
            if (sc1) sc1->Release();
        }
        HMODULE dxgiMod = GetModuleHandleW(SystemDll(L"dxgi.dll").c_str());
        if (vt[8] == (void*)&HookPresent) ok = true;   // already hooked (plugin re-initialised)
        else if (realVt && !InModule(vt[8], dxgiMod)) {
            // 1.8.0: another plugin (e.g. Realistic Rain Plugin) has its Present in the slot. Putting ours in front of it
            // made the two call each other when that plugin hooks again (game hangs). So the slot stays as it is, and
            // Windows' own Present behind it gets a code hook: the game calls the other plugin, that one calls Windows'
            // Present, and the radio draws there - last, without a fight over the slot.
            void* real = OriginalDxgiSlot(vt, 8);
            void* real1 = g_hasPresent1 ? OriginalDxgiSlot(vt, 22) : nullptr;
            MH_STATUS st = MH_Initialize();
            if (real && (st == MH_OK || st == MH_ERROR_ALREADY_INITIALIZED) && Detour(real, (void*)&DetPresent, g_trampPresent, "Present")) {
                if (real1) Detour(real1, (void*)&DetPresent1, g_trampPresent1, "Present1");
                g_origPresent = (PresentFn)real; g_presentBehind = true; g_detours = true; ok = true;   // no watchdog fallback needed
                Log::Write("Overlay: %s stays in the Present slot - drawing in a code hook on Windows' Present behind it%s",
                           Narrow(ModulePathOf(vt[8])).c_str(), real1 && g_trampPresent1 ? " (incl. Present1)" : "");
            } else Log::Write("Overlay: Windows' own Present not found - chaining to %s in the slot", Narrow(ModulePathOf(vt[8])).c_str());
        }
        if (!ok) {
            ok = PatchSlot(vt, 8, (void*)&HookPresent, (void**)&g_origPresent);
            if (ok && g_hasPresent1) PatchSlot(vt, 22, (void*)&HookPresent1, (void**)&g_origPresent1);
        }
        if (ok && g_wantScreenHook) Log::Write("Screen: waiting for the game's first frame to hook its render context");
        if (ok) {
            g_vtable = vt;
            // The game may call our hook until the process ends, so keep this DLL loaded for the process lifetime.
            HMODULE self; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (LPCWSTR)&HookPresent, &self);
        }
    } else Log::Write("Overlay: D3D11 dummy device failed (hr=0x%08lx)", (unsigned long)hr);
    if (ctx) ctx->Release(); if (dev) dev->Release(); if (sc) sc->Release();
    if (hwnd) DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    g_enabled = ok;
    Log::Write(ok ? "Overlay: Present hook installed%s" : "Overlay: Present hook NOT installed%s", g_hasPresent1 ? " (incl. Present1)" : "");
    if (ok) g_installAt = GetTickCount64();
    return ok;
}
void Uninstall() {
    g_enabled = false;   // module is pinned: the hook stays in place but draws nothing
    g_alpha = 0;
}
void EnableScreenHook(bool on) { if (on) g_wantScreenHook = true; }   // only switched on (the chat of the combined DLL may need it too)
void RefixScreen() {   // "Fix Radio Overlay" from the menu: let the normal per-frame logic re-examine tables (safe, one-shot)
    g_wantScreenHook = true;
    g_refix = true;      // 1.9.1: and look now whether the hook gets anything
    g_nForeign = 0;      // forget the tables we had left alone, so the next frames re-check them once
    Log::Write("Screen: Fix Radio Overlay - letting the hook re-check the render tables");
}
void SetLayerScreenImage(int L, std::shared_ptr<const OverlayImage> img) { std::lock_guard<std::mutex> l(g_scrImgMtx[L]); g_scrImg[L] = std::move(img); ++g_scrImgVersion[L]; }
void SetLayerScreenTarget(int L, int w, int h, int format) { g_scrW[L] = w; g_scrH[L] = h; g_scrFmt[L] = format; }
void SetLayerScreenAlpha(int L, float a) { g_scrAlpha[L] = a; }
void SetLayerScreenArea(int L, float x, float y, float w, float h, bool flipY, bool flipX) {
    g_areaX[L] = x; g_areaY[L] = y; g_areaW[L] = w; g_areaH[L] = h; g_flipY[L] = flipY; g_flipX[L] = flipX;
}
void SetScreenImage(std::shared_ptr<const OverlayImage> img) { SetLayerScreenImage(0, std::move(img)); }
void SetScreenTarget(int w, int h, int format) { SetLayerScreenTarget(0, w, h, format); }
void SetScreenAlpha(float a) { SetLayerScreenAlpha(0, a); }
void SetScreenTargetIndex(int i) { g_scrTargetIdx = i; }
int ScreenTargetsSeen() { return g_lastFrameTargets[0]; }
void SetScreenArea(float x, float y, float w, float h, bool flipY, bool flipX) { SetLayerScreenArea(0, x, y, w, h, flipY, flipX); }
bool RadioScreenGeometry(int& w, int& h, int& format, float& x, float& y, float& aw, float& ah, bool& flipY, bool& flipX) {
    w = g_scrW[0].load(); h = g_scrH[0].load(); format = g_scrFmt[0].load();
    x = g_areaX[0].load(); y = g_areaY[0].load(); aw = g_areaW[0].load(); ah = g_areaH[0].load();
    flipY = g_flipY[0].load(); flipX = g_flipX[0].load();
    return w > 0 && h > 0 && aw > 0.f && ah > 0.f;
}
namespace { std::atomic<bool> g_radioPinned{false}; }
void SetRadioPinned(bool pinned) { g_radioPinned = pinned; }
bool RadioCardShowing() { return !g_radioPinned.load() && g_scrAlpha[0].load() > 0.003f; }
void SetChatImage(std::shared_ptr<const OverlayImage> img) { std::lock_guard<std::mutex> l(g_img2Mtx); g_img2 = std::move(img); ++g_img2Version; }
void SetScreenDim(float d) { g_screenDim = d; }
void SetChatAlpha(float a) { g_alpha2 = a; }
void SetChatPlacement(int anchor, float offsetX, float offsetY) { g_anchor2 = anchor; g_offX2 = offsetX; g_offY2 = offsetY; }
void SetCollectTargets(bool on) { g_collect = on; }
std::vector<RenderTargetStat> TakeTargetStats() {
    std::lock_guard<std::mutex> l(g_statMtx);
    std::vector<RenderTargetStat> v;
    for (auto& [k, e] : g_stats) v.push_back({e.w, e.h, e.fmt, e.binds});
    g_stats.clear();
    return v;
}
void Watchdog() {
    // Fallback for graphics tools (e.g. Snowymoon) that call Windows' Present directly: if a tool was detected and the
    // table hook got no frame for a few seconds, hook the code of Present / Present1 itself.
    if (g_detours || !g_vtable || !g_toolDetected || !g_origPresent) return;
    if (g_d3d11Frames.load() > 0 || g_otherFrames.load() > 0) { g_toolDetected = false; return; }   // frames arrive: nothing to do
    ULONGLONG at = g_installAt.load();
    if (!at || GetTickCount64() - at < 5000) return;
    g_detours = true;
    MH_STATUS st = MH_Initialize();
    if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) { Log::Write("Overlay: code hooks not available (%s)", MH_StatusToString(st)); return; }
    bool ok = Detour((void*)g_origPresent, (void*)&DetPresent, g_trampPresent, "Present");
    if (ok && g_origPresent1) Detour((void*)g_origPresent1, (void*)&DetPresent1, g_trampPresent1, "Present1");
    Log::Write(ok ? "Overlay: no frame reached the table hook - the graphics tool calls Present directly; code hooks on Present%s are on"
                  : "Overlay: no frame reached the table hook and Present could not be hooked%s", g_origPresent1 ? "/Present1" : "");
}
bool ScreenHookActive() { return g_wantScreenHook && g_vtable != nullptr; }
long long RenderTargetCalls() { return g_rtCalls; }
void SetImage(std::shared_ptr<const OverlayImage> img) { std::lock_guard<std::mutex> l(g_imgMtx); g_img = std::move(img); ++g_imgVersion; }
void SetAlpha(float a) { g_alpha = a; }
void SetPlacement(int anchor, float ox, float oy) { g_anchor = anchor; g_offX = ox; g_offY = oy; }
long long D3D11Frames() { return g_d3d11Frames; }
long long OtherFrames() { return g_otherFrames; }
long long ImageFrames() { return g_imageFrames; }
long long ScreenFrames() { return g_screenFrames; }
int ScreenHeight() { return g_screenH; }
int ScreenWidth() { return g_bbW; }
void RequestScreenCapture() { g_capState = 1; }
int ScreenCaptureState(float rect[4]) { int s = g_capState.load(); if (s == 2) for (int i = 0; i < 4; ++i) rect[i] = g_capRect[i]; return s; }
void ResetScreenCapture() { g_capState = 0; }
void SetCursorImage(std::shared_ptr<const OverlayImage> img) { std::lock_guard<std::mutex> l(g_curImgMtx); g_curImg = std::move(img); ++g_curImgVersion; }
void SetCursorVisible(bool on) { g_cursorOn = on; }
void SetCursorPos(float x, float y) { g_cursorX = x; g_cursorY = y; }
void CursorPos(float& x, float& y) { x = g_cursorX; y = g_cursorY; }
bool ImageRect(float& x, float& y, float& w, float& h) { x = g_imgX; y = g_imgY; w = g_imgW; h = g_imgH; return w > 0; }
}

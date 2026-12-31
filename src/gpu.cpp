#include "gpu.h"
#include <cstdio>
#include <fstream>
#include <stdexcept>
void hrCheck(HRESULT h, const char* w) { if (FAILED(h)) { char b[512]; snprintf(b, 512, "Direct3D error %08X in %s", (unsigned)h, w); fprintf(stderr, "%s\n", b); throw std::runtime_error(b); } }
void Gpu::init(const std::string& rootDir, bool debug) {
  root = rootDir;
  if (debug) { ComPtr<ID3D12Debug> d; if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&d)))) d->EnableDebugLayer(); }
  HR(CreateDXGIFactory2(0, IID_PPV_ARGS(&fac)));
  ComPtr<IDXGIAdapter1> ad;
  for (UINT i = 0; fac->EnumAdapterByGpuPreference(i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(ad.ReleaseAndGetAddressOf())) == S_OK; i++) {
    DXGI_ADAPTER_DESC1 d; ad->GetDesc1(&d); if (d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;
    if (FAILED(D3D12CreateDevice(ad.Get(), D3D_FEATURE_LEVEL_12_1, IID_PPV_ARGS(dev.ReleaseAndGetAddressOf())))) continue;
    D3D12_FEATURE_DATA_D3D12_OPTIONS5 o{}; dev->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &o, sizeof o);
    if (o.RaytracingTier >= D3D12_RAYTRACING_TIER_1_1) { name = d.Description; break; }
    dev.Reset();
  }
  if (!dev) throw std::runtime_error("This program needs a graphics card with hardware ray tracing (DirectX Raytracing 1.1), for example a GeForce RTX, a Radeon RX 6000 or newer, or an Intel Arc, and an up-to-date driver. None was found.");
  { D3D12_FEATURE_DATA_SHADER_MODEL m{D3D_SHADER_MODEL_6_6}; if (FAILED(dev->CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL, &m, sizeof m)) || m.HighestShaderModel < D3D_SHADER_MODEL_6_6) throw std::runtime_error("This program needs Windows 11 and an up-to-date graphics driver (shader model 6.6 is missing)."); }
  D3D12_COMMAND_QUEUE_DESC qd{}; HR(dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&q)));
  HR(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc)));
  HR(dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc.Get(), nullptr, IID_PPV_ARGS(&cl))); cl->Close();
  HR(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence))); ev = CreateEvent(0, 0, 0, 0);
  D3D12_DESCRIPTOR_HEAP_DESC hd{D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 4096, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0};
  HR(dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&heap))); inc = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
  D3D12_ROOT_PARAMETER1 rp[2]{}; rp[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; rp[0].Descriptor.ShaderRegister = 0;
  rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; rp[1].Constants = {1, 0, 16};
  D3D12_STATIC_SAMPLER_DESC ss[3]{}; for (int i = 0; i < 3; i++) { ss[i].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR; ss[i].AddressU = i == 1 ? D3D12_TEXTURE_ADDRESS_MODE_CLAMP : D3D12_TEXTURE_ADDRESS_MODE_WRAP; ss[i].AddressV = ss[i].AddressW = i == 2 ? D3D12_TEXTURE_ADDRESS_MODE_WRAP : D3D12_TEXTURE_ADDRESS_MODE_CLAMP; ss[i].MaxLOD = 100; ss[i].ShaderRegister = i; ss[i].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL; }
  D3D12_VERSIONED_ROOT_SIGNATURE_DESC rd{D3D_ROOT_SIGNATURE_VERSION_1_1}; rd.Desc_1_1 = {2, rp, 3, ss, D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED};
  ComPtr<ID3DBlob> b, e; HRESULT h = D3D12SerializeVersionedRootSignature(&rd, &b, &e); if (FAILED(h)) { fprintf(stderr, "%s\n", e ? (char*)e->GetBufferPointer() : ""); HR(h); }
  HR(dev->CreateRootSignature(0, b->GetBufferPointer(), b->GetBufferSize(), IID_PPV_ARGS(&rs)));
  D3D12_QUERY_HEAP_DESC qhd{D3D12_QUERY_HEAP_TYPE_TIMESTAMP, 64, 0}; HR(dev->CreateQueryHeap(&qhd, IID_PPV_ARGS(&qh))); q->GetTimestampFrequency(&tsFreq);
  qrb = buffer(512, D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST);
}
void Gpu::begin() { HR(alloc->Reset()); HR(cl->Reset(alloc.Get(), nullptr)); ID3D12DescriptorHeap* h[] = {heap.Get()}; cl->SetDescriptorHeaps(1, h); cl->SetComputeRootSignature(rs.Get()); open = true; }
void Gpu::submit() {
  if (markN) cl->ResolveQueryData(qh.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0, markN, qrb.r.Get(), 0); HR(cl->Close()); open = false; ID3D12CommandList* l[] = {cl.Get()}; q->ExecuteCommandLists(1, l); HR(q->Signal(fence.Get(), ++fv));
  if (fence->GetCompletedValue() < fv) { HR(fence->SetEventOnCompletion(fv, ev)); WaitForSingleObject(ev, INFINITE); }
  HRESULT r = dev->GetDeviceRemovedReason(); if (FAILED(r)) HR(r); keep.clear(); if (markN) { UINT64* p; qrb.r->Map(0, nullptr, (void**)&p); times.clear(); for (u32 k = 1; k < markN; k++) times.push_back({marks[k].first, double(p[k] - p[k - 1]) * 1000 / tsFreq}); qrb.r->Unmap(0, nullptr); marks.clear(); markN = 0; }
}
Buf Gpu::buffer(UINT64 size, D3D12_HEAP_TYPE t, D3D12_RESOURCE_FLAGS f, D3D12_RESOURCE_STATES s) {
  Buf b; b.size = size; D3D12_HEAP_PROPERTIES hp{t}; D3D12_RESOURCE_DESC d{D3D12_RESOURCE_DIMENSION_BUFFER, 0, size, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, f};
  if (t == D3D12_HEAP_TYPE_UPLOAD) s = D3D12_RESOURCE_STATE_GENERIC_READ;
  HR(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, s, nullptr, IID_PPV_ARGS(&b.r))); return b;
}
Buf Gpu::structured(const void* data, UINT64 n, u32 stride) {
  Buf up = buffer(n * stride, D3D12_HEAP_TYPE_UPLOAD), b = buffer(n * stride, D3D12_HEAP_TYPE_DEFAULT); void* p; HR(up.r->Map(0, nullptr, &p)); memcpy(p, data, n * stride); up.r->Unmap(0, nullptr);
  bool own = !open; if (own) begin(); cl->CopyBufferRegion(b.r.Get(), 0, up.r.Get(), 0, n * stride); trans(b.r.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE); keep.push_back(up.r); if (own) submit();
  b.srv = slot(); D3D12_SHADER_RESOURCE_VIEW_DESC v{DXGI_FORMAT_UNKNOWN, D3D12_SRV_DIMENSION_BUFFER, D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING}; v.Buffer = {0, (UINT)n, stride, D3D12_BUFFER_SRV_FLAG_NONE}; dev->CreateShaderResourceView(b.r.Get(), &v, cpu(b.srv)); return b;
}
Tex Gpu::texture(u32 w, u32 h, DXGI_FORMAT f, u32 mips, const void* data, u32 texel) {
  Tex t; t.w = w; t.h = h; t.fmt = f; t.mips = mips; D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_DEFAULT};
  D3D12_RESOURCE_DESC d{D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, w, h, 1, (UINT16)mips, f, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN, data ? D3D12_RESOURCE_FLAG_NONE : D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS};
  HR(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, data ? D3D12_RESOURCE_STATE_COPY_DEST : D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr, IID_PPV_ARGS(&t.r)));
  if (data) {
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp; UINT64 total; dev->GetCopyableFootprints(&d, 0, 1, 0, &fp, nullptr, nullptr, &total); Buf up = buffer(total, D3D12_HEAP_TYPE_UPLOAD); uint8_t* p; HR(up.r->Map(0, nullptr, (void**)&p));
    for (u32 y = 0; y < h; y++) memcpy(p + y * UINT64(fp.Footprint.RowPitch), (const uint8_t*)data + y * UINT64(w) * texel, w * texel); up.r->Unmap(0, nullptr);
    D3D12_TEXTURE_COPY_LOCATION a{t.r.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX}, b{up.r.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT}; b.PlacedFootprint = fp;
    bool own = !open; if (own) begin(); cl->CopyTextureRegion(&a, 0, 0, 0, &b, nullptr); trans(t.r.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE); keep.push_back(up.r); if (own) submit();
  }
  t.srv = slot(); D3D12_SHADER_RESOURCE_VIEW_DESC v{f, D3D12_SRV_DIMENSION_TEXTURE2D, D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING}; v.Texture2D.MipLevels = mips; dev->CreateShaderResourceView(t.r.Get(), &v, cpu(t.srv));
  if (!data) for (u32 m = 0; m < mips; m++) { u32 s = slot(); D3D12_UNORDERED_ACCESS_VIEW_DESC u{f, D3D12_UAV_DIMENSION_TEXTURE2D}; u.Texture2D.MipSlice = m; dev->CreateUnorderedAccessView(t.r.Get(), nullptr, &u, cpu(s)); t.uav.push_back(s); }
  return t;
}
ComPtr<ID3D12PipelineState> Gpu::compute(const char* cso) {
  std::ifstream f(root + "/bin/" + cso, std::ios::binary); if (!f) throw std::runtime_error(std::string("missing shader ") + cso);
  std::vector<char> d((std::istreambuf_iterator<char>(f)), {}); D3D12_COMPUTE_PIPELINE_STATE_DESC p{}; p.pRootSignature = rs.Get(); p.CS = {d.data(), d.size()}; ComPtr<ID3D12PipelineState> s; HR(dev->CreateComputePipelineState(&p, IID_PPV_ARGS(&s))); return s;
}
void Gpu::uavBarrier() { D3D12_RESOURCE_BARRIER b{D3D12_RESOURCE_BARRIER_TYPE_UAV}; b.UAV.pResource = nullptr; cl->ResourceBarrier(1, &b); }
void Gpu::trans(ID3D12Resource* r, D3D12_RESOURCE_STATES a, D3D12_RESOURCE_STATES b) { if (a == b) return; D3D12_RESOURCE_BARRIER t{D3D12_RESOURCE_BARRIER_TYPE_TRANSITION}; t.Transition = {r, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, a, b}; cl->ResourceBarrier(1, &t); }
std::vector<uint8_t> Gpu::read(Tex& t, u32 bpt) {
  D3D12_RESOURCE_DESC d = t.r->GetDesc(); D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp; UINT64 total; dev->GetCopyableFootprints(&d, 0, 1, 0, &fp, nullptr, nullptr, &total);
  Buf rb = buffer(total, D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST); begin(); trans(t.r.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
  D3D12_TEXTURE_COPY_LOCATION a{rb.r.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT}, b{t.r.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX}; a.PlacedFootprint = fp; cl->CopyTextureRegion(&a, 0, 0, 0, &b, nullptr); trans(t.r.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS); submit();
  std::vector<uint8_t> out(size_t(t.w) * t.h * bpt); uint8_t* p; HR(rb.r->Map(0, nullptr, (void**)&p)); for (u32 y = 0; y < t.h; y++) memcpy(&out[size_t(y) * t.w * bpt], p + y * UINT64(fp.Footprint.RowPitch), size_t(t.w) * bpt); rb.r->Unmap(0, nullptr); return out;
}
Tex Gpu::volume(u32 n, const uint16_t* data) {
  Tex t; t.w = t.h = n; t.fmt = DXGI_FORMAT_R16G16B16A16_UNORM; D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_DEFAULT}; D3D12_RESOURCE_DESC d{D3D12_RESOURCE_DIMENSION_TEXTURE3D, 0, n, n, (UINT16)n, 1, t.fmt, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_NONE}; HR(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&t.r)));
  D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp; UINT64 total; dev->GetCopyableFootprints(&d, 0, 1, 0, &fp, nullptr, nullptr, &total); Buf up = buffer(total, D3D12_HEAP_TYPE_UPLOAD); uint8_t* p; HR(up.r->Map(0, nullptr, (void**)&p)); for (u32 z = 0; z < n; z++) for (u32 y = 0; y < n; y++) memcpy(p + (size_t(z) * n + y) * fp.Footprint.RowPitch, data + (size_t(z) * n + y) * n * 4, n * 8); up.r->Unmap(0, nullptr);
  D3D12_TEXTURE_COPY_LOCATION a{t.r.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX}, b{up.r.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT}; b.PlacedFootprint = fp; bool own = !open; if (own) begin(); cl->CopyTextureRegion(&a, 0, 0, 0, &b, nullptr); trans(t.r.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE); keep.push_back(up.r); if (own) submit();
  t.srv = slot(); D3D12_SHADER_RESOURCE_VIEW_DESC v{t.fmt, D3D12_SRV_DIMENSION_TEXTURE3D, D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING}; v.Texture3D.MipLevels = 1; dev->CreateShaderResourceView(t.r.Get(), &v, cpu(t.srv)); return t;
}

// Thin Direct3D 12 layer: one queue, one command list, every resource reachable by index (bindless).
#pragma once
#include "math.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <string>
using Microsoft::WRL::ComPtr;
struct Buf { ComPtr<ID3D12Resource> r; UINT64 size = 0; u32 srv = ~0u, uav = ~0u; D3D12_GPU_VIRTUAL_ADDRESS va() const { return r->GetGPUVirtualAddress(); } };
struct Tex { ComPtr<ID3D12Resource> r; u32 w = 0, h = 0, mips = 1; DXGI_FORMAT fmt{}; u32 srv = ~0u; std::vector<u32> uav; };
struct Gpu {
  ComPtr<ID3D12Device5> dev; ComPtr<ID3D12CommandQueue> q; ComPtr<ID3D12CommandAllocator> alloc; ComPtr<ID3D12GraphicsCommandList4> cl;
  ComPtr<ID3D12Fence> fence; UINT64 fv = 0; HANDLE ev{}; ComPtr<ID3D12DescriptorHeap> heap; u32 heapN = 0, inc = 0;
  ComPtr<ID3D12RootSignature> rs; ComPtr<IDXGIFactory6> fac; std::wstring name; std::string root;
  ComPtr<ID3D12QueryHeap> qh; Buf qrb; UINT64 tsFreq = 1; std::vector<ComPtr<ID3D12Resource>> keep; bool open = false;
  void init(const std::string& root, bool debug);
  void begin(); void submit(); // submit waits for the GPU
  Buf buffer(UINT64 size, D3D12_HEAP_TYPE t, D3D12_RESOURCE_FLAGS f = D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATES s = D3D12_RESOURCE_STATE_COMMON);
  Buf structured(const void* data, UINT64 count, u32 stride); // default heap + SRV
  Tex texture(u32 w, u32 h, DXGI_FORMAT f, u32 mips = 1, const void* data = nullptr, u32 texel = 0);
  Tex volume(u32 n, const uint16_t* rgba); // a cube of n x n x n cells
  u32 slot() { return heapN++; }
  D3D12_CPU_DESCRIPTOR_HANDLE cpu(u32 i) { auto h = heap->GetCPUDescriptorHandleForHeapStart(); h.ptr += SIZE_T(i) * inc; return h; }
  ComPtr<ID3D12PipelineState> compute(const char* cso);
  std::vector<std::pair<const char*, u32>> marks; std::vector<std::pair<const char*, double>> times; u32 markN = 0; void mark(const char* n) { if (!qh || markN >= 60) return; cl->EndQuery(qh.Get(), D3D12_QUERY_TYPE_TIMESTAMP, markN); marks.push_back({n, markN++}); } /* how long each step takes on the graphics card */ void uavBarrier(); void trans(ID3D12Resource* r, D3D12_RESOURCE_STATES a, D3D12_RESOURCE_STATES b);
  std::vector<uint8_t> read(Tex& t, u32 bytesPerTexel); // tightly packed copy of mip 0
};
void hrCheck(HRESULT h, const char* what);
#define HR(x) hrCheck((x), #x)

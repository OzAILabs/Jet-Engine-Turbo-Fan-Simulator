#include "audioout.h"
#define NOMINMAX
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <avrt.h>
#include <wrl/client.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <memory>
#include <thread>
#pragma comment(lib, "avrt.lib")
using Microsoft::WRL::ComPtr;
struct AudioOut::Impl { std::thread th; std::atomic<bool> stop{false}, live{false}; Fill fill; };
// Runs until the device goes away or we are asked to stop. Returns false when it could not start.
static bool session(AudioOut::Impl& I, std::atomic<int>* started) {
  ComPtr<IMMDeviceEnumerator> en; if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en)))) return false; ComPtr<IMMDevice> dev; if (FAILED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dev))) return false;
  ComPtr<IAudioClient> cl; if (FAILED(dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)cl.GetAddressOf()))) return false; WAVEFORMATEX wf{WAVE_FORMAT_IEEE_FLOAT, 2, 48000, 48000 * 8, 8, 32, 0};
  if (FAILED(cl->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 600000, 0, &wf, nullptr))) return false; // 60 ms: safe against hiccups while the graphics card works hard
  HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, nullptr); ComPtr<IAudioRenderClient> rc; UINT32 cap = 0; bool ok = SUCCEEDED(cl->SetEventHandle(ev)) && SUCCEEDED(cl->GetBufferSize(&cap)) && SUCCEEDED(cl->GetService(IID_PPV_ARGS(&rc)));
  if (ok) { BYTE* b; if (SUCCEEDED(rc->GetBuffer(cap, &b))) rc->ReleaseBuffer(cap, AUDCLNT_BUFFERFLAGS_SILENT); ok = SUCCEEDED(cl->Start()); } if (started) *started = ok ? 1 : -1;
  I.live = ok; ComPtr<IMMDevice> now; int checks = 0;
  while (ok && !I.stop) {
    if (WaitForSingleObject(ev, 200) != WAIT_OBJECT_0) { UINT32 t; if (FAILED(cl->GetCurrentPadding(&t))) break; continue; } UINT32 pad = 0; if (FAILED(cl->GetCurrentPadding(&pad))) break; UINT32 n = cap - pad; if (!n) continue; BYTE* b; if (FAILED(rc->GetBuffer(n, &b))) break; I.fill((float*)b, (int)n); rc->ReleaseBuffer(n, 0);
    if (++checks % 100 == 0) { LPWSTR a = nullptr, c = nullptr; now.Reset(); if (SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &now)) && SUCCEEDED(now->GetId(&a)) && SUCCEEDED(dev->GetId(&c)) && wcscmp(a, c)) { CoTaskMemFree(a); CoTaskMemFree(c); break; } CoTaskMemFree(a); CoTaskMemFree(c); } // headphones plugged in: move over to them
  }
  I.live = false; if (ok) cl->Stop(); CloseHandle(ev); return ok;
}
bool AudioOut::open(Fill f, std::string& err) {
  close(); p = new Impl; p->fill = f; auto st = std::make_shared<std::atomic<int>>(0); Impl* I = p;
  p->th = std::thread([I, st] { CoInitializeEx(nullptr, COINIT_MULTITHREADED); DWORD idx = 0; HANDLE mm = AvSetMmThreadCharacteristicsW(L"Pro Audio", &idx); if (!session(*I, st.get())) *st = -1; while (!I->stop) { if (!session(*I, nullptr)) for (int k = 0; k < 10 && !I->stop; k++) Sleep(100); } if (mm) AvRevertMmThreadCharacteristics(mm); CoUninitialize(); }); // no device yet, or unplugged: it looks again every second
  while (!*st) Sleep(2); if (*st < 0) { err = "No sound output found yet; it starts by itself when there is one"; return false; } return true;
}
bool AudioOut::playing() const { return p && p->live; }
void AudioOut::close() { if (!p) return; p->stop = true; if (p->th.joinable()) p->th.join(); delete p; p = nullptr; }
bool saveWav(const std::string& path, const float* d, size_t n, int rate) {
  FILE* f = fopen(path.c_str(), "wb"); if (!f) return false; uint32_t by = uint32_t(n * 8); struct { char r[4]; uint32_t s; char w[8]; uint32_t fs; uint16_t fmt, ch; uint32_t sr, br; uint16_t al, bits; char d[4]; uint32_t ds; } h = {{'R', 'I', 'F', 'F'}, 36 + by, {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '}, 16, 3, 2, (uint32_t)rate, (uint32_t)rate * 8, 8, 32, {'d', 'a', 't', 'a'}, by};
  fwrite(&h, sizeof h, 1, f); fwrite(d, 8, n, f); return fclose(f) == 0;
}

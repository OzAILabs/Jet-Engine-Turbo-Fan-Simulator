// The sound card: Windows' shared mode, 32-bit float stereo at 48 kHz. The callback runs on its own high-priority thread.
#pragma once
#include <functional>
#include <string>
struct AudioOut { typedef std::function<void(float* lr, int frames)> Fill; bool open(Fill f, std::string& err); void close(); bool playing() const; ~AudioOut() { close(); } struct Impl; Impl* p = nullptr; };
bool saveWav(const std::string& path, const float* lr, size_t frames, int rate); // 32-bit float

// The engine as heard. Everything is computed while it plays: no recordings.
#pragma once
#include "math.h"
#include "noise.h"
#include <atomic>
#include <memory>
#include <mutex>
struct SoundIn { double n1 = 0, n2 = 0, tt4 = 288, fuel = 0, vbv = 1; bool starter = false, ignition = false, lit = false, fuelValve = false, apu = false; int lights = 0, run = 0, bangs = 0; double shake = 0, blow = 1; v3 ear{-10, 0, 5}, right{0, 0, 1}; int cuts = 0; }; // ear and right in engine coordinates; cuts counts jumps of the viewpoint
SoundIn soundOf(const EngineSim& s, v3 ear, v3 right, int cuts);
struct Sound {
  Sound(); ~Sound(); void set(const SoundIn& s); void render(float* lr, int frames); // set: any thread; render: the sound thread
  std::atomic<float> volume{.8f}; std::atomic<bool> on{true}; std::atomic<float> levelDbA{0}, peak{0}, load{0}, limiting{1}; // level at the listener's place, as a real meter would show it
  struct Impl; std::unique_ptr<Impl> p; bool raw = false; // raw: pressure in pascals, for measurements
};
int soundCli(int argc, char** argv);

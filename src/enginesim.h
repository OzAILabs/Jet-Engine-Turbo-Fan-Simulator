// How the engine starts, runs, misbehaves and stops. Kept in step with a reference run by
// "TurbofanRT.exe simcheck". Speeds are fractions of 100% rated: N1 2,355 rpm, N2 9,332 rpm [TCDS].
#pragma once
#include "cycle.h"
#include <string>
#include <vector>
struct Alert { int level; std::string text; };   // 2 red warning, 1 amber caution
struct EngineSim {
  enum Run { OFF, MOTORING, FUEL_ON, LIGHTOFF, ACCEL, RUNNING, SPOOLDOWN, ABORTING };
  enum Fault { F_NONE, F_HOT, F_HUNG, F_NOLIGHT, F_DUTY, F_OVERTEMP, F_NOBLEED };
  Run run = OFF; double n1 = 0, n2 = 0, tt4 = 288.15, fuel = 0, egtC = 15; bool starter = false, ignition = false, fuelValve = false, lit = false;
  double lever = 0;           // thrust lever, 0 idle .. 1 take-off
  Flight flight; Gas gas;     // where it flies, and the state of the gas inside
  bool selector = false, fuelRun = false, apu = false, autostart = true, macro = false; // START selector latched; fuel control in RUN; bleed air on; computer guards the start; one-touch start under way
  bool igniterFail = false, vbvStuck = false; double age = 0; // training faults: dead igniters, bleed doors stuck shut; wear 0..1
  double sinceStart = 0, sinceFuel = 0, lastAccel = 0, bleedPsi = 0, vbv = 1, vsv = 0, oilPsi = 0, fanAngle = 0, coreAngle = 0, stagnant = 0, starterOn = 0, clearLeft = 0; int lights = 0, attempt = 1, igniter = 0; Fault fault = F_NONE; std::string faultText;
  double thrustN = 0, surgeMargin = 30, surgeT = 0, birdT = -1; bool surging = false; int bangs = 0; // bangs: counts compressor bangs and breakages, for sound and flashes
  enum Wreck { W_NONE, W_BLADE, W_BURST }; struct { Wreck kind = W_NONE; double t = 0, vibe = 0, fire = 0, smoke = 0, n10 = 0, egt0 = 0, oil0 = 0, thrust0 = 0, sinceHandle = 0, mill = 0; bool handle = false; const char* phase = ""; } wreck;
  std::vector<Alert> alerts;
  void step(double dt); void startEngine(); void shutDown(); void snapRunning(double lv); void coldDark();
  void hitBird() { if (run == RUNNING && !wreck.kind) { birdT = 0; bangs++; } } void breakIt(Wreck k); void pullHandle();
  double targetN2() const; const char* name() const; bool canStart() const { return !wreck.kind && (run == OFF || run == SPOOLDOWN) && n2 <= .30; } bool moving() const { return n1 > .0005 || n2 > .0005; }
void warn();
private: void subIdle(double dt); void running(double dt); void broken(double dt); void cutFuel(); void abortStart(); void latch(Fault k, const char* t);
};
int simCheck(const char* reference); // compares with the reference run
int faultCheck();                    // hot, hung and unlit starts, surge, bird, blade-off and burst must play out as they should

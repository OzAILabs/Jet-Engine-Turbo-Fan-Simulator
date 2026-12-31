#include "enginesim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
static const double IDLE_N1 = .18, IDLE_N2 = .66, TO_N1 = 1.0, TO_N2 = 1.08, IDLE_TT4 = 950, TO_TT4 = 1780, RED_TT4 = 1900, IDLE_FUEL = .24, RPM1 = 2355, RPM2 = 9332, TAU = 6.283185307179586;
static double cl(double x, double a, double b) { return std::min(b, std::max(a, x)); }
static double sst(double a, double b, double x) { double t = cl((x - a) / (b - a), 0, 1); return t * t * t * (t * (t * 6 - 15) + 10); }
static double sqr(double x) { return x * x; } // .45 [EST]: a fan that no turbine drives must slow down faster than one that is still driven
static double s01(double t) { t = cl(t, 0, 1); return t * t * (3 - 2 * t); }
static double opFrac(double n2) { return (n2 - IDLE_N2) / (TO_N2 - IDLE_N2); }
static double tt4Req(double n2, double isa) { return IDLE_TT4 + pow(cl(opFrac(n2), 0, 1), 1.1) * (TO_TT4 - IDLE_TT4) + isa * 3; }
static double n1Of(double n2) { return IDLE_N1 + (TO_N1 - IDLE_N1) * pow(cl(opFrac(n2), 0, 1.05), 1.4); }
static double oilAt(double n2) { return n2 < .005 ? 0 : 10 + 120 * pow(n2, 1.3); }
double EngineSim::targetN2() const { return IDLE_N2 + (TO_N2 - IDLE_N2) * sqrt(cl(lever, 0, 1)); }
const char* EngineSim::name() const { if (wreck.kind) return wreck.phase; static const char* n[] = {"Off", "Starter turning", "Fuel and ignition on", "Light-off", "Accelerating to idle", "Running", "Running down", "Start aborted, clearing"}; return n[run]; }
void EngineSim::startEngine() { if (run == RUNNING || wreck.kind) return; macro = autostart = apu = true; attempt = 1; igniter = 0; }
void EngineSim::shutDown() { if (macro) apu = false; macro = selector = fuelRun = false; lever = 0; }
void EngineSim::coldDark() { Flight f = flight; double fa = fanAngle, ca = coreAngle, a = age; int b = bangs, l = lights; *this = {}; flight = f; age = a; fanAngle = fa; coreAngle = ca; bangs = b; lights = l; egtC = 288.15 + f.isaC - 273.15; gas = solveCycle(flight, 0, 0, 0, 0); }
void EngineSim::snapRunning(double lv) { if (wreck.kind) coldDark(); if (macro) apu = false; lever = lv; run = RUNNING; macro = selector = false; clearLeft = 0; fuelRun = lit = true; starter = ignition = false; fuelValve = true; fault = F_NONE; surging = false; birdT = -1; n2 = targetN2(); n1 = n1Of(n2); tt4 = tt4Req(n2, flight.isaC); gas = solveCycle(flight, lever, n1, n2, tt4); egtC = gas.egtC; fuel = gas.fuel; surgeMargin = gas.surgeSteady; oilPsi = oilAt(n2); thrustN = gas.thrust; warn(); }
void EngineSim::cutFuel() { fuelValve = ignition = lit = false; sinceFuel = 0; }
void EngineSim::latch(Fault k, const char* t) { if (fault == F_NONE) { fault = k; faultText = t; } }
void EngineSim::abortStart() { cutFuel(); clearLeft = 30; starter = bleedPsi >= 25; run = ABORTING; }
void EngineSim::breakIt(Wreck k) { if (run != RUNNING || wreck.kind) return; wreck = {}; wreck.kind = k; wreck.vibe = 1; wreck.n10 = n1; wreck.egt0 = egtC; wreck.oil0 = oilPsi; wreck.thrust0 = thrustN; wreck.mill = .075 * flight.mach; wreck.phase = "Failure"; surging = false; birdT = -1; bangs++; warn(); }
void EngineSim::pullHandle() { if (wreck.kind) { wreck.handle = true; } fuelRun = false; }
void EngineSim::step(double dt) {
  bleedPsi += ((apu ? 38 : 0) - bleedPsi) * (1 - exp(-dt / 4)); if (macro && (run == OFF || run == SPOOLDOWN) && !selector && bleedPsi >= 25 && n2 <= .30) { selector = fuelRun = true; }
  if (wreck.kind) broken(dt); else { if (run == RUNNING && !fuelRun) { run = SPOOLDOWN; cutFuel(); starter = false; surging = false; birdT = -1; } if (run == RUNNING) running(dt); else subIdle(dt); }
  fanAngle += n1 * RPM1 * TAU / 60 * dt; coreAngle += n2 * RPM2 * TAU / 60 * dt; warn();
}
void EngineSim::running(double dt) { // torque balance: the fuel schedule leads, the core follows, the heavy fan comes last
  if (macro) macro = apu = false; selector = false; const double isa = flight.isaC, was = n2; double t2 = targetN2(), req = tt4Req(n2, isa), cmd = std::min(std::max(tt4Req(t2, isa) + 1400 * (t2 - n2), IDLE_TT4 * .9), RED_TT4 + 40); tt4 += (cmd - tt4) * (1 - exp(-dt / 2.5));
  n2 = std::min(std::max(n2 + cl((tt4 - req) / 3500, -.15, .15) * dt, IDLE_N2 * .985), TO_N2 + .03); n1 += (n1Of(n2) - n1) * (1 - exp(-dt / 5.5)); gas = solveCycle(flight, lever, n1, n2, tt4); fuel = gas.fuel; oilPsi = oilAt(n2);
  double open = 1 - s01((n2 - .66) / .19); vbv = vbvStuck ? 0 : std::max(open, s01((n2 - t2 - .03) / .12)); vsv = s01((n2 - .66) / .42); double gap = t2 - n2, pen = gap > 0 ? std::min(18., gap * 45) : 0; if (vbvStuck) pen += open * 25 + cl(((was - n2) / std::max(dt, 1e-6) - .005) / .02, 0, 1) * 12; surgeMargin = cl(gas.surgeSteady - pen, -25, 100);
  surgeT += dt; if (!surging && surgeMargin <= 0) { surging = true; surgeT = 0; bangs++; } else if (surging && surgeMargin <= 0 && surgeT > 1.5) { surgeT = 0; bangs++; } else if (surging && surgeMargin > 2 && surgeT > 2) surging = false;
  double e = gas.egtC + age * 45, k = 1; if (surging) { double d = exp(-surgeT / 2.5); k *= 1 - .4 * d * std::max(0., sin(TAU * 1.6 * surgeT)); e += 70 * d; } if (birdT >= 0) { birdT += dt; if (birdT > 30) birdT = -1; else { double d = exp(-birdT / 9); k *= 1 - .12 * d * (.6 + .4 * sin(TAU * 2.3 * birdT)); e += 55 * d; } } thrustN = gas.thrust * k; egtC += (e - egtC) * (1 - exp(-dt / .4));
}
void EngineSim::subIdle(double dt) { // below idle: starter, combustion and drag on the core
  sinceStart += dt; if (fuelValve) sinceFuel += dt; const bool air = bleedPsi >= 25; const double M = cl(flight.mach, 0, .85), wm1 = .3 * M, wm2 = .14 * M; Flight still = flight; still.mach = 0; const double amb = solveCycle(still, 0, 0, 0, 0).ambT; bool release = false;
  auto crank = [&] { sinceStart = 0; lit = false; fault = F_NONE; starter = true; run = MOTORING; };
  switch (run) {
    case OFF: if (selector && n2 <= .30) { if (!air) { latch(F_NOBLEED, "Not enough starter air: needs 25 psi"); release = true; } else { sinceFuel = 0; crank(); } } break;
    case MOTORING: if (!selector && clearLeft <= 0) { starter = false; run = n2 > .02 ? SPOOLDOWN : OFF; break; } if (fuelRun && (!autostart || n2 >= .22 || (sinceStart > 15 && lastAccel < .0002))) { fuelValve = ignition = true; sinceFuel = 0; run = FUEL_ON; } break;
    case FUEL_ON: if (!fuelRun) { cutFuel(); run = MOTORING; break; } if (!igniterFail && sinceFuel >= (igniter == 0 ? 2.6 : igniter == 1 ? 1.9 : 1.4)) { lit = true; lights++; run = LIGHTOFF; } else if (sinceFuel > 20) { latch(F_NOLIGHT, "No light: no rise in temperature within 20 s of fuel"); abortStart(); } break;
    case LIGHTOFF: case ACCEL:
      if (!fuelRun) { cutFuel(); starter = false; run = SPOOLDOWN; break; } if (run == LIGHTOFF && n2 > .3) run = ACCEL;
      if (autostart && egtC > 740 && n2 < .63) { latch(F_HOT, "Hot start: close to the 750 C limit, start aborted"); abortStart(); break; } if (!autostart && egtC > 750) latch(F_OVERTEMP, "Exhaust went over the 750 C start limit: inspection needed");
      if (stagnant > 6 && n2 < .6) { latch(F_HUNG, "Hung start: the core stopped speeding up below idle"); if (autostart) { abortStart(); break; } }
      if (ignition && n2 >= .56) ignition = false; if (starter && n2 >= .63) { starter = false; release = true; } if (n2 >= .655) { starter = false; release = true; run = RUNNING; } break;
    case ABORTING: clearLeft -= dt; if (clearLeft <= 0 || !air) { starter = false; if (autostart && fuelRun && (fault == F_HOT || fault == F_HUNG || fault == F_NOLIGHT) && attempt < 3 && air) { attempt++; igniter = 2; fault = F_NONE; starter = true; sinceFuel = 0; sinceStart = 0; run = MOTORING; selector = true; } else { release = true; fuelRun = false; if (macro) apu = false; macro = false; clearLeft = 0; run = n2 > .02 ? SPOOLDOWN : OFF; } } break;
    case SPOOLDOWN: if (n2 <= std::max(.02, wm2 + .005) && n1 <= std::max(.02, wm1 + .005)) run = OFF; if (selector && air && n2 <= .30) crank(); break;
    default: break;
  }
  if (starter) { starterOn += dt; if (starterOn > 300) { latch(F_DUTY, "Starter ran for 5 minutes: let it cool"); starter = false; release = true; cutFuel(); if (macro) apu = false; macro = fuelRun = false; run = n2 > .02 ? SPOOLDOWN : OFF; } } else starterOn = std::max(0., starterOn - dt * .5); if (release) selector = false;
  double want = 0; if (fuelValve) { if (!lit) want = .14; else want = std::max(.14, .19 + (IDLE_FUEL - .19) * cl((n2 - .25) / (IDLE_N2 - .25), 0, 1) + .02 * sst(.55, .62, n2) * cl((IDLE_N2 - n2) / .06, 0, 1)); }
  fuel += (want - fuel) * (1 - exp(-dt / 1.2)); if (!fuelValve && fuel < .005) fuel = 0;
  double qs = starter ? .019 * cl((bleedPsi - 10) / 28, 0, 1.15) * std::max(0., 1 - n2 / .72) : 0, qt = lit ? .2 * fuel * (.12 + .87 * sst(.1, IDLE_N2, n2)) : 0, qd = .1 * n2 * n2 + (n2 > .001 ? .004 : 0);
  lastAccel = qs + qt - qd; const double n1was = n1; n2 = std::max(cl(n2 + lastAccel * dt, 0, 1), wm2); if (lit && n2 < .6 && lastAccel < .0004) stagnant += dt; else stagnant = 0;
  double eq = n2 > .25 ? IDLE_N1 * pow((n2 - .25) / (IDLE_N2 - .25), 1.5) : .004 * (n2 / .25); if (lit || starter) n1 += (std::max(eq, wm1) - n1) * (1 - exp(-dt / 6)); else n1 = std::max(cl(n1was - (.02 * n1was * n1was + .45 * sqr(std::max(0., n1was - .2)) + (n1was > .001 ? .0008 : 0)) * dt, 0, 1), wm1);
  if (run == OFF && M == 0) { if (n2 < .0012) n2 = 0; if (n1 < .0012) n1 = 0; } // friction wins in the end
  double t3 = amb * (1 + .36 * n2 * n2), tg = t3; if (lit && fuel > 0) tg += fuel * (.5 + .49 * sst(.22, IDLE_N2, n2)) * 43e6 / (std::max(185 * coreFlowFrac(n2), 1.5) * 1150);
  egtC += (tg - 273.15 - egtC) * (1 - exp(-dt / (lit ? 1.5 : n2 > .1 ? 14 : 80))); double t4 = lit ? tg + 250 * cl(fuel / IDLE_FUEL, 0, 1) : tg; tt4 += (t4 - tt4) * (1 - exp(-dt / 2.5)); vbv = vbvStuck ? 0 : 1; vsv = 0; oilPsi = oilAt(n2);
  gas = solveCycle(flight, lever, n1, n2, tt4); gas.fuel = fuel; gas.egtC = egtC; surgeMargin = gas.surgeSteady; thrustN = lit || run == SPOOLDOWN ? std::max(0., gas.thrust) : 0; if (thrustN == 0) gas.fBypass = gas.fCore = 0; // a fan that runs down still pushes a little
}
void EngineSim::broken(double dt) { // how such events unfold [EST]
  auto& w = wreck; const bool fbo = w.kind == W_BLADE; const double was = w.t, out = fbo ? 2.2 : .25; w.t += dt; const double t = w.t; double tau2 = t < out ? (fbo ? 1.2 : .35) : fbo ? 3.5 : .8; n2 *= exp(-dt / tau2); n1 = w.mill + (n1 - w.mill) * exp(-dt / (fbo ? 6 : 4.5)); if (w.mill < .005 && n1 < .006) n1 = 0; if (n2 < .002) n2 = 0;
  if (t < out) egtC = w.egt0 + (fbo ? 260 : 150) * std::min(1., t / std::max(out * .6, .1)); else egtC = 60 + (egtC - 60) * exp(-dt / 8); w.vibe = std::min(1., (fbo ? 1 : .85) * sqr(n1 / std::max(w.n10, .2)) + .35 * exp(-t / .5)); oilPsi = w.oil0 * exp(-t / 7); if (w.handle) w.sinceHandle += dt;
  if (w.handle && w.sinceHandle > 2) w.fire *= exp(-dt / 2); else if (!fbo) w.fire = std::min(1., std::max(w.fire, (t - .4) / .8)); else w.fire = .55 * cl((t - .25) / .6, 0, 1) * exp(-std::max(0., t - .85) / 9); if (w.fire < .02) w.fire = 0; w.smoke = !fbo ? std::max(w.fire, w.smoke * exp(-dt / 10)) : t < 4 ? std::min(1., t / .5) : w.smoke * exp(-dt / 6);
  bool pop = false; for (double p : {.15, .7, 1.35}) if ((fbo || p < .2) && was < p && t >= p) pop = true; surgeT += dt; if (pop) { surging = true; surgeT = 0; bangs++; } else if (surging && surgeT > 1.2) surging = false; thrustN = w.thrust0 * (t >= out ? 0 : std::max(0., 1 - t / out) * (fbo ? 1 : .3));
  if (t >= out) { lit = fuelValve = ignition = false; fuel *= exp(-dt / .4); } tt4 += (egtC + 273.15 + (lit ? 200 : 0) - tt4) * (1 - exp(-dt / 1.5)); gas = solveCycle(flight, 0, n1, n2, std::max(tt4, 1.)); { const double q = gas.thrust > 1 ? std::min(1., thrustN / gas.thrust) : 0; gas.fBypass *= q; gas.fCore *= q; gas.vBypass = gas.v0 + (gas.vBypass - gas.v0) * q; gas.vCore = gas.v0 + std::max(0., gas.vCore - gas.v0) * q; } /* the broken fan stirs the air without pushing */ gas.fuel = fuel; gas.thrust = thrustN; gas.egtC = egtC; surgeMargin = 0; lever = 0;
  w.phase = t < .1 ? "Parts are leaving the engine" : t < out ? "Breaking up" : t < out + 1 ? "The burner has gone out" : (!fbo && w.handle && w.fire == 0) ? "Secured" : (n2 < .03 && n1 < w.mill + .02) ? "Stopped" : "Running down";
}
void EngineSim::warn() {
  alerts.clear(); auto add = [&](int l, std::string t) { alerts.push_back({l, t}); }; char b[160]; const bool on = run == RUNNING && !wreck.kind;
  if (wreck.kind) { add(2, wreck.kind == W_BLADE ? "ENGINE FAIL: fan blade released, the case held it" : "ENGINE FAIL: disk burst, parts went through the cowl"); if (wreck.fire > .1) add(2, wreck.handle ? "ENGINE FIRE: handle pulled, the fire is going out" : "ENGINE FIRE: pull the fire handle"); if (oilPsi < 13) add(1, "OIL PRESSURE: oil system lost"); if (wreck.vibe > .15) add(1, "VIBRATION: severe imbalance"); return; }
  if (on) { if (surging) add(2, "ENGINE SURGE: the air in the core reversed"); if (birdT >= 0) add(1, "VIBRATION: fan out of balance after a bird strike"); if (egtC > 1090) { snprintf(b, 160, "EGT %.0f C: over the 1,090 C take-off limit", egtC); add(2, b); } else if (egtC > 1050) { snprintf(b, 160, "EGT %.0f C: over the 1,050 C continuous limit (5 minutes allowed)", egtC); add(1, b); } if (tt4 > RED_TT4) { snprintf(b, 160, "TURBINE INLET %.0f K: over the limit", tt4); add(2, b); } if (!surging && surgeMargin < 7) add(2, "SURGE MARGIN very low"); else if (!surging && surgeMargin < 12) add(1, "SURGE MARGIN low"); }
  if (fault != F_NONE) add(fault == F_OVERTEMP ? 2 : 1, faultText); if (vbvStuck) add(1, "BLEED DOORS stuck shut (training fault)"); if (igniterFail) add(1, "IGNITERS dead (training fault)");
}
int simCheck(const char* path) {
  FILE* f = fopen(path, "r"); if (!f) { printf("no reference file\n"); return 1; } EngineSim s; s.apu = true; s.bleedPsi = 38; s.selector = s.fuelRun = true; double worst1 = 0, worst2 = 0, worstT = 0, worstE = 0; int n = 0, stateMiss = 0; char line[256]; long k = 0; const double dt = 1 / 60.;
  static const char* names[] = {"off", "motoring", "fuelOn", "lightoff", "accel", "running", "spooldown", "aborting"};
  while (fgets(line, sizeof line, f)) { double t, a, b, c, d, e; char st[32]; if (sscanf(line, "%lf %31s %lf %lf %lf %lf %lf", &t, st, &a, &b, &c, &d, &e) != 7) continue;
    for (; k < lround(t * 60); k++) { double at = k * dt; s.lever = at >= 100 && at < 130 ? 1 : 0; if (at >= 160) s.fuelRun = false; s.step(dt); }
    auto gap = [](double x, double y) { return x == 0 && y < .0013 ? 0 : fabs(x - y); }; /* the reference creeps on for ever, this one stops */ worst1 = std::max(worst1, gap(s.n1, a)); worst2 = std::max(worst2, gap(s.n2, b)); worstT = std::max(worstT, fabs(s.tt4 - c)); if (s.run != EngineSim::RUNNING && t < 160) worstE = std::max(worstE, fabs(s.egtC - e)); stateMiss += strcmp(st, names[s.run]) != 0; n++; }
  fclose(f); printf("%d seconds compared with the reference: worst difference N1 %.5f, N2 %.5f, turbine inlet %.2f K, start EGT %.2f C, %d state mismatches\n", n, worst1, worst2, worstT, worstE, stateMiss); return worst1 > 5e-4 || worst2 > 5e-4 || worstT > 1 || worstE > 1 || stateMiss > 2;
}
int faultCheck() {
  int bad = 0; auto ok = [&](const char* w, bool g, std::string d = "") { printf("%s  %s%s%s\n", g ? "ok  " : "BAD ", w, d.empty() ? "" : ": ", d.c_str()); bad += !g; }; const double dt = 1 / 120.; auto go = [&](EngineSim& s, double sec) { for (int k = 0; k < sec / dt; k++) s.step(dt); }; auto num = [](double x, const char* u) { char b[64]; snprintf(b, 64, "%.0f%s", x, u); return std::string(b); };
  { EngineSim s; s.startEngine(); double t = 0, pk = 0; while (s.run != EngineSim::RUNNING && t < 200) { s.step(dt); t += dt; pk = std::max(pk, s.egtC); } ok("one-touch start reaches idle below the 750 C limit", s.run == EngineSim::RUNNING && pk < 750, num(t, " s, peak ") + num(pk, " C")); }
  { EngineSim s; s.apu = true; go(s, 20); s.autostart = false; s.selector = true; go(s, 6); s.fuelRun = true; double pk = 0; for (int k = 0; k < 60 / dt; k++) { s.step(dt); pk = std::max(pk, s.egtC); } ok("fuel too early by hand makes a hot start", s.fault != EngineSim::F_NONE && pk > 750, num(pk, " C, ") + s.faultText); }
  { EngineSim s; s.igniterFail = true; s.startEngine(); go(s, 75); ok("dead igniters: the computer notices and clears the fuel", s.attempt >= 1 && !s.lit && (s.fault == EngineSim::F_NOLIGHT || s.attempt > 1), num(s.attempt, " attempts so far")); go(s, 260); ok("and gives up after three tries", s.run == EngineSim::OFF || s.run == EngineSim::SPOOLDOWN); }
  { EngineSim s; s.igniterFail = true; for (int k = 0; k < 3; k++) { s.startEngine(); go(s, 330); } s.igniterFail = false; go(s, 330); s.startEngine(); double t = 0; while (s.run != EngineSim::RUNNING && t < 200) { s.step(dt); t += dt; } s.step(dt); ok("a repaired engine starts again after many failed starts", s.run == EngineSim::RUNNING && !s.apu, num(t, " s")); s.shutDown(); go(s, 900); ok("after a shutdown everything really stops", !s.moving() && !s.apu, s.name()); }
  { EngineSim s; s.igniterFail = true; s.startEngine(); while (s.run != EngineSim::ABORTING) s.step(dt); s.igniterFail = false; s.snapRunning(0); s.shutDown(); go(s, 200); s.startEngine(); go(s, 12); s.shutDown(); go(s, 60); ok("shutting down while cranking stops the starter", !s.starter); }
  { EngineSim s; s.apu = true; go(s, 20); s.snapRunning(0); s.selector = true; go(s, 2); s.fuelRun = false; go(s, 90); ok("START pressed while running does not crank later", !s.starter); }
  { EngineSim s; s.snapRunning(0); s.lever = 1; go(s, 25); ok("normal slam to take-off does not surge", s.bangs == 0 && s.n1 > .95, num(s.thrustN / 1000, " kN")); }
  { EngineSim s; s.snapRunning(0); s.vbvStuck = true; s.lever = 1; go(s, 8); ok("stuck bleed doors and a slam do", s.bangs > 0, num(s.bangs, " bangs")); }
  { EngineSim s; s.snapRunning(1); go(s, 20); double a = s.thrustN; s.hitBird(); go(s, .3); double lo = a; for (int k = 0; k < 3 / dt; k++) { s.step(dt); lo = std::min(lo, s.thrustN); } go(s, 30); ok("bird strike shakes the thrust, then clears", lo < a * .95 && s.birdT < 0 && fabs(s.thrustN - a) < a * .01, num(100 * lo / a, " % at worst")); }
  for (int k = 1; k <= 2; k++) { EngineSim s; s.snapRunning(1); go(s, 10); s.breakIt(EngineSim::Wreck(k)); go(s, 5); bool burning = s.wreck.fire > .1; go(s, 20); bool still = s.wreck.fire > .3; s.pullHandle(); go(s, 25); ok(k == 1 ? "blade-off: fire dies by itself, engine stops" : "disk burst: burns until the handle is pulled", burning && (k == 1 ? !still : still) && s.wreck.fire < .02 && s.thrustN == 0, s.name()); }
  { EngineSim s; s.flight = {35000, .85, 0}; s.snapRunning(.85); go(s, 30); ok("cruise thrust is a sensible share of take-off thrust", s.thrustN > 50e3 && s.thrustN < 180e3, num(s.thrustN / 1000, " kN")); }
  printf(bad ? "%d checks failed\n" : "all checks passed\n", bad); return bad;
}

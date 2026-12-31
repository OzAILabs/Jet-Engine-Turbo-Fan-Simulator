#include "cycle.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
static const double GA = 1.4, GG = 1.33, CPA = 1005, CPG = 1150, RA = 287.05, LHV = 43e6, EB = .98, EM = .99, EF = .91, ECH = .90, ECL = .86, ET = .91, EN = .95, DPB = .04, T0 = 288.15, P0 = 101325;
static const double IN1 = .18, IN2 = .66, TN1 = 1.0, TN2 = 1.08, DCORE = 185, WMAX = 1650, WCAL = .905, FPR = 1.58, BPRS = 2.5, OPRM = 42, OPRI = 9, TIDLE = 950, TTO = 1780, BLEED = .08, THRUST = 513900; // [TCDS] thrust, stages; [ICAO] pressure and bypass ratio; rest [EST]
static double cl(double x, double a, double b) { return std::min(b, std::max(a, x)); }
static double lp(double a, double b, double t) { return a + (b - a) * t; }
static double sst(double a, double b, double x) { double t = cl((x - a) / (b - a), 0, 1); return t * t * t * (t * (t * 6 - 15) + 10); }
static double cOp(double n2) { return cl((n2 - IN2) / (TN2 - IN2), 0, 1); } static double cRun(double n2) { return sst(.05, IN2, n2); }
double coreFlowFrac(double n) { return std::max(pow(std::max(0., n / TN2), 4.2), .1412 * n) * sst(.01, .06, n); }
double oprAt(double n2) { return 1 + cRun(n2) * (lp(OPRI, OPRM, pow(cOp(n2), 1.25)) - 1); }
double surgeAt(double n2) { return cl(30 - 9 * cOp(n2) + 2 * (1 - cRun(n2)), 0, 100); }
struct TP { double t, p; };
static TP squeeze(TP a, double pr, double e) { return {a.t + (a.t * pow(pr, (GA - 1) / GA) - a.t) / e, a.p * pr}; }
static void atmos(const Flight& f, Gas& g) { double h = f.altFt * .3048, t, p; if (h <= 11000) { t = T0 - .0065 * h; p = P0 * pow(t / T0, 9.80665 / (.0065 * RA)); } else { t = 216.65; p = P0 * pow(216.65 / T0, 9.80665 / (.0065 * RA)) * exp(-9.80665 * (h - 11000) / (RA * 216.65)); } g.ambT = t + f.isaC; g.ambP = p; g.rho = p / (RA * g.ambT); g.sound = sqrt(GA * RA * g.ambT); }
static double axial(double w, double p, double t, double A) { return cl(w / std::max(p / (RA * std::max(t, 1e-9)) * A, 1e-9), 0, 1200); }
static double entropy(double t, double p, double cp) { return cp * log(std::max(t, 1e-9) / T0) - RA * log(std::max(p, 1e-9) / P0); }
static bool drive(TP& a, double work, double w, int n, int sec, Gas& g) { double dT = work / std::max(w * CPG * EM, 1e-9) / n; bool ok = true; for (int i = 0; i < n; i++) { double b = 1 - dT / std::max(ET * a.t, 1e-9); if (b < .05) { b = .05; ok = false; } TP o{a.t - dT, a.p / pow(b, -GG / (GG - 1))}; g.stages.push_back({sec, i, a.p, o.p, a.t, o.t}); a = o; } return ok; }
static double nozzle(TP a, double pa, double gm, double cp, bool& choked, double& tx) { double npr = a.p / std::max(pa, 1e-9); choked = npr > pow((gm + 1) / 2, gm / (gm - 1)); tx = a.t; if (npr <= 1) { choked = false; return 0; } tx = a.t * pow(pa / a.p, (gm - 1) / gm); return sqrt(2 * EN * cp * std::max(0., a.t - tx)); }
static Gas raw(const Flight& f, double lever, double n1, double n2, double tt4) {
  Gas g; atmos(f, g); double M = cl(f.mach, 0, .85); g.v0 = M * g.sound; double tf = cl(lever, 0, 1); g.targetN2 = cl(IN2 + (TN2 - IN2) * sqrt(tf), 0, TN2 + .02); g.targetN1 = cl(IN1 + (TN1 - IN1) * pow(tf, .7), 0, TN1 + .02);
  double co = cOp(n2), fo = cl((n1 - IN1) / (TN1 - IN1), 0, 1), cr = cRun(n2), fr = sst(.03, IN1, n1), ram = 1 + .2 * M * M, tt0 = g.ambT * ram, pt2 = g.ambP * pow(ram, GA / (GA - 1)) * cl(1 - .03 * M * M, .9, 1), tt2 = tt0; TP face{tt2, pt2};
  double area = 3.14159265358979 * (1.625 * 1.625 - .35 * .35), vc = std::max(g.v0, 55 + 95 * fo); g.wBypass = cl(g.rho * area * vc * (.15 + .85 * fo) * WCAL * fr, 0, WMAX); double th = tt2 / T0, de = pt2 / P0; g.wCore = cl(DCORE * coreFlowFrac(n2 / sqrt(th)) * (de / sqrt(th)), 0, DCORE * 1.25); g.wTotal = cl(g.wBypass + g.wCore, 0, WMAX); g.bpr = g.wCore > .5 ? g.wBypass / g.wCore : 0;
  g.fanPR = 1 + fr * (lp(1.05, FPR, pow(fo, 1.1)) - 1); g.boostPR = 1 + cr * (lp(1.05, BPRS, pow(co, 1.2)) - 1); g.opr = oprAt(n2); g.hpcPR = std::max(1.01, g.opr / (g.fanPR * g.boostPR)); double ec = lp(ECL, ECH, co);
  TP fan = squeeze(face, g.fanPR, EF); g.stages.push_back({0, 0, face.p, fan.p, face.t, fan.t}); TP b = fan; double q = pow(g.boostPR, 1. / 4); for (int i = 0; i < 4; i++) { TP o = squeeze(b, q, ec); g.stages.push_back({1, i, b.p, o.p, b.t, o.t}); b = o; } TP h = b; q = pow(g.hpcPR, 1. / 9); for (int i = 0; i < 9; i++) { TP o = squeeze(h, q, ec); g.stages.push_back({2, i, h.p, o.p, h.t, o.t}); h = o; }
  g.t3 = h.t; g.p3 = h.p; double run = TIDLE + pow(co, 1.1) * (TTO - TIDLE) + f.isaC * 3, steady = std::max(h.t, h.t + cr * (run - h.t) + std::max(0., g.targetN2 - n2) * 700); double t4 = tt4 > 0 ? std::max(tt4, h.t) : steady; double den = EB * LHV - CPG * t4; g.fuelAir = cl(den > 1e-9 ? CPG * (t4 - h.t) / den : 0, 0, .068); TP t{t4, h.p * (1 - DPB)}; g.t4 = t4;
  double wg = g.wCore * (1 + g.fuelAir); g.fuel = g.fuelAir * g.wCore; g.workFan = g.wTotal * CPA * (fan.t - tt2); g.workBoost = g.wCore * CPA * (b.t - fan.t); g.workHpc = g.wCore * CPA * (h.t - b.t); TP a = t; bool ok = drive(a, g.workHpc, wg, 2, 3, g); TP x45 = a; g.t45 = a.t; const size_t at4 = g.stages.size(); ok &= drive(a, g.workFan + g.workBoost, wg, 6, 4, g); if (a.p < 1.04 * g.ambP && x45.p > 1.05 * g.ambP) { double lo = 0, hi = 1; for (int i = 0; i < 24; i++) { double m = .5 * (lo + hi); a = x45; g.stages.resize(at4); ok = drive(a, (g.workFan + g.workBoost) * m, wg, 6, 4, g); (a.p < 1.04 * g.ambP ? hi : lo) = m; } } /* lever just closed: the turning fan keeps itself going from its momentum, so the turbine takes only what the gas can give */ g.t5 = a.t; g.feasible = ok; double tc, tb; g.vCore = nozzle(a, g.ambP, GG, CPG, g.chokedCore, tc); g.vBypass = nozzle(fan, g.ambP, GA, CPA, g.chokedBypass, tb);
  g.fCore = g.wCore * ((1 + g.fuelAir) * g.vCore - g.v0); g.fBypass = g.wBypass * (g.vBypass - g.v0); g.thrust = g.fCore + g.fBypass; g.cooling = BLEED * g.wCore; g.t41 = (1 - BLEED) * t4 + BLEED * h.t; g.surgeSteady = surgeAt(n2);
  auto S = [&](int k, const char* id, const char* nm, double p, double T, double v, double w, double cp, float x) { g.st[k] = {id, nm, p, T, v, w, entropy(T, p, cp), x}; }; // places are this app's own engine coordinates
  S(0, "0", "Free air", g.ambP, g.ambT, g.v0, g.wTotal, CPA, -3.4f); S(1, "2", "Fan face", pt2, tt2, axial(g.wTotal, pt2, tt2, 7.9), g.wTotal, CPA, -.15f); S(2, "13", "Bypass duct", fan.p, fan.t, axial(g.wBypass, fan.p, fan.t, 5.6), g.wBypass, CPA, 1.45f); S(3, "25", "Booster exit", b.p, b.t, axial(g.wCore, b.p, b.t, .50), g.wCore, CPA, 1.70f); S(4, "3", "Compressor exit", h.p, h.t, axial(g.wCore, h.p, h.t, .10), g.wCore, CPA, 3.27f);
  S(5, "4", "Burner exit", t.p, t.t, axial(wg, t.p, t.t, .22), wg, CPG, 3.80f); S(6, "45", "Between the turbines", x45.p, x45.t, axial(wg, x45.p, x45.t, .50), wg, CPG, 4.24f); S(7, "5", "Turbine exit", a.p, a.t, axial(wg, a.p, a.t, 1.45), wg, CPG, 5.38f); S(8, "8", "Core nozzle", g.ambP, tc, g.vCore, wg, CPG, 5.90f); S(9, "18", "Fan nozzle", g.ambP, tb, g.vBypass, g.wBypass, CPA, 4.05f); return g;
}
Gas solveCycle(const Flight& f, double lever, double n1, double n2, double tt4) {
  static double k = 0, ea = 1, eb = 0; if (k == 0) { Flight z; Gas a = raw(z, 0, IN1, IN2, 0), b = raw(z, 1, TN1, TN2, 0); k = THRUST / b.thrust; ea = 605. / std::max(b.t45 - a.t45, 1e-9); eb = 713.15 - ea * a.t45; } // tuned to 513.9 kN and to 440 / 1045 C at idle and take-off
  Gas g = raw(f, lever, n1, n2, tt4); g.fCore *= k; g.fBypass *= k; g.thrust = g.fCore + g.fBypass; g.tsfc = g.thrust > 1e-9 ? g.fuel / g.thrust : 0; g.egtC = ea * g.t45 + eb - 273.15; return g;
}
int cycleCheck(const char* path) {
  FILE* f = fopen(path, "r"); if (!f) { printf("no reference file\n"); return 1; } char line[512]; int n = 0; double worst = 0; std::string where; const char* nm[] = {"thrust", "fuel", "egtC", "opr", "bpr", "t3", "t45", "vCore", "vBypass", "wTotal"};
  while (fgets(line, sizeof line, f)) { double q[16]; if (line[0] == '#') continue; char* p = line; int c = 0; while (c < 16) { char* e; double v = strtod(p, &e); if (e == p) break; q[c++] = v; p = e; } if (c != 16) continue; Flight fl{q[1], q[2], q[3]}; Gas g = solveCycle(fl, q[0], q[4], q[5], 0); double got[] = {g.thrust, g.fuel, g.egtC, g.opr, g.bpr, g.t3, g.t45, g.vCore, g.vBypass, g.wTotal}; for (int i = 0; i < 10; i++) { double d = fabs(got[i] - q[6 + i]) / std::max(fabs(q[6 + i]), 1.); if (d > worst) { worst = d; where = nm[i]; } } n++; }
  fclose(f); printf("%d operating points compared with the reference: worst difference %.6f %% (%s)\n", n, worst * 100, where.c_str()); return n < 5 || worst > 1e-3;
}

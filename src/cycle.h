// The heat engine: pressures, temperatures and flows from inlet to exhaust, worked out from the two shaft speeds. The same model as the
// reference model, kept in step with it by "TurbofanRT.exe cyclecheck".
#pragma once
#include <vector>
struct Flight { double altFt = 0, mach = 0, isaC = 0; };
struct Station { const char *id = "", *name = ""; double p = 101325, t = 288, v = 0, w = 0, s = 0; float x = 0; };              // pressure Pa, temperature K, speed m/s, flow kg/s, entropy J/kgK
struct StagePt { int section, index; double pIn, pOut, tIn, tOut; };                    // section: 0 fan, 1 booster, 2 HPC, 3 HPT, 4 LPT
struct Gas {
  double ambT = 288.15, ambP = 101325, rho = 1.225, sound = 340.3, v0 = 0, wTotal = 0, wCore = 0, wBypass = 0, bpr = 0, fuel = 0, fuelAir = 0, fanPR = 1, boostPR = 1, hpcPR = 1, opr = 1, t3 = 288, p3 = 101325, t4 = 288, t41 = 288, t45 = 288, t5 = 288, egtC = 15, vCore = 0, vBypass = 0, fCore = 0, fBypass = 0, thrust = 0, tsfc = 0, workFan = 0, workBoost = 0, workHpc = 0, cooling = 0, surgeSteady = 30, targetN1 = 0, targetN2 = 0; bool chokedCore = false, chokedBypass = false, feasible = true;
  Station st[10]; std::vector<StagePt> stages;                                           // stations 0 2 13 25 3 4 45 5 8 18
};
Gas solveCycle(const Flight& f, double lever, double n1, double n2, double tt4);          // tt4 <= 0: settled value
double coreFlowFrac(double n2); double oprAt(double n2); double surgeAt(double n2);       // for the compressor map
int cycleCheck(const char* reference);

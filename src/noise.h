// Where the noise of a GE90-115B comes from and how loud each part is. Levels are sound pressure levels in dB re 20 uPa, one
// metre from the source, without air absorption, towards the listener's angle from the inlet axis (0 = straight ahead of the engine).
// Sources and what is estimated: docs/SOUND.md.
#pragma once
#include "enginesim.h"
#include <cmath>
const int NB = 31; inline float bandHz(int i) { return 1000.f * exp2f((i - 17) / 3.f); } // third-octave bands, 20 Hz .. 20 kHz
enum NoiseSource { NS_INLET, NS_AFT, NS_CORE, NS_JET0, NS_JET1, NS_JET2, NS_JET3, NS_CASE, NS_APU, NS_N };
// Every tone keeps its own place in the list, so its wave runs on without a break.
enum ToneId { T_ORDER = 0, T_IN = 66, T_AFT = 70, T_BOOST = 74, T_LPT = 84, T_HPC = 94, T_GROWL = 100, T_START = 110, T_APU = 114, T_N = 117 }; const int MAX_TONES = 120;
struct Tone { float hz = 0, db = -200, steady = .9f, width = 5; int src = NS_INLET; }; // steady: share of the power that keeps its phase; the rest wanders, up to width Hz away
struct NoiseOut { float band[NS_N][NB]; Tone tone[MAX_TONES]; int tones = T_N; };
struct NoiseIn { double n1 = 0, n2 = 0, tt4 = 288, fuel = 0, vbv = 1; bool lit = false, valve = false; double starterN2 = 0, starterOn = 0, apu = 0, growlWander = 0, load = 1; float theta[NS_N]{}, r[NS_N]{}, jetR = 100, jetTheta = 90; }; // load: how hard the blades push the air, 1 while the engine makes power, falling to 0 as it runs down
// jetR, jetTheta: from the middle of the fan nozzle
void noiseLevels(const NoiseIn& in, NoiseOut& out);
float jetPlace(int station, double n1); // metres behind the fan nozzle
double starterPower(double n2);
int noiseTest(); void noiseTable(bool idle, double n1);
void buzzWarm(); // works out the buzz-saw table now, not in the middle of a sound

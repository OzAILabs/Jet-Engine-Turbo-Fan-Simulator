"""Turns the checked research text (docs/research.json) into src/noise_tables.h, and tests every column sum the checker gave."""
import json, re, numpy as np
d = json.load(open('docs/research.json', encoding='utf8')); T = [x for x in d if x['key'] == 'jetcore'][0]['check']['corrected']; eng = [x for x in d if x['key'] == 'engine'][0]['check']['corrected']; fan = [x for x in d if x['key'] == 'fan'][0]['check']['corrected']
def rows(sec): # "110: 45.4,42.4,..." lines with many numbers
    out = {}
    for l in sec.split('\n'):
        m = re.match(r'\s*([\d\-/]+):\s*((?:-?[\d.]+,\s*){10,}-?[\d.]+)', l)
        if m: out[m[1]] = np.array([float(v) for v in m[2].split(',')])
    return out
L = rows(T[T.index('L, log S -2.0'):T.index('S, log S -0.6')]); S = rows(T[T.index('S, log S -0.6'):T.index('T, log S -1.6')]); U = rows(T[T.index('T, log S -1.6'):T.index('=== B.')])
A = 19
l = np.zeros((A, 41)); 
for i in range(11): l[i] = L['0-100']
for i in range(11, 18): l[i] = L[str(i*10)]
l[18] = L['170']+4
s = np.zeros((A, 27))
for i in range(10): s[i] = S['0-90']
for i in range(10, 15): s[i] = S[str(i*10)]
for i, o in ((15, 2), (16, 4), (17, 7), (18, 11)): s[i] = S['140']+o
t = np.zeros((A, 37)); b = U['40']
for i, o in ((0, 2), (1, 1.2), (2, .6), (3, .2), (4, 0), (5, .4)): t[i] = b+o
for i in (8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18): t[i] = U[str(i*10)]
x = -1.6+.1*np.arange(37)
for i, o, w in ((6, .8, 1/3), (7, 1.3, 2/3)): t[i] = np.where(x <= .7001, b+o, t[5]*(1-w)+t[8]*w)
sm = lambda a: 10*np.log10((10**(-a/10)).sum(1))
def chk(n, got, want): e = np.abs(got-want).max(); print(f'{n}: worst column-sum error {e:.2f} dB'); assert e < .12, (n, got.round(2), want)
chk('merged jet', sm(l), np.array([0]*11+[.2, .9, 3.2, 4.2, 2.6, .6, -2.4, -6.4])); chk('outer shear', sm(s), np.array([.35]*10+[.2, 0, -1.6, -4.2, -6.7, -8.7, -10.7, -13.7, -17.7]))
chk('inner shear', sm(t), np.array([-.6, .2, .8, 1.2, 1.4, 1.0, .6, .2, -.3, 0, -.5, -2, -3.2, -4.2, -5.2, -6.2, -11.2, -17.4, -24.4]))
def pairs(name, stop): seg = T[T.index(name):]; seg = seg[:seg.index(stop)]; return np.array([(float(a), float(b)) for a, b in re.findall(r'(-?[\d.]+):(-?[\d.]+)', seg)])
c2 = pairs('S2 (0.0', ' ; outside'); c3 = pairs('S3: -0.7', ' ; outside'); c3 = np.vstack([[-.7, -20.04], c3[c3[:, 0] > -.69]])
num = lambda s: [float(v) for v in re.findall(r'-?\d*\.?\d+', s)]
grab = lambda key, txt=T: num(re.search(re.escape(key)+r'([^\n;]*)', txt)[1])
D2 = grab('D2 (0..180 step 10):'); D3 = grab('D3:'); C1 = np.zeros((A, 15)); fwd = np.array([-24.2+2*i for i in range(10)]+[-7.3, -9.8, -13.8, -18.8, -24.8]); D1 = [-3.5]*5+[-3, -2.5, -2, -1, 0]
for i in range(10): C1[i] = fwd+D1[i]
for i in range(10, 14): C1[i] = num(re.search(rf'\n{i*10}: (-[^\n]*?)( with|\n)', T[T.index('exact combined S1+D1'):])[1])
for i, o in ((14, 1), (15, 4), (16, 9), (17, 14), (18, 19)): C1[i] = C1[13]-o
sec = eng[eng.index('D. STATIC TAKEOFF'):eng.index('E. FAN TONES')]; to = {int(m[0]): num(m[1]) for m in re.findall(r'\n(\d+): ([^\n]+)', sec)}
sec = eng[eng.index('G. GROUND IDLE'):eng.index('Add 33.2 dB')]; idl = {int(m[0]): num(m[1])[:24] for m in re.findall(r'\n(\d+) deg: ([^\n(]+)', sec)}
lin = [m for m in re.findall(r'\n(Inlet|Aft) (\d+): ([^\n]+)', fan)]; li = {(a, int(b)): num(c) for a, b, c in lin}
f = lambda v: ('%.4g' % v)+('f' if '.' in '%.4g' % v else '.f')
def arr(n, a): a = np.atleast_2d(np.array(a)); return f'static const float {n}[{a.shape[0]}][{a.shape[1]}] = {{'+',\n  '.join('{'+', '.join(f(v) for v in r)+'}' for r in a)+'};\n'
o = '// Made by tools/make_noise_tables.py from the checked research notes; do not edit. Sources: NASA/TM-2009-215524 (jet), NASA/TM-2012-217671 (core),\n// NASA CR-202309 (liner), ICAS 2006-745 (GE90-115B take-off, one engine), NASA CR-159598 (CF6-50 ground idle).\n#pragma once\n'
o += arr('JET_L', l)+arr('JET_S', s)+arr('JET_T', t)+arr('CORE1', C1)+arr('CORE2', c2.T)+arr('CORE3', c3.T)+arr('CORE_D2', D2)+arr('CORE_D3', D3)
o += arr('LINER_IN', [li['Inlet', a] for a in (10, 30, 50, 70, 90)])+arr('LINER_AFT', [li['Aft', a] for a in (90, 110, 120, 130, 150)])
o += '// Targets the model is tuned to, 1 m equivalent. Take-off: 40..150 degrees, 50 Hz..4 kHz. Idle: 10, 40, 60, 90, 110, 130, 150 degrees, 50 Hz..10 kHz, at 45.7 m.\n'
o += arr('TARGET_TO', [to[a] for a in range(40, 160, 10)])+arr('TARGET_IDLE', [idl[a] for a in (10, 40, 60, 90, 110, 130, 150)])
open('src/noise_tables.h', 'w', newline='\n').write(o); print(len(o), 'bytes', C1.shape, c2.shape, c3.shape, len(D2), len(D3), [len(v) for v in li.values()], len(to), len(idl))

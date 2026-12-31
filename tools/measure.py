"""How far each shaft note stands above the noise around it, in 9 Hz slices like the flight test (ICAS 2006-745)."""
import sys, numpy as np; sys.path.insert(0, 'tools'); from soundpicture import load; from scipy.signal import welch
def notes(path, n1, orders):
    a = load(path)[4*48000:].mean(1); f, p = welch(a, 48000, nperseg=5120, noverlap=2560); fs = 39.25*n1; q = 10*np.log10(p); return {m: round(float(q[abs(f-m*fs) < 9].max()-np.median(q[(abs(f-m*fs) < 180)])), 1) for m in orders}
if __name__ == '__main__':
    print('take-off:', notes('shots/snd/to.wav', 1.0, list(range(4, 34))+[37, 44, 66])); print('85% N1 region:', notes('shots/snd/mid.wav', .18+.82*(.72**.5)**1.4, list(range(10, 30)))); print('idle:', notes('shots/snd/id.wav', .18, [22, 44, 66, 96, 102, 110, 116, 130, 136, 144, 158, 170, 180]))

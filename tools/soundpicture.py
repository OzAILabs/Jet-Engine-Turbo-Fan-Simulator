"""Draws a sound file as a picture: time across, pitch up, brightness = loudness. Usage: soundpicture.py in.wav out.png [seconds from] [to]"""
import sys, numpy as np, matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt; from scipy.signal import stft
def load(p):
    b = open(p, 'rb').read(); i = b.index(b'data'); return np.frombuffer(b[i+8:], '<f4').reshape(-1, 2)
if __name__ == '__main__':
    a = load(sys.argv[1]); fs = 48000; t0 = float(sys.argv[3]) if len(sys.argv) > 3 else 0; t1 = float(sys.argv[4]) if len(sys.argv) > 4 else len(a)/fs; a = a[int(t0*fs):int(t1*fs)]
    n = 8192; f, t, Z = stft(a.mean(1), fs, nperseg=n, noverlap=n*3//4); P = 20*np.log10(abs(Z)+1e-9); fig, ax = plt.subplots(2, 1, figsize=(15, 9), height_ratios=[4, 1], sharex=True); top = np.percentile(P, 99.9)
    ax[0].pcolormesh(t+t0, f[1:], P[1:], vmin=top-75, vmax=top, cmap='magma', rasterized=True, shading='auto'); ax[0].set_yscale('log'); ax[0].set_ylim(25, 16000); ax[0].set_ylabel('pitch, Hz'); ax[0].set_yticks([50, 100, 200, 500, 1000, 2000, 5000, 10000], ['50', '100', '200', '500', '1k', '2k', '5k', '10k'])
    w = 4800; r = np.sqrt((a[:len(a)//w*w]**2).mean(1).reshape(-1, w).mean(1)); ax[1].plot(t0+np.arange(len(r))*w/fs, 20*np.log10(r+1e-9), lw=.8); ax[1].set_ylabel('loudness, dBFS'); ax[1].set_ylim(-70, 0); ax[1].grid(alpha=.3); ax[1].set_xlabel('seconds'); plt.tight_layout(); plt.savefig(sys.argv[2], dpi=90)

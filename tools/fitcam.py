"""Finds where a photographer stood, by matching known rings of the engine to points picked on the photo."""
import numpy as np, sys
from scipy.optimize import least_squares
def proj(p, X, asp):
    pos, yaw, pitch, roll, fov, sx, sy = p[:3], p[3], p[4], p[5], p[6], p[7], p[8]
    F = np.array([np.cos(pitch)*np.cos(yaw), np.sin(pitch), np.cos(pitch)*np.sin(yaw)]); R = np.cross(F, [0,1,0]); R /= np.linalg.norm(R); U = np.cross(R, F)
    c, s = np.cos(roll), np.sin(roll); R2 = R*c+U*s; U2 = U*c-R*s; d = X-pos; z = d@F; k = np.tan(fov/2)
    return np.stack([(d@R2)/z/k*.5+.5-sx/2, .5-(d@U2)/z/k*.5*asp+sy/2], 1)
def ring(x, r, n=720): a = np.linspace(0, 2*np.pi, n, endpoint=False); return np.stack([np.full(n, x), r*np.sin(a), r*np.cos(a)], 1)
def lipSil(p, asp):  # outline of the lip: the widest of its rings in every direction
    XH, RH, AO, BO = -1.52, 1.795, 1.35, .222; rings = [proj(p, ring(XH+AO*(1-np.cos(a)), RH+BO*np.sin(a)), asp) for a in np.linspace(0, 1.2, 10)]; c = np.mean(rings[0], 0); al = np.concatenate(rings)-c; an = np.arctan2(al[:,1], al[:,0]); rr = np.hypot(al[:,0], al[:,1]); b = ((an+np.pi)/(2*np.pi)*360).astype(int) % 360
    o = np.zeros(360); np.maximum.at(o, b, rr); t = (np.arange(360)+.5)/360*2*np.pi-np.pi; return np.stack([c[0]+o*np.cos(t), c[1]+o*np.sin(t)], 1)
def fit(name, W, H, feats, x0, free):
    asp = W/H; x0 = np.array(x0, float); idx = np.array(free)
    def res(q):
        p = x0.copy(); p[idx] = q; out = []
        for kind, pts, w in feats:
            if kind == 'horizon': q0 = proj(p, np.array([[p[0]+1e4, p[1], p[2]]]), asp)[0]; out.append(w*(q0[1]*H-pts)*W/H); continue
            C = lipSil(p, asp) if kind == 'lip' else proj(p, ring(*kind) if kind[1] > 0 else np.array([[kind[0], 0, 0]]), asp); d = (C[None]-np.array(pts)[:, None]/[W, H])*[1, 1/asp]; out += list(w*np.hypot(d[..., 0], d[..., 1]).min(1)*W)
        return out
    r = least_squares(res, x0[idx], loss='soft_l1', f_scale=4, x_scale=np.maximum(abs(x0[idx]), .1)); p = x0.copy(); p[idx] = r.x; F = np.array([np.cos(p[4])*np.cos(p[3]), np.sin(p[4]), np.cos(p[4])*np.sin(p[3])]); at = p[:3]+F*len_to(p[:3], F)
    print(f"{name}: mean miss {np.mean(np.abs(res(r.x))):.1f} px of {W}; --cam=" + ",".join(f"{v:.3f}" for v in [*p[:3], *at, np.degrees(p[6])]) + f"  roll {np.degrees(p[5]):.2f}"); return p
def len_to(pos, F): return max(1., -pos@F)
if __name__ == '__main__':
    d = np.radians
    y = lambda L: [(a, b-50) for a, b in L]
    fit('ramp', 1211, 807, [((-1.245, 1.949), y([(541,505),(560,420),(600,350),(680,275),(760,240),(830,231),(545,560),(570,640),(620,710),(690,770)]), 1), ('lip', y([(1040,505),(1030,420),(1000,350),(950,290),(1020,600),(980,680),(900,745)]), 1), ((-.08, .487), y([(637,465),(756,455),(700,530),(700,397)]), 1.5), ((-.805, 0), y([(740,478)]), 1.5), ((-.40, 1.62), y([(912,480),(870,600),(780,690)]), 1)],
        [-14, 6, -8, d(30), d(-22), 0, d(20), 0, 0], [0,1,2,3,4,5,6])
    fit('face', 1211, 908, [('lip', [(198,440),(1005,440),(605,57),(605,850),(300,180),(910,180),(900,745),(310,745)], 1), ((-.39, 1.62), [(350,480),(880,480),(610,225),(620,755)], 1), ((-.08, .487), [(529,475),(689,475),(609,396),(609,549)], 1.5), ((-.805, 0), [(600,456)], 1), ('horizon', 659, 1)],
        [-5.0, -1.0, -.2, d(2), d(14), 0, d(66), 0, 0], [0,1,2,3,4,5,6])

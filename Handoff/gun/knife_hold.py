"""The gun and pose pass, P5 (NOW.md): the knives held as a hand holds a knife, the handle in the fist, not the guard.

The same method as the pistols (solve_hold.py), on either hand: the knife's long axis lies along the fist (the line
from the index knuckle to the little finger's), the blade out of the thumb side (Clyde's left: a hammer grip) or the
little finger's side (Vee's right: her clips are performed with a reverse grip), the guard just clear of the fist.
How deep the handle sits and how close to the palm are searched; all four fingers close round the handle, and the
thumb wraps over. Writes D:/t/gun/knife_<body>_<side>.json.

  python knife_hold.py clydev3 l KnifeRev forward
  python knife_hold.py veev3 r KnifeFwd reverse
"""
import json
import sys

import numpy as np
from scipy.spatial import cKDTree

from geom import Skel, gun_points, qaxis, qfrom_matrix, qinv, qmul, qrot
from solve_hold import fib_sphere


class Knife:
    def __init__(self, body, side, knife, grip):
        self.S, self.body, self.side, self.gun, self.grip_kind = Skel(body), body, side, knife, grip
        self.V, self.T, self.P, self.N = gun_points(knife)
        L = self.L
        self.meta = np.linalg.norm(L("middle_01"))
        self.radius = 0.085 * self.meta
        self.palm_y = 0.11 * self.meta
        # the knife: long along its X; the guard is the widest slice; the blade is the thin side of it
        xs = self.P[:, 0]
        bins = np.arange(xs.min(), xs.max() + 0.5, 0.5)
        width = np.array([np.ptp(self.P[(xs >= a) & (xs < a + 0.5)][:, 2]) if ((xs >= a) & (xs < a + 0.5)).sum() > 3 else 0 for a in bins])
        self.guard_x = bins[np.argmax(width)] + 0.25
        thin = lambda m: np.ptp(self.P[m][:, 1]) if m.sum() > 3 else 9
        blade_plus = thin(xs > self.guard_x + 2.0) < thin(xs < self.guard_x - 2.0)
        self.blade_sign = 1.0 if blade_plus else -1.0
        self.handle = (xs - self.guard_x) * self.blade_sign < -0.6     # the side away from the blade, past the guard
        across = L("index_01") - L("pinky_01")
        across /= np.linalg.norm(across)
        self.across = across                                         # toward the index side
        blade_dir = across if grip == "forward" else -across         # out of the thumb side, or the little finger's
        xk = blade_dir * self.blade_sign                              # the knife's +X in hand space
        z = np.array([0.0, 0.0, 1.0]) - xk * xk[2]
        z /= np.linalg.norm(z)
        y = np.cross(z, xk)
        self.M = np.column_stack([xk, y, z])
        assert np.linalg.det(self.M) > 0.99
        self.Rg = qfrom_matrix(self.M)
        self.Pr = self.P @ self.M.T
        self.Nr = self.N @ self.M.T
        self.blade_dir = blade_dir
        probe = qrot(qaxis(across, np.radians(10)), np.array([0, 0, 1.0]))
        self.hinge = across if probe[1] > 0 else -across
        self.rot = {}

    def n(self, name):
        return "%s_%s" % (name, self.side)

    def L(self, name, rot=None):
        return self.S.in_hand(self.n(name) if not name.endswith(("_l", "_r")) else name, rot, hand="hand_" + self.side)[0]

    def place(self, front, gap):
        L, hp = self.L, self.Pr[self.handle]
        side_knuckle = L("index_01") if self.grip_kind == "forward" else L("pinky_01")
        guard_c = (np.array([self.guard_x, 0.0, 0.0]) @ self.M.T)
        want = np.dot(side_knuckle, self.blade_dir) + self.radius + (0.25 if self.grip_kind == "forward" else 0.8)   # the little finger folds out further than the index
        t_along = (want - np.dot(guard_c, self.blade_dir)) * self.blade_dir
        ty = self.palm_y + gap - (hp + t_along)[:, 1].min()
        tz = (L("middle_01")[2] - front) - (hp + t_along)[:, 2].max()
        self.t = t_along + np.array([0.0, ty, tz])
        self.Ph = self.Pr + self.t
        self.tree = cKDTree(self.Ph)
        self.rot = {}

    def clearance(self, pts):
        d, i = self.tree.query(pts, k=6)
        nrm = self.Nr[i].mean(1)
        side = np.sign(((pts - self.Ph[i[:, 0]]) * nrm).sum(1))
        side[(side == 0) | (d[:, 0] > 1.6)] = 1
        return d[:, 0] * side

    def chain(self, names, rot=None):
        rot = self.rot if rot is None else rot
        pts = [self.L(nm, rot) for nm in names]
        return pts + [pts[-1] + (pts[-1] - pts[-2]) * 0.85]

    @staticmethod
    def samples(pts, start=0, k=7):
        return np.array([a + (b - a) * s for a, b in zip(pts[start:-1], pts[start + 1:]) for s in np.linspace(0, 1, k)])

    def turn(self, bone, axis, deg):
        _, pr = self.S.in_hand(self.S.parent[bone], self.rot, hand="hand_" + self.side)
        lr = self.rot.get(bone, self.S.local[bone][1])
        self.rot[bone] = qmul(qmul(qmul(qinv(pr), qaxis(axis, np.radians(deg))), pr), lr)

    def straighten(self, names):
        h, prev = self.hinge, None
        for k, bone in enumerate(names):
            pts = self.chain(names)
            seg = pts[k + 1] - pts[k]
            want = np.array([0.0, 0.0, 1.0]) if prev is None else prev
            a, b = seg - h * np.dot(seg, h), want - h * np.dot(want, h)
            if np.linalg.norm(a) < 1e-6 or np.linalg.norm(b) < 1e-6:
                continue
            a, b = a / np.linalg.norm(a), b / np.linalg.norm(b)
            self.turn(bone, h, np.degrees(np.arctan2(np.dot(np.cross(a, b), h), np.dot(a, b))))
            pts = self.chain(names)
            prev = (pts[k + 1] - pts[k]) / np.linalg.norm(pts[k + 1] - pts[k])

    def close(self, names, hinge, limits, radii):
        out = []
        for k, bone in enumerate(names):
            before, got = dict(self.rot), 0.0
            for deg in np.arange(1.0, limits[k] + 0.1, 1.0):
                self.rot = dict(before)
                self.turn(bone, hinge, deg)
                if self.clearance(self.samples(self.chain(names), k)).min() < radii[k]:
                    break
                got = deg
            self.rot = dict(before)
            if got:
                self.turn(bone, hinge, got)
            out.append(got)
        return out

    def fingers(self):
        r, out = self.radius, {}
        for f in ("index", "middle", "ring", "pinky"):
            names = [self.n("%s_%02d" % (f, k)) for k in (1, 2, 3)]
            self.straighten(names)
            out[f] = self.close(names, self.hinge, (100, 110, 70), (r, r * 0.95, r * 0.85))
        return out

    def thumb(self):
        """The thumb wraps over: a sphere of directions for its base joint, the best that lies across the far side of
        the handle near the guard without entering the knife; then its outer joints close."""
        r = self.radius
        tn = [self.n("thumb_%02d" % k) for k in (1, 2, 3)]
        pts = self.chain(tn)
        base, rel = pts[0], [p - pts[0] for p in pts]
        have = rel[-1] / np.linalg.norm(rel[-1])
        hp = self.Ph[self.handle]
        far_y = hp[:, 1].max()
        near_guard = np.dot(self.L("index_01"), self.across)          # over the index finger's side of the fist
        best = None
        for u in fib_sphere(2000):
            axis = np.cross(have, u)
            if np.linalg.norm(axis) < 1e-6:
                continue
            q = qaxis(axis, np.arccos(np.clip(np.dot(have, u), -1, 1)))
            cand = [base + qrot(q, v) for v in rel]
            c = self.clearance(self.samples(cand, 0, 6))
            if c.min() < r * 0.95:
                continue
            tip = cand[-1]
            score = abs(tip[1] - (far_y + r * 0.6)) + abs(np.dot(tip, self.across) - near_guard) * 0.5 + 0.1 * np.mean(c - r)
            if best is None or score < best[0]:
                best = (score, axis, np.degrees(np.arccos(np.clip(np.dot(have, u), -1, 1))))
        if best is None:
            return {"thumb": "no free direction"}
        self.turn(tn[0], best[1], best[2])
        tdir = self.chain(tn)[-1] - self.L(tn[1], self.rot)
        tdir /= np.linalg.norm(tdir)
        toward = np.array([0.0, -1.0, 0.0])
        th = np.cross(tdir, toward)
        th /= np.linalg.norm(th)
        probe = qrot(qaxis(th, np.radians(10)), tdir)
        th = th if np.dot(probe - tdir, toward) > 0 else -th
        return {"thumb_swing": round(float(best[2]), 1), "thumb": self.close(tn[1:], th, (40, 35), (r, r * 0.9))}

    def deepest(self, thumb=True):
        r, d = self.radius, 0.0
        for f in ("index", "middle", "ring", "pinky") + (("thumb",) if thumb else ()):
            c = self.clearance(self.samples(self.chain([self.n("%s_%02d" % (f, k)) for k in (1, 2, 3)]), 0))
            d = min(d, float(c.min() - r * 0.85))
        return round(d, 2)

    def wrap(self):
        r, s = self.radius, 0.0
        for f in ("index", "middle", "ring", "pinky"):
            c = self.clearance(self.samples(self.chain([self.n("%s_%02d" % (f, k)) for k in (1, 2, 3)]), 0))
            s += np.mean((c >= r * 0.8) & (c < r + 0.45))
        return s


def run(body, side, knife, grip):
    best = None
    for front in (-1.0, -0.5, 0.0, 0.5, 1.0, 1.5, 2.0):
        for gap in (-0.4, -0.2, 0.0, 0.2):
            k = Knife(body, side, knife, grip)
            k.place(front, gap)
            ang = k.fingers()
            dp = k.deepest(thumb=False)
            ok = dp >= -0.25 and all(ang[f][0] >= 25 for f in ("index", "middle", "ring", "pinky"))
            s = k.wrap() + sum(0.5 * min(ang[f][0], 85) / 85 + 0.5 * min(ang[f][1], 80) / 80 for f in ang)
            print("front %4.1f gap %4.1f %s score %.2f deepest %.2f %s" % (front, gap, "ok " if ok else "BAD", s, dp, {f: [int(a) for a in v] for f, v in ang.items()}), flush=True)
            if ok and (best is None or s > best[0]):
                best = (s, front, gap)
    if best is None:
        raise SystemExit("no placement")
    k = Knife(body, side, knife, grip)
    k.place(best[1], best[2])
    rep = {"body": body, "side": side, "knife": knife, "grip": grip, "front": best[1], "gap": best[2]}
    rep.update(k.fingers())
    rep.update(k.thumb())
    rep["deepest_into_knife_cm"] = k.deepest()
    print(json.dumps(rep), flush=True)
    return {"body": body, "side": side, "gun": knife, "pos": k.t.tolist(), "rot": k.Rg.tolist(),
            "fingers": {b: [float(v) for v in q] for b, q in k.rot.items()}, "report": rep}


if __name__ == "__main__":
    body, side, knife, grip = sys.argv[1:5]
    out = run(body, side, knife, grip)
    json.dump(out, open("D:/t/gun/knife_%s_%s.json" % (body, side), "w"), indent=1)

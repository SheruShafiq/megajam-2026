"""The gun and pose pass, P1 (NOW.md): one pistol hold per body, made once, rigid.

In each body's own hand space (its mesh's rest skeleton: fingers +Z, index at +X, palm facing +Y), the pistol is
placed as a hand holds one: the barrel parallel to the forearm and above the fist, the right grip panel against the
palm, the trigger guard's foot between the index and middle knuckles. How deep the grip sits in the fist (`front`) and
how close to the palm (`gap`) are searched: each finger joint closes, one after another, until its segment meets the
gun's real surface (the engine mesh, sampled densely), and the placement where most of each finger lies on the gun
without entering it wins. The index lies along the frame. The thumb's direction is searched over a sphere for the one
that lies along the far side, high, without entering the gun; then its joints close onto it. Writes
D:/t/gun/hold_<body>.json: the pistol's transform in hand_r's space, the finger bones' local rotations, and measures.

  python solve_hold.py <body>
"""
import json
import sys

import numpy as np
from scipy.spatial import cKDTree

from geom import Skel, gun_points, qaxis, qfrom_matrix, qinv, qmul, qrot

GUN_OF = {"clydev3": "PistolClyde"}
FINGERS = ("index", "middle", "ring", "pinky")


def fib_sphere(n):
    i = np.arange(n) + 0.5
    phi = np.arccos(1 - 2 * i / n)
    th = np.pi * (1 + 5 ** 0.5) * i
    return np.stack([np.cos(th) * np.sin(phi), np.sin(th) * np.sin(phi), np.cos(phi)], 1)


class Hold:
    ROLL = 0.0   # degrees the grip is turned in the palm about the barrel (searched for small hands)

    def __init__(self, body):
        self.S = Skel(body)
        self.body = body
        self.gun = GUN_OF.get(body, "HeldPistol")
        self.V, self.T, self.P, self.N = gun_points(self.gun)
        L = self.L
        self.meta = np.linalg.norm(L("middle_01_r"))
        self.radius = 0.085 * self.meta
        self.palm_y = 0.11 * self.meta
        f = -L("lowerarm_r")
        f /= np.linalg.norm(f)
        x = np.array([1.0, 0.0, 0.0]) - f * f[0]
        x /= np.linalg.norm(x)
        y = np.cross(f, x)
        self.M = np.column_stack([x, y, f])
        if self.ROLL:
            R = np.array([qrot(qaxis(f, np.radians(self.ROLL)), e) for e in np.eye(3)]).T
            self.M = R @ self.M
        self.Rg = qfrom_matrix(self.M)
        self.Pr = self.P @ self.M.T
        self.Nr = self.N @ self.M.T
        P = self.P
        fwd = P[:, 2] > np.percentile(P[:, 2], 30) + 4.0
        low = P[:, 0] < np.median(P[:, 0])
        self.guard_foot = P[fwd & low][np.argmin(P[fwd & low][:, 0])]
        self.grip = P[:, 0] < self.guard_foot[0] - 0.3
        across = L("index_01_r") - L("pinky_01_r")
        across /= np.linalg.norm(across)
        probe = qrot(qaxis(across, np.radians(10)), np.array([0, 0, 1.0]))
        self.hinge = across if probe[1] > 0 else -across
        self.rot = {}

    def L(self, n, rot=None):
        return self.S.in_hand(n, rot)[0]

    # ---- placement and the surface
    def place(self, front, gap):
        L, grip_r = self.L, self.Pr[self.grip]
        # the guard's foot over the middle finger with room to fold (half a centimetre above its skin), and never below
        # the point between the index and middle knuckles
        foot_x = max(0.5 * (L("index_01_r")[0] + L("middle_01_r")[0]), L("middle_01_r")[0] + self.radius + 0.45)
        tx = foot_x - (self.guard_foot @ self.M.T)[0]
        ty = self.palm_y + gap - grip_r[:, 1].min()
        mid = np.abs(grip_r[:, 0] + tx - 0.5 * (L("middle_01_r")[0] + L("ring_01_r")[0])) < 1.0
        tz = (L("middle_01_r")[2] - front) - grip_r[mid][:, 2].max()
        self.t = np.array([tx, ty, tz])
        self.Ph = self.Pr + self.t
        self.tree = cKDTree(self.Ph)
        self.rot = {}

    def clearance(self, pts):
        d, i = self.tree.query(pts, k=6)
        n = self.Nr[i].mean(1)
        side = np.sign(((pts - self.Ph[i[:, 0]]) * n).sum(1))
        side[(side == 0) | (d[:, 0] > 1.6)] = 1
        return d[:, 0] * side

    # ---- the chains
    def chain(self, names, rot=None):
        rot = self.rot if rot is None else rot
        pts = [self.L(n, rot) for n in names]
        tip = pts[-1] + (pts[-1] - pts[-2]) * 0.85
        return pts + [tip]

    @staticmethod
    def samples(pts, start=0, k=7):
        return np.array([a + (b - a) * s for a, b in zip(pts[start:-1], pts[start + 1:]) for s in np.linspace(0, 1, k)])

    def turn(self, bone, axis_hand, deg):
        _, pr = self.S.in_hand(self.S.parent[bone], self.rot)
        lr = self.rot.get(bone, self.S.local[bone][1])
        q = qaxis(axis_hand, np.radians(deg))
        self.rot[bone] = qmul(qmul(qmul(qinv(pr), q), pr), lr)

    def close(self, names, hinge, limits, radii):
        angles = []
        for k, bone in enumerate(names):
            before = dict(self.rot)
            got = 0.0
            for deg in np.arange(1.0, limits[k] + 0.1, 1.0):
                self.rot = dict(before)
                self.turn(bone, hinge, deg)
                if self.clearance(self.samples(self.chain(names), k)).min() < radii[k]:
                    break
                got = deg
            self.rot = dict(before)
            if got > 0:
                self.turn(bone, hinge, got)
            angles.append(got)
        return angles

    def straighten(self, names):
        """Lay a finger out straight (each segment in line with the one before; the first in line with the hand's own
        direction), turning only about the hinge it closes on: some bodies rest with their fingers already curled."""
        h = self.hinge
        prev_dir = None
        for k, bone in enumerate(names):
            pts = self.chain(names)
            seg = pts[k + 1] - pts[k]
            want = np.array([0.0, 0.0, 1.0]) if prev_dir is None else prev_dir
            a = seg - h * np.dot(seg, h)
            b = want - h * np.dot(want, h)
            if np.linalg.norm(a) < 1e-6 or np.linalg.norm(b) < 1e-6:
                continue
            a /= np.linalg.norm(a)
            b /= np.linalg.norm(b)
            ang = np.degrees(np.arctan2(np.dot(np.cross(a, b), h), np.dot(a, b)))
            self.turn(bone, h, ang)
            pts = self.chain(names)
            prev_dir = (pts[k + 1] - pts[k]) / np.linalg.norm(pts[k + 1] - pts[k])

    def fingers(self):
        r = self.radius
        out = {}
        for f in FINGERS:
            self.straighten(["%s_%02d_r" % (f, k) for k in (1, 2, 3)])
        # room for the middle finger under the guard: raise the gun a millimetre at a time (at most 2 cm) until the
        # straight middle finger clears it by a third of a centimetre (a long-fingered hand catches the guard's corner)
        mid = ["middle_%02d_r" % k for k in (1, 2, 3)]
        for _ in range(20):
            if self.clearance(self.samples(self.chain(mid), 0)).min() >= r + 0.35:
                break
            self.t = self.t + np.array([0.1, 0.0, 0.0])
            self.Ph = self.Pr + self.t
            self.tree = cKDTree(self.Ph)
        for f in ("middle", "ring", "pinky"):
            out[f] = self.close(["%s_%02d_r" % (f, k) for k in (1, 2, 3)], self.hinge, (100, 110, 70), (r, r * 0.95, r * 0.85))
        out["index"] = self.index_along()
        return out

    def index_along(self):
        """The index along the side of the frame, above the guard: its knuckle turned (folded or lifted, and spread
        toward the thumb) by the least that lays it against the gun without entering it; its outer joints barely bent."""
        r = self.radius
        names = ["index_%02d_r" % k for k in (1, 2, 3)]
        spread = np.array([0.0, 1.0, 0.0])        # about the palm's normal: toward the thumb side (+X) or away
        probe = qrot(qaxis(spread, np.radians(10)), np.array([0, 0, 1.0]))
        spread = spread if probe[0] > 0 else -spread
        base = dict(self.rot)
        best = None
        for fold in range(-35, 41, 3):
            for lift in range(-20, 41, 3):
                self.rot = dict(base)
                if fold:
                    self.turn(names[0], self.hinge, fold)
                if lift:
                    self.turn(names[0], spread, lift)
                self.turn(names[1], self.hinge, 6)
                self.turn(names[2], self.hinge, 4)
                c = self.clearance(self.samples(self.chain(names), 0))
                if c.min() < r * 0.92:
                    continue
                cost = abs(fold) * 0.02 + abs(lift) * 0.03 + max(0.0, c.min() - r) * 1.5
                if best is None or cost < best[0]:
                    best = (cost, fold, lift)
        self.rot = dict(base)
        if best is None:
            return [0.0, 0.0, 0.0]
        if best[1]:
            self.turn(names[0], self.hinge, best[1])
        if best[2]:
            self.turn(names[0], spread, best[2])
        self.turn(names[1], self.hinge, 6)
        self.turn(names[2], self.hinge, 4)
        return [float(best[1]), float(best[2]), 6.0]

    def wrap_score(self):
        """How much of the middle, ring and little fingers lies on the gun (within 0.45 cm of their skin)."""
        r, score = self.radius, 0.0
        for f in ("middle", "ring", "pinky"):
            c = self.clearance(self.samples(self.chain(["%s_%02d_r" % (f, k) for k in (1, 2, 3)]), 0))
            score += np.mean((c >= r * 0.8) & (c < r + 0.45))
        return score

    def thumb(self):
        """Point the thumb along the far side, high: a sphere of directions for its base joint, the best that stays
        out of the gun; then its two outer joints close onto the gun."""
        L, r = self.L, self.radius
        tn = ["thumb_%02d_r" % k for k in (1, 2, 3)]
        pts = self.chain(tn)
        base = pts[0]
        rel = [p - base for p in pts]
        have = rel[-1] / np.linalg.norm(rel[-1])
        frame = (self.Ph[:, 0] > L("index_01_r")[0]) & (self.Ph[:, 0] < L("index_01_r")[0] + 3.0)
        far_y = self.Ph[frame][:, 1].max()
        high = L("index_01_r")[0] + 1.3
        best, best_u = None, None
        for u in fib_sphere(2500):
            axis = np.cross(have, u)
            if np.linalg.norm(axis) < 1e-6:
                continue
            q = qaxis(axis, np.arccos(np.clip(np.dot(have, u), -1, 1)))
            cand = [base + qrot(q, v) for v in rel]
            smp = self.samples(cand, 0, 6)
            c = self.clearance(smp)
            if c.min() < r * 0.95:
                continue
            tip, mid = cand[-1], cand[1]
            # along the far side (just outside it), high on the frame, pointing forward, the middle joint behind the tip
            score = abs(tip[1] - (far_y + r)) + abs(cand[2][1] - (far_y + r)) * 0.7 + abs(tip[0] - high) * 0.6 \
                + max(0.0, base[2] + 3.0 - tip[2]) + 0.15 * np.mean(c - r)
            if best is None or score < best:
                best, best_u = score, (axis, np.degrees(np.arccos(np.clip(np.dot(have, u), -1, 1))))
        if best_u is None:
            return {"thumb": "no free direction"}
        self.turn(tn[0], best_u[0], best_u[1])
        tdir = self.chain(tn)[-1] - self.L(tn[1], self.rot)
        tdir /= np.linalg.norm(tdir)
        toward = np.array([0.0, -1.0, 0.0])
        th = np.cross(tdir, toward)
        th /= np.linalg.norm(th)
        probe = qrot(qaxis(th, np.radians(10)), tdir)
        th = th if np.dot(probe - tdir, toward) > 0 else -th
        ang = self.close(tn[1:], th, (40, 35), (r, r * 0.9))
        return {"thumb_swing": round(float(best_u[1]), 1), "thumb": ang, "thumb_score": round(float(best), 2)}

    def measures(self, thumb=True):
        L, r = self.L, self.radius
        rep = {}
        deepest = 0.0
        for f in FINGERS + (("thumb",) if thumb else ()):
            c = self.clearance(self.samples(self.chain(["%s_%02d_r" % (f, k) for k in (1, 2, 3)]), 0))
            deepest = min(deepest, float(c.min() - r * 0.85))
        rep["deepest_into_gun_cm"] = round(deepest, 2)
        grip_pts = self.Ph[self.grip]
        rep["grip_mid_to_palm_cm"] = round(float(grip_pts[:, 1].min() - self.palm_y), 2)
        f = -L("lowerarm_r")
        bore = self.M[:, 2]
        rep["barrel_to_forearm_deg"] = round(float(np.degrees(np.arccos(np.clip(np.dot(bore, f / np.linalg.norm(f)), -1, 1)))), 1)
        return rep


def run(body, verbose=True):
    best = None
    rolls = (0.0,) if body != "axonv3c" else (-20.0, -10.0, 0.0, 10.0, 20.0)
    for roll in rolls:
      Hold.ROLL = roll
      for front in (-1.0, -0.5, 0.0, 0.5, 1.0, 1.5, 2.0):
          for gap in ((-0.4, -0.2, 0.0, 0.2) if body != "axonv3c" else (0.0, 0.2, 0.4, 0.6, 0.8)):
              h = Hold(body)
              h.place(front, gap)
              ang = h.fingers()
              m = h.measures(thumb=False)
              closes = all(ang[f][0] >= 25 for f in ("middle", "ring"))   # the little finger may sit under the grip on a big hand
              ok = m["deepest_into_gun_cm"] >= -0.25 and closes
              s = h.wrap_score() + sum(0.5 * min(ang[f][0], 85) / 85 + 0.5 * min(ang[f][1], 80) / 80 for f in ("middle", "ring", "pinky"))
              if verbose:
                  print("roll %5.1f front %4.1f gap %4.1f  %s score %.2f deepest %.2f  %s" % (roll, front, gap, "ok " if ok else "BAD", s, m["deepest_into_gun_cm"], {k: [int(a) for a in v] for k, v in ang.items()}), flush=True)
              if ok and (best is None or s > best[0]):
                  best = (s, front, gap, roll)
    if best is None:
        raise SystemExit("no placement keeps the hand out of the gun with the fingers closed")
    Hold.ROLL = best[3]
    h = Hold(body)
    h.place(best[1], best[2])
    rep = {"body": body, "gun": h.gun, "roll": best[3], "front": best[1], "gap": best[2], "score": round(best[0], 2)}
    rep.update({k: v for k, v in h.fingers().items()})
    rep.update(h.thumb())
    rep.update(h.measures())
    if verbose:
        print(json.dumps(rep), flush=True)
    return {"body": body, "gun": h.gun, "pos": h.t.tolist(), "rot": h.Rg.tolist(),
            "fingers": {b: [float(v) for v in q] for b, q in h.rot.items()}, "report": rep}


if __name__ == "__main__":
    body = sys.argv[1]
    out = run(body)
    json.dump(out, open("D:/t/gun/hold_%s.json" % body, "w"), indent=1)

"""Shared geometry for the gun pass: quaternions (engine order x, y, z, w), a body's component-space rest skeleton,
its right hand's landmarks in hand space, and a pistol mesh as points with normals."""
import json
import numpy as np

H = json.load(open("D:/t/gun/hands.json"))


def qmul(a, b):
    x1, y1, z1, w1 = a
    x2, y2, z2, w2 = b
    return np.array([w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2, w1 * y2 - x1 * z2 + y1 * w2 + z1 * x2,
                     w1 * z2 + x1 * y2 - y1 * x2 + z1 * w2, w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2])


def qinv(q):
    q = np.asarray(q, float)
    return np.array([-q[0], -q[1], -q[2], q[3]]) / np.dot(q, q)


def qrot(q, v):
    p = qmul(qmul(q, np.array([v[0], v[1], v[2], 0.0])), qinv(q))
    return p[:3]


def qaxis(axis, rad):
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    s = np.sin(rad / 2)
    return np.array([axis[0] * s, axis[1] * s, axis[2] * s, np.cos(rad / 2)])


def qfrom_matrix(m):
    # columns are the frame's x, y, z axes
    m = np.asarray(m, float)
    t = m[0, 0] + m[1, 1] + m[2, 2]
    if t > 0:
        s = np.sqrt(t + 1.0) * 2
        w = 0.25 * s; x = (m[2, 1] - m[1, 2]) / s; y = (m[0, 2] - m[2, 0]) / s; z = (m[1, 0] - m[0, 1]) / s
    elif m[0, 0] > m[1, 1] and m[0, 0] > m[2, 2]:
        s = np.sqrt(1.0 + m[0, 0] - m[1, 1] - m[2, 2]) * 2
        w = (m[2, 1] - m[1, 2]) / s; x = 0.25 * s; y = (m[0, 1] + m[1, 0]) / s; z = (m[0, 2] + m[2, 0]) / s
    elif m[1, 1] > m[2, 2]:
        s = np.sqrt(1.0 + m[1, 1] - m[0, 0] - m[2, 2]) * 2
        w = (m[0, 2] - m[2, 0]) / s; x = (m[0, 1] + m[1, 0]) / s; y = 0.25 * s; z = (m[1, 2] + m[2, 1]) / s
    else:
        s = np.sqrt(1.0 + m[2, 2] - m[0, 0] - m[1, 1]) * 2
        w = (m[1, 0] - m[0, 1]) / s; x = (m[0, 2] + m[2, 0]) / s; y = (m[1, 2] + m[2, 1]) / s; z = 0.25 * s
    q = np.array([x, y, z, w])
    return q / np.linalg.norm(q)


class Skel:
    """Rest skeleton: local (parent-relative) and component-space transforms; pose by local rotations."""

    def __init__(self, body):
        b = H["bodies"][body]
        self.bones = b["bones"]
        self.idx = {x["name"]: i for i, x in enumerate(self.bones)}
        self.parent = {x["name"]: x["parent"] for x in self.bones}
        self.local = {x["name"]: (np.array(x["pos"], float), np.array(x["rot"], float)) for x in self.bones}

    def cs(self, name, local_rot=None):
        """Component-space (pos, rot) of a bone with some local rotations replaced: {bone: quat}."""
        local_rot = local_rot or {}
        chain = []
        n = name
        while n and n != "None" and n in self.local:
            chain.append(n)
            n = self.parent[n]
        pos, rot = np.zeros(3), np.array([0, 0, 0, 1.0])
        for n in reversed(chain):
            lp, lr = self.local[n]
            lr = local_rot.get(n, lr)
            pos = pos + qrot(rot, lp)
            rot = qmul(rot, lr)
        return pos, rot

    def in_hand(self, name, local_rot=None, hand="hand_r"):
        hp, hr = self.cs(hand)
        p, r = self.cs(name, local_rot)
        return qrot(qinv(hr), p - hp), qmul(qinv(hr), r)


def gun_points(key, step=0.25):
    """The pistol's surface as dense points with outward normals (mesh space, cm)."""
    g = H["guns"][key]
    V = np.array(g["verts"], float)
    T = np.array(g["tris"], int).reshape(-1, 3)
    pts, nrm = [V], [np.zeros_like(V)]
    A, B, C = V[T[:, 0]], V[T[:, 1]], V[T[:, 2]]
    N = -np.cross(B - A, C - A)   # the engine winds front faces the other way: this points out
    area = np.linalg.norm(N, axis=1)
    N = N / np.maximum(area[:, None], 1e-9)
    # vertex normals as area-weighted sums
    vn = np.zeros_like(V)
    for k in range(3):
        np.add.at(vn, T[:, k], N * area[:, None])
    vn /= np.maximum(np.linalg.norm(vn, axis=1)[:, None], 1e-9)
    nrm[0] = vn
    # samples on each triangle, about one per step^2 cm^2
    count = np.clip((area / 2 / (step * step)).astype(int), 0, 60)
    rng = np.random.default_rng(1)
    for t in np.nonzero(count)[0]:
        u = rng.random((count[t], 2))
        flip = u.sum(1) > 1
        u[flip] = 1 - u[flip]
        p = A[t] + (B[t] - A[t]) * u[:, :1] + (C[t] - A[t]) * u[:, 1:2]
        pts.append(p)
        nrm.append(np.repeat(N[t][None], len(p), 0))
    return V, T, np.concatenate(pts), np.concatenate(nrm)

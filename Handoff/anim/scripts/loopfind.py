"""Find the best one-stride loop in a Kimodo walk (npz): the start and end frames whose poses and pose velocities
match best, 0.8-2.0 s apart. Prints start/end seconds, the travel per second and its direction. claude-anim, Nov 13."""
import sys, numpy as np
sys.path.insert(0, "AsCharged/Scripts")
from kimodo_score import world

def qang(a, b):
    d = np.abs(np.sum(a * b, -1)).clip(0, 1)
    return 2 * np.arccos(d)

for f in sys.argv[1:]:
    d = np.load(f)
    R = d["rotations"]            # (J, F, 4) local
    names, W = world(d)
    hips = W[:, 0]
    F = R.shape[1]
    best = None
    for s in range(18, min(F - 30, 75)):
        for e in range(s + 24, min(s + 61, F - 1)):
            c = qang(R[1:, s], R[1:, e]).mean()
            v = qang(R[1:, s + 1], R[1:, e + 1]).mean()   # matching motion too
            h = abs(hips[s, 1] - hips[e, 1]) * 10
            cost = c + 0.5 * v + h
            if best is None or cost < best[0]:
                best = (cost, s, e)
    cost, s, e = best
    move = hips[e] - hips[s]
    L = (e - s) / 30
    print("%s  start %.3f end %.3f  len %.3f  cost %.3f  travel %.0f cm/s  dir x%+.2f z%+.2f" % (
        f.split("/")[-1], s / 30, e / 30, L, cost, np.linalg.norm(move[[0, 2]]) / L * 100, move[0] / (np.linalg.norm(move[[0,2]])+1e-9), move[2] / (np.linalg.norm(move[[0,2]])+1e-9)))

print("-- travel in her own frame (fwd from the hips' left-right line)")
for f in sys.argv[1:]:
    d = np.load(f); names, W = world(d)
    l, r = W[:, names.index("LeftLeg")], W[:, names.index("RightLeg")]
    side = (l - r)[:, [0, 2]].mean(0); side /= np.linalg.norm(side)   # toward her left
    fwd = np.array([-side[1], side[0]])                                # rotate 90 deg in the ground plane
    hips = W[:, 0][:, [0, 2]]
    m = hips[-15] - hips[15]
    print("%s  forward %+.2f  left %+.2f  (m over the clip)" % (f.split("/")[-1], m @ fwd, m @ side))

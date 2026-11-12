"""Pose kit: author a body pose from a few targets and solve the bones (pure Python, no dependencies).

Tool script prepared before the jam (Official Rules 7h). It holds no game content: no poses,
no animation, only the solver. Poses are authored after the start as small specs like

    {"hips":   {"pos": [0, 0, 82], "yaw": -35, "pitch": 12},
     "chest":  {"yaw": -60, "pitch": 20},
     "head":   {"yaw": 0, "pitch": -5},
     "hand_r": {"pos": [55, -10, 120], "pole": [-1, -1, -0.3], "blade": [0.5, 0, 0.85]},
     "foot_l": {"pos": [45, 18, 0], "yaw": 10},
     "foot_r": {"pos": [-40, -16, 0], "yaw": -60, "pitch": 25}}

Every position is [forward, left, up] in centimetres from the ground point under the character,
so a pose is written the way it is seen in a side-on picture. Angles are degrees: yaw turns to
the character's left, pitch leans forward (for a foot: heel up), roll tilts to the left.
hips/chest/head angles are absolute (0 = the reference stance), not relative to each other.

The skeleton comes from tools/pose/ue_dump_skeleton.py; a BoneMap names the bones of the body,
so any humanoid works. solve() returns parent-relative transforms for every bone, ready for
tools/pose/ue_write_anim.py.
"""
import json
import math

# ---------------------------------------------------------------------------------------------
# small vector and quaternion algebra (quaternions are (x, y, z, w); q_mul(a, b) applies b first)


def v_add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def v_sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def v_scale(a, s):
    return (a[0] * s, a[1] * s, a[2] * s)


def v_dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def v_cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def v_len(a):
    return math.sqrt(v_dot(a, a))


def v_norm(a, fallback=(0.0, 0.0, 1.0)):
    length = v_len(a)
    return v_scale(a, 1.0 / length) if length > 1e-9 else fallback


def v_reject(a, axis):
    """a with its component along the unit vector axis removed."""
    return v_sub(a, v_scale(axis, v_dot(a, axis)))


IDENTITY = (0.0, 0.0, 0.0, 1.0)


def q_mul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by,
            aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)


def q_conj(q):
    return (-q[0], -q[1], -q[2], q[3])


def q_norm(q):
    length = math.sqrt(sum(c * c for c in q))
    return tuple(c / length for c in q) if length > 1e-12 else IDENTITY


def q_rot(q, v):
    u = (q[0], q[1], q[2])
    t = v_scale(v_cross(u, v), 2.0)
    return v_add(v_add(v, v_scale(t, q[3])), v_cross(u, t))


def q_axis(axis, degrees):
    half = math.radians(degrees) * 0.5
    s = math.sin(half)
    n = v_norm(axis)
    return (n[0] * s, n[1] * s, n[2] * s, math.cos(half))


def q_from_basis(x, y, z):
    """Quaternion of the rotation whose matrix has the unit vectors x, y, z as columns."""
    m00, m10, m20 = x
    m01, m11, m21 = y
    m02, m12, m22 = z
    trace = m00 + m11 + m22
    if trace > 0.0:
        s = math.sqrt(trace + 1.0) * 2.0
        q = ((m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, 0.25 * s)
    elif m00 > m11 and m00 > m22:
        s = math.sqrt(1.0 + m00 - m11 - m22) * 2.0
        q = (0.25 * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s)
    elif m11 > m22:
        s = math.sqrt(1.0 + m11 - m00 - m22) * 2.0
        q = ((m01 + m10) / s, 0.25 * s, (m12 + m21) / s, (m02 - m20) / s)
    else:
        s = math.sqrt(1.0 + m22 - m00 - m11) * 2.0
        q = ((m02 + m20) / s, (m12 + m21) / s, 0.25 * s, (m10 - m01) / s)
    return q_norm(q)


def frame(primary, normal):
    """Right-angled basis from a direction and a second vector that fixes the twist around it."""
    x = v_norm(primary)
    z = v_norm(v_reject(normal, x), fallback=v_norm(v_cross(x, (0.3, 0.5, 0.8))))
    return x, v_cross(z, x), z


def q_between_frames(frame_from, frame_to):
    """Rotation that carries one basis onto another."""
    return q_mul(q_from_basis(*frame_to), q_conj(q_from_basis(*frame_from)))


def q_shortest(a, b):
    a, b = v_norm(a), v_norm(b)
    dot = max(-1.0, min(1.0, v_dot(a, b)))
    if dot < -0.999999:
        return q_axis(v_cross(a, (0.3, 0.5, 0.8)), 180.0)
    axis = v_cross(a, b)
    return q_norm((axis[0], axis[1], axis[2], 1.0 + dot))


def q_slerp(a, b, t):
    dot = sum(x * y for x, y in zip(a, b))
    if dot < 0.0:
        b, dot = tuple(-c for c in b), -dot
    if dot > 0.9995:
        return q_norm(tuple(x + (y - x) * t for x, y in zip(a, b)))
    theta = math.acos(dot)
    sa, sb = math.sin((1 - t) * theta) / math.sin(theta), math.sin(t * theta) / math.sin(theta)
    return tuple(x * sa + y * sb for x, y in zip(a, b))


# ---------------------------------------------------------------------------------------------


class BoneMap:
    """Names of the body's bones. The defaults are the Unreal mannequin's; pass others for another rig."""

    def __init__(self, **names):
        self.root = "root"
        self.pelvis = "pelvis"
        self.spine = ["spine_01", "spine_02", "spine_03", "spine_04", "spine_05"]
        self.neck = ["neck_01", "neck_02", "head"]  # the last entry is the head
        for side in "lr":
            setattr(self, "clavicle_" + side, "clavicle_" + side)
            setattr(self, "arm_" + side, ["upperarm_" + side, "lowerarm_" + side, "hand_" + side])
            setattr(self, "leg_" + side, ["thigh_" + side, "calf_" + side, "foot_" + side])
            setattr(self, "ball_" + side, "ball_" + side)
            setattr(self, "fingers_" + side, [[f"{finger}_0{i}_{side}" for i in (1, 2, 3)]
                                              for finger in ("index", "middle", "ring", "pinky")])
            setattr(self, "thumb_" + side, [f"thumb_0{i}_{side}" for i in (1, 2, 3)])
        for key, value in names.items():
            setattr(self, key, value)

    @classmethod
    def for_bones(cls, bone_names):
        """The default names, with the spine and neck chains cut to the bones this body really has
        (the classic Unreal mannequin and Rodin's rig have three spine bones and one neck bone)."""
        have = set(bone_names)
        bone_map = cls()
        bone_map.spine = [name for name in bone_map.spine if name in have]
        bone_map.neck = [name for name in bone_map.neck if name in have]
        return bone_map


class Skeleton:
    """A reference skeleton: bones in parent-before-child order with local reference transforms."""

    def __init__(self, bones, bone_map=None):
        self.names = [b["name"] for b in bones]
        self.index = {name: i for i, name in enumerate(self.names)}
        self.parent = [self.index.get(b["parent"], -1) for b in bones]
        self.ref_pos = [tuple(b["pos"]) for b in bones]
        self.ref_rot = [q_norm(tuple(b["rot"])) for b in bones]
        self.map = bone_map or BoneMap.for_bones(self.names)
        ref = self.forward(self.ref_pos, self.ref_rot)
        self.ref_gpos, self.ref_grot = ref
        m = self.map
        # The character's own axes, read from the reference stance rather than assumed.
        self.up = (0.0, 0.0, 1.0)
        left = v_sub(self.gpos_of(m.arm_l[2]), self.gpos_of(m.arm_r[2]))
        self.left = v_norm(v_reject(left, self.up))
        toes = v_sub(self.gpos_of(m.ball_l), self.gpos_of(m.leg_l[2]))
        self.fwd = v_norm(v_reject(v_reject(toes, self.up), self.left))
        self.ankle_height = self.gpos_of(m.leg_l[2])[2]

    @classmethod
    def load(cls, path, bone_map=None):
        with open(path, "r", encoding="utf-8") as handle:
            data = json.load(handle)
        return cls(data["bones"], bone_map)

    def gpos_of(self, name):
        return self.ref_gpos[self.index[name]]

    def hand_frame(self, side):
        """Reference-stance directions of a hand, in component space: (fingers, thumb side, palm normal).
        The palm normal comes from the hand's handedness, not from a guess about where the palm faces,
        so it is right for A-pose and T-pose bodies alike. (Added 2026-11-12, during the jam.)"""
        m = self.map
        fingers = getattr(m, "fingers_" + side)
        hand = self.gpos_of(getattr(m, "arm_" + side)[2])
        along = v_norm(v_sub(self.gpos_of(fingers[1][0]), hand))                              # wrist -> middle knuckle
        thumb_side = v_norm(v_sub(self.gpos_of(fingers[0][0]), self.gpos_of(fingers[3][0])))   # pinky -> index
        palm = v_norm(v_cross(thumb_side, along) if side == "r" else v_cross(along, thumb_side))
        thumb_side = v_norm(v_cross(along, palm) if side == "r" else v_cross(palm, along))
        return along, thumb_side, palm

    def grip(self, side, into_palm=3.0, along_fingers=7.5):
        """Where a held thing sits, in the hand bone's own space: (position, quaternion).
        The thing's +X runs out of the thumb side of the fist (a blade's length), +Z along the fingers
        (a blade's edge leads the knuckles)."""
        along, thumb_side, palm = self.hand_frame(side)
        hand = self.index[getattr(self.map, "arm_" + side)[2]]
        to_local = q_conj(self.ref_grot[hand])
        basis = q_from_basis(thumb_side, v_cross(along, thumb_side), along)
        position = q_rot(to_local, v_add(v_scale(along, along_fingers), v_scale(palm, into_palm)))
        return position, q_norm(q_mul(to_local, basis))

    def forward(self, local_pos, local_rot):
        """Component-space positions and rotations from parent-relative ones."""
        gpos, grot = [None] * len(self.names), [None] * len(self.names)
        for i, parent in enumerate(self.parent):
            if parent < 0:
                gpos[i], grot[i] = local_pos[i], local_rot[i]
            else:
                grot[i] = q_norm(q_mul(grot[parent], local_rot[i]))
                gpos[i] = v_add(gpos[parent], q_rot(grot[parent], local_pos[i]))
        return gpos, grot

    def world(self, fsu):
        """[forward, left, up] in cm -> component space."""
        return v_add(v_add(v_scale(self.fwd, fsu[0]), v_scale(self.left, fsu[1])), v_scale(self.up, fsu[2]))

    def turn(self, yaw=0.0, pitch=0.0, roll=0.0):
        """Rotation away from the reference stance: yaw to the left, then lean forward, then tilt left."""
        return q_mul(self._about(self.up, self.fwd, self.left, yaw),
                     q_mul(self._about(self.left, self.up, self.fwd, pitch),
                           self._about(self.fwd, self.up, self.left, roll)))

    @staticmethod
    def _about(axis, start, toward, degrees):
        """Rotation about axis that moves `start` toward `toward` for a positive angle."""
        q = q_axis(axis, degrees)
        return q if v_dot(q_rot(q_axis(axis, 90.0), start), toward) > 0 else q_conj(q)


class Solved:
    """The result of solve(): local transforms per bone, plus notes about anything that was clamped."""

    def __init__(self, skeleton, local_pos, local_rot, notes):
        self.skeleton, self.local_pos, self.local_rot, self.notes = skeleton, local_pos, local_rot, notes
        self.gpos, self.grot = skeleton.forward(local_pos, local_rot)

    def position(self, bone):
        """Component-space position of a bone, as [forward, left, up]."""
        p = self.gpos[self.skeleton.index[bone]]
        s = self.skeleton
        return [round(v_dot(p, s.fwd), 2), round(v_dot(p, s.left), 2), round(v_dot(p, s.up), 2)]

    def keys(self):
        """{bone: {"pos": [x, y, z], "rot": [x, y, z, w]}} for the animation writer."""
        return {name: {"pos": list(self.local_pos[i]), "rot": list(self.local_rot[i])}
                for i, name in enumerate(self.skeleton.names)}


def solve(skeleton, spec):
    """Solve one pose spec (see the module text) on a skeleton."""
    s, m, notes = skeleton, skeleton.map, []
    n = len(s.names)
    delta = [None] * n          # component-space rotation away from the reference, per bone that is set
    gpos = list(s.ref_gpos)     # filled as the body is built outwards from the hips
    index = s.index

    def set_children_positions(bone_index):
        """After a bone's delta is known, place its direct children."""
        for child in range(n):
            if s.parent[child] == bone_index:
                grot_parent = q_mul(delta[bone_index], s.ref_grot[bone_index])
                gpos[child] = v_add(gpos[bone_index], q_rot(grot_parent, s.ref_pos[child]))

    def angles(part):
        return s.turn(part.get("yaw", 0.0), part.get("pitch", 0.0), part.get("roll", 0.0))

    # --- root and hips
    root = index[m.root]
    root_spec = spec.get("root", {})
    delta[root] = s.turn(root_spec.get("yaw", 0.0))
    gpos[root] = s.world(root_spec.get("pos", [0, 0, 0]))
    hips_spec = spec.get("hips", {})
    pelvis = index[m.pelvis]
    q_hips = q_mul(delta[root], angles(hips_spec))
    delta[pelvis] = q_hips
    ref_hips = s.ref_gpos[pelvis]
    if "pos" in hips_spec:
        # the spec places the hip centre; keep the reference's small forward/back offset of the bone
        gpos[pelvis] = v_add(gpos[root], q_rot(delta[root], s.world(hips_spec["pos"])))
    else:
        gpos[pelvis] = v_add(gpos[root], q_rot(delta[root], ref_hips))
    set_children_positions(pelvis)

    # --- spine, neck, head: spread the turn between hips, chest and head along the chain
    q_chest = q_mul(delta[root], angles(spec["chest"])) if "chest" in spec else q_hips
    q_head = q_mul(delta[root], angles(spec["head"])) if "head" in spec else q_chest
    for chain, q_from, q_to in ((m.spine, q_hips, q_chest), (m.neck, q_chest, q_head)):
        for step, name in enumerate(chain):
            bone = index[name]
            delta[bone] = q_norm(q_slerp(q_from, q_to, (step + 1) / len(chain)))
            set_children_positions(bone)

    # --- limbs
    def limb(chain, target, pole_hint, default_pole, label):
        """Two-bone IK. Returns the rotation delta of the lower bone, for the hand or foot to follow."""
        a, b, c = (index[name] for name in chain)
        start = gpos[a]
        len1, len2 = v_len(s.ref_pos[b]), v_len(s.ref_pos[c])
        to_target = v_sub(target, start)
        reach = v_len(to_target)
        limit = len1 + len2
        if reach > limit:
            if reach - limit > 0.2:
                notes.append(f"{label}: target is {reach - limit:.1f} cm beyond reach; limb straightened")
            reach = limit
        reach = max(reach, abs(len1 - len2) + 0.01)
        direction = v_norm(to_target)
        end = v_add(start, v_scale(direction, reach))
        pole = v_norm(v_reject(pole_hint, direction), fallback=v_norm(v_reject(default_pole, direction)))
        along = (len1 * len1 - len2 * len2 + reach * reach) / (2.0 * reach)
        height = math.sqrt(max(len1 * len1 - along * along, 0.0))
        mid = v_add(v_add(start, v_scale(direction, along)), v_scale(pole, height))
        # reference geometry of the same limb; its bend plane is the joint's real hinge
        r_start, r_mid, r_end = s.ref_gpos[a], s.ref_gpos[b], s.ref_gpos[c]
        r_dir = v_norm(v_sub(r_end, r_start))
        r_bend = v_reject(v_sub(r_mid, r_start), r_dir)
        r_pole = v_norm(r_bend) if v_len(r_bend) > 0.02 * len1 else v_norm(v_reject(default_pole, r_dir))
        normal_ref, normal_new = v_cross(r_dir, r_pole), v_cross(direction, pole)
        delta[a] = q_between_frames(frame(v_sub(r_mid, r_start), normal_ref), frame(v_sub(mid, start), normal_new))
        delta[b] = q_between_frames(frame(v_sub(r_end, r_mid), normal_ref), frame(v_sub(end, mid), normal_new))
        gpos[b], gpos[c] = mid, end
        set_children_positions(a)
        gpos[b] = mid
        set_children_positions(b)
        gpos[c] = end
        return delta[b]

    back, down = v_scale(s.fwd, -1.0), v_scale(s.up, -1.0)
    for side, side_dir in (("l", s.left), ("r", v_scale(s.left, -1.0))):
        # legs first, so a planted foot never depends on the arms
        leg = getattr(m, "leg_" + side)
        foot_spec = spec.get("foot_" + side, {})
        foot, ball = index[leg[2]], index[getattr(m, "ball_" + side)]
        ref_ankle = s.ref_gpos[foot]
        ref_ground = (ref_ankle[0], ref_ankle[1], 0.0)
        ground = v_add(gpos[root], q_rot(delta[root], s.world(foot_spec["pos"]))) if "pos" in foot_spec \
            else v_add(gpos[root], q_rot(delta[root], ref_ground))
        q_yaw = q_mul(delta[root], s.turn(foot_spec.get("yaw", 0.0)))
        q_foot = q_mul(q_yaw, s._about(s.left, s.up, s.fwd, foot_spec.get("pitch", 0.0)))  # toes down, heel up
        ball_offset = v_sub(s.ref_gpos[ball], ref_ankle)          # ankle -> ball, reference stance
        ball_ground = v_add(v_add(ground, (0.0, 0.0, s.ankle_height)), q_rot(q_yaw, ball_offset))
        ankle = v_sub(ball_ground, q_rot(q_foot, ball_offset))    # heel lifts by pivoting on the ball
        knee_hint = q_rot(q_yaw, s.world(foot_spec["pole"])) if "pole" in foot_spec \
            else v_add(q_rot(q_yaw, s.fwd), v_scale(side_dir, 0.15))
        hip = index[leg[0]]
        untouched = not foot_spec and v_len(v_sub(gpos[hip], s.ref_gpos[hip])) < 0.05 \
            and v_len(v_sub(ankle, ref_ankle)) < 0.05
        if untouched:                  # nothing asked of this leg: keep the reference exactly
            for name in leg:
                delta[index[name]] = delta[pelvis]
                set_children_positions(index[name])
        else:
            limb(leg, ankle, knee_hint, s.fwd, "foot_" + side)
            delta[foot] = q_foot
        set_children_positions(foot)

        # shoulder: the clavicle follows a share of the reach, then the arm
        arm = getattr(m, "arm_" + side)
        hand_spec = spec.get("hand_" + side)
        clavicle = index[getattr(m, "clavicle_" + side)]
        parent_delta = delta[s.parent[clavicle]]
        delta[clavicle] = parent_delta
        set_children_positions(clavicle)
        hand = index[arm[2]]
        if hand_spec and "pos" in hand_spec:
            target = v_add(gpos[root], q_rot(delta[root], s.world(hand_spec["pos"])))
            shoulder = gpos[index[arm[0]]]
            lift = q_shortest(v_sub(shoulder, gpos[clavicle]), v_sub(target, gpos[clavicle]))
            delta[clavicle] = q_norm(q_mul(q_slerp(IDENTITY, lift, hand_spec.get("shrug", 0.15)), parent_delta))
            set_children_positions(clavicle)
            elbow_hint = q_rot(delta[root], s.world(hand_spec["pole"])) if "pole" in hand_spec \
                else v_add(v_add(back, down), v_scale(side_dir, 0.5))
            lower_delta = limb(arm, target, elbow_hint, v_add(back, down), "hand_" + side)
            ref_fingers, ref_thumb, ref_palm = s.hand_frame(side)
            if "blade" in hand_spec:
                # A held blade (or anything gripped in the fist) points along `blade`, out of the thumb side.
                # The fingers follow `fingers` if given, else the forearm, squared off against the blade.
                blade = v_norm(q_rot(delta[root], s.world(hand_spec["blade"])))
                wanted = q_rot(delta[root], s.world(hand_spec["fingers"])) if "fingers" in hand_spec                     else v_sub(gpos[hand], gpos[index[arm[1]]])
                fingers_dir = v_norm(v_reject(wanted, blade), fallback=v_norm(v_cross(blade, (0.3, 0.5, 0.8))))
                palm = v_cross(blade, fingers_dir) if side == "r" else v_cross(fingers_dir, blade)
                delta[hand] = q_between_frames(frame(ref_fingers, ref_palm), frame(fingers_dir, palm))
            elif "aim" in hand_spec:   # point the fingers along a direction, palm toward `palm` if given
                aim = q_rot(delta[root], s.world(hand_spec["aim"]))
                palm = q_rot(delta[root], s.world(hand_spec["palm"])) if "palm" in hand_spec                     else q_rot(lower_delta, ref_palm)
                delta[hand] = q_between_frames(frame(ref_fingers, ref_palm), frame(aim, palm))
            else:
                delta[hand] = lower_delta
        else:
            for name in arm:           # no target: the arm hangs as in the reference, carried by the chest
                bone = index[name]
                delta[bone] = delta[s.parent[bone]]
                set_children_positions(bone)
        set_children_positions(hand)

    # --- everything not set follows its parent rigidly; fingers may curl
    for bone in range(n):
        if delta[bone] is None:
            delta[bone] = delta[s.parent[bone]] if s.parent[bone] >= 0 else IDENTITY
    grot = [q_norm(q_mul(delta[i], s.ref_grot[i])) for i in range(n)]
    local_rot = [grot[i] if s.parent[i] < 0 else q_norm(q_mul(q_conj(grot[s.parent[i]]), grot[i])) for i in range(n)]
    local_pos = list(s.ref_pos)
    local_pos[root] = gpos[root]
    local_pos[pelvis] = q_rot(q_conj(grot[root]), v_sub(gpos[pelvis], gpos[root]))

    for side in "lr":
        curl = spec.get("fingers_" + side)
        if not curl:
            continue
        amount = {"fist": 1.0, "grip": 0.8, "relaxed": 0.3, "open": 0.0}.get(curl, curl if isinstance(curl, (int, float)) else 0.0)
        fingers = getattr(m, "fingers_" + side)
        hand = index[getattr(m, "arm_" + side)[2]]
        # the knuckle line (index -> pinky) is the hinge; curl toward the palm side
        hinge = v_norm(v_sub(s.ref_gpos[index[fingers[3][0]]], s.ref_gpos[index[fingers[0][0]]]))
        finger_dir = v_norm(v_sub(s.ref_gpos[index[fingers[1][1]]], s.ref_gpos[index[fingers[1][0]]]))
        palm = s.hand_frame(side)[2]
        sign = 1.0 if v_dot(q_rot(q_axis(hinge, 90.0), finger_dir), palm) > 0 else -1.0
        for finger in fingers:
            for joint, degrees in zip(finger, (75.0, 95.0, 70.0)):
                bone = index[joint]
                # express the reference-space hinge in the bone's parent space, then turn the local rotation
                hinge_local = q_rot(q_conj(s.ref_grot[s.parent[bone]]), hinge)
                local_rot[bone] = q_norm(q_mul(q_axis(hinge_local, sign * degrees * amount), s.ref_rot[bone]))
        thumb = getattr(m, "thumb_" + side)
        for joint, degrees in zip(thumb[1:], (35.0, 45.0)):
            bone = index[joint]
            hinge_local = q_rot(q_conj(s.ref_grot[s.parent[bone]]), v_cross(palm, hinge))
            local_rot[bone] = q_norm(q_mul(q_axis(hinge_local, -sign * degrees * amount), s.ref_rot[bone]))

    return Solved(s, local_pos, local_rot, notes)

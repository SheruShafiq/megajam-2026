# The background figures, fitted (claude-cast, Nov 13-14 night)

**Status: built, not in the engine, not played; proof sheet `npc_proof.jpg` sent to the human (no answer yet).** A tight skirt (the business suit) stretches in a kneel or crouch: a background figure seated or standing will not show it.
His word (via the lead, Nov 14 ~00:20): four background figures are enough; the bun woman, the pleated-skirt woman and
the stout-sweater man are not done (Meshy credits kept at 224).

## The bodies
| File | His Meshy model | Height | Skeleton to import onto | Fitted against (the clip donor) | Replaces |
|---|---|---|---|---|---|
| `npc_suitw_ue.glb` | 2 Female Business Suit | 1.68 | `SK_Wife_Skeleton` | `Handoff/anim/bodies/wife_ue.glb` | women of the gallery and crowd (the old woman's slot) |
| `npc_ponytail_ue.glb` | 1 Female Ponytail | 1.66 | `SK_Wife_Skeleton` | `wife_ue.glb` | women of the gallery and crowd |
| `npc_suitm_ue.glb` | 9 Male Three Piece Suit | 1.80 | `SK_Faceless_Skeleton` | `Handoff/anim/bodies/faceless_ue.glb` | men of the gallery and crowd (the faceless and old man's slots) |
| `npc_casual_ue.glb` | 7 Male Casual Shirt | 1.78 | `SK_Faceless_Skeleton` | `faceless_ue.glb` | men of the gallery and crowd |

Each: 60,000 triangles, the game's 68 bones, three maps at 2048 (4.5 to 5.1 MB), standing in a T. Import as the cast
was (`AsCharged/Scripts/install_bodies.py`, `NEW`: point at these files, the body folder `Wife` or `Faceless`, asset
names e.g. `SK_NpcSuitW`). Which figure takes which seat or place in the crowd is a placement choice for the driver;
mixing the four by seat is enough to stop the crowd looking cloned.

## Made so the donors' clips play right on them (the lesson from Axon, Nov 13 night)
- Fitted against the body whose clips they will play (the old wife's, the faceless'), not against a later fit.
- `scripts/cast_match_rest.py`: pelvis, spine, neck, head, legs and feet take the donor's rest orientation in the
  world (so the donor's clips do not tip them forward, bow the head or turn the shoes), and the forearms are rolled to
  stand to the hand as the donor's do (without it the wife's clips twisted the women's wrists 60 to 70 degrees).
- Weights: `scripts/cast_weights.py` (layers move together; hands untouched).
- **Their own relaxed hands: `grip_curls_npc.json`** (bodies `npc_suitw`, `npc_ponytail`, `npc_suitm`,
  `npc_casual`; `Rest_L/R`, same format as `Handoff/held/grip_curls.json`): write as one-frame `A_Grip_Rest_*` clips
  in each body's own folder (as `install_judge_hands.py` does). Do not give them the wife's or the faceless' curls:
  those fold toward hand-space -Y, the back of these hands.
- Measured: in the donor's rest pose with their own rest grips, every finger, thumb and wrist joint in range; the
  donor's own open-hand keys splay the little finger 14-29 degrees at the tip (a clip value; the rest grip covers it).
  Stress poses (kneel, crouch, arms overhead, trunk and head turned) hold.

## Redo or extend
`bash Handoff/characters_in/meshy_20261113/scripts/run_npc.sh <name> Handoff/anim/bodies/<wife|faceless>_ue.glb`
(needs `D:/t/gen/cast1113/npc/<name>/base.glb` and its Meshy rig), then `cast_hand_check.py --emit` for the rest
grips. Hands are measured by `scripts/cast_hand_measure.py` (checked against this session's hand readings of Clyde and
the judge: within 2 to 5 mm).

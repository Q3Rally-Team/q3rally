# Car damage

What a car looks like as it takes damage, and what is left when it explodes.

## Scratches, dents, soot (by health)

No models: the car dirt pass of the GL2 renderer (`RF_CARDIRT`,
`glsl/cardirt_fp.glsl`) draws it on the body. cgame sets
`refEntity_t.damage[0]` (`CG_CarDamage` / `CG_CarDamageApply` in
`cg_cardirt.c`):

| damage | what shows |
|---|---|
| 0 | nothing (full health) |
| 0 .. 1 | scratches, then dents and chipped paint where cars get hit (ends, sides, low down), cracked glass near the hits, from about half health soot at the engine bay and the wheel arches |
| 1 .. 2 | burnt out: charred paint with rust (the wreck, 2) |

`damage[1]` is a seed, so no two cars are damaged alike. The health comes
from the player state for your own car and from `entityState.time2` for the
others (`BG_PackCarHealth`, bits 16–23 next to the engine sound state); a
dead car is at 1. `cg_carDamageDebug 0..2` (cheat) overrides it for every
car, to look at the levels.

## Exploding: panels fly off, the wreck stays

`make_wrecks.py` cuts every car's `body.md3` into

- `wreck/hood.md3`, `boot.md3`, `bumper_f.md3`, `bumper_r.md3`,
  `door_l.md3`, `door_r.md3`: the panels, each centred, with a
  `tag_origin` where it sat on the car. They keep the body's surface names,
  so the car's skin (the Paintshop livery) goes on them.
- `wreck/wreck.md3`: the body without them.
- `wreck/wreck_inner.md3`: the panels again, pushed into the car, one
  charred shader (`models/wrecks/charred`, `scripts/wrecks.shader`): what
  you see through the holes.

On `EV_GIB_PLAYER` cgame calls `CG_CarWreck` (`cg_effects.c`) after the
usual explosion and wheel gibs: the panels fly off, tumbling, a little
charred (damage 1.15); the wreck (damage 2) drops where the car was, rests
on its sills, glows and smokes black for a few seconds, then grey, and
sinks into the ground after 14 s. A car without a `wreck` folder explodes as
before. `cg_gibs 0` turns it off.

Panels are picked by where a triangle is and which way it faces (model
space: x forward, y left, z up); interior, glass, lights, underbody, the
driver and the plate never become panels. Rerun after a car's body changes:

    python3 tools/carbuild/damage/make_wrecks.py [car ...]

Needs numpy and Pillow.

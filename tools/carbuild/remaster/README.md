# Remastering low-poly cars

`remaster.py` gives a low-poly car body more detail without remodelling it.

    python3 tools/carbuild/remaster/remaster.py <car> [...]
    python3 tools/carbuild/build_showroom_snow.py      # the menu's snow cover follows the body

It keeps the original as `/tmp/<car>_body_orig.md3` and always starts from
that copy when run again in the same session. To start from the repo, check
out the body first. Needs numpy and shapely (2.1 or later).

## What it does

1. **Smoother body.** Every triangle is split in four, twice. New points on an
   edge lie on the curve the faces' normals describe (PN triangles), so
   rounded panels get rounder. Where faces meet at 40° or more (spoiler
   edges, sills, light recesses) and along open edges the split is straight,
   so those stay crisp. Shading normals are recomputed within the same angle.
2. **Round wheel arches.** Around each `tag_wheel*` the outer side of the
   body is cut along a true circle that takes in the old, polygonal opening
   (found from the old liner, `*well*` surfaces, or else by looking out from
   the hub, round and level, to the first bit of outer body side; old liner
   faces inside the new arch are removed).
   The centre sits a little below the hub, so there is more room beside the
   tyre than above it, as on real cars. The arch liner is built again as a
   round tube from the cut edge inwards and closed by a wall (into the car's
   `*well*` surface, or the new surface `b_liner`, shader
   `models/carparts/liner`). Positions,
   texture coordinates and normals on the cut come from the old triangles,
   so every skin and Paintshop paint still fits.
3. **Parts** (`parts.py`, set per car in `PARTS`):
   - door mirrors: a rounded housing on a stalk on each door, part of the
     painted body surface (coloured like the door behind it), glass on the
     new surface `b_mirror`
   - exhaust tips: chrome (`b_exhaust`) with a sooty inside (`b_exhaust_in`),
     placed at fixed points or at `tag_turbo`, sticking out of the body
     behind it

   The new surfaces carry their shaders (`scripts/carparts.shader`) and are
   added to every skin of the car. The renderers also fall back to an md3
   surface's own shader when a skin does not name the surface.

## Cars

| car | triangles | done |
|---|---|---|
| alpine | 602 → 11,432 | arches, smoothing, mirrors, twin exhaust |
| mini | 640 → 11,581 | arches, smoothing, mirrors, single exhaust |
| viper | 808 → 13,242 | arches, smoothing, twin exhaust (has mirrors) |
| murcielago | 514 → 8,976 | arches, smoothing (has mirrors and tailpipes) |
| roadster | 973 → 18,286 | arches, smoothing, mirrors, twin exhaust |
| gremlin | 260 → 5,783 | arches, smoothing, mirrors, single exhaust, wider track |
| slingshot | 466 → 9,772 | arches, smoothing, mirrors, twin exhaust |
| gravelord | 647 → 11,718 | front arches (the rear wheels sit behind skirts), smoothing, mirrors, single exhaust |
| sidepipe | 630 → 11,176 | smoothing, mirrors (its flared arches are the design; has side pipes) |
| raptor | 566 → 10,152 | smoothing, mirrors (its riveted flares are the design; has an exhaust) |
| macdaddy | 604 → 10,104 | smoothing, twin exhaust (its half-moon arches are already round) |
| reaper | 498 → 7,968 | smoothing (open wheels, no arches) |

`TRACK` in `remaster.py` moves a car's wheels further out (the tags only:
the physics use `WHEEL_RIGHT` for every car).

Cars and axles whose arches stay as they are: `NO_ARCHES` and
`NO_ARCHES_AXLE` in `remaster.py`. Cars made before the opening search also
looked level from the hub, and before the clean-ups round the arch (old
liner faces whose middle is inside the new arch, the body side's inward lip,
one layer of body side along the liner's edge), are in `NO_SCAN`, so they
rebuild the same.

The wrecks (`tools/carbuild/damage/make_wrecks.py`) and the menu snow cover
are made again from the new bodies.

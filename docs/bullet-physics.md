# Bullet physics for map objects

`rally_scripted_object` props and the Autoball ball run on Bullet 3.25
(`engine/code/server/sv_rally_physics.cpp`, game side in
`g_rally_scripted_objects.c`, switch: `g_scriptedObjectBullet`, default 1).
Cars are **not** Bullet bodies: car physics is untouched. A car hitting a
prop is resolved by the game (`G_ScriptedObject_VehicleImpact` /
`SV_RallyPhysics_ApplyVehicleContact`); Bullet then moves the prop.

## World

- The Bullet world is built when the first body is created (first prop or
  the Autoball). Maps without either skip it: no load time (about 100 ms on
  Riviera with 27,700 brush hulls) and no Bullet query per trace.
- Static world: every solid world brush becomes a convex hull (one compound
  body); patches become a triangle mesh. Brush planes are taken as facing
  outwards, as they always do in a BSP (the old guess from the bounding box
  centre dropped brushes such as corner tetrahedra). Inline brush models (doors,
  platforms) are not in Bullet: props pass through movers.
- Fixed step 120 Hz, at most 12 steps per server frame, 20 solver
  iterations, split impulse.
- Traces (weapons, cars) against props go through Bullet
  (`SV_RallyPhysics_Trace`, called from `SV_Trace`) and are merged with the
  stock result like any entity: the closer hit wins, `startsolid` and
  `allsolid` of both are kept.
- Bullet's sweeps ignore a body the query starts in. A contact test at the
  start (and end) fills in `startsolid`/`allsolid` for shots, missiles, prop
  and spawn traces. Car movement traces (a client as pass entity, no
  `CONTENTS_CORPSE` in the mask) are left out on purpose: a car a prop was
  pushed into must drive out instead of getting stuck. For them Bullet's own
  sweep stays as it was (it reports a start overlap only sometimes).

## Scale

Bullet's tolerances are tuned for metre-sized objects (contact breaking
threshold 0.02, collision margin 0.04, restitution velocity threshold 0.2).
Simulated directly in game units, a 20-unit crate is "20 m" for Bullet and
those tolerances become fractions of a millimetre. Contacts were dropped and
re-made every step, so stacks fell over, bales crept down slopes and boxes
sank about one unit into the floor while sliding.

Bullet therefore runs at 1/32 scale (`RALLY_PHYSICS_SCALE`): 1 Bullet unit =
32 game units. Every conversion is in `sv_rally_physics.cpp`
(`VectorToBullet`/`VectorFromBullet` for positions, velocities and impulses;
`DirToBullet`/`DirFromBullet` for normals and angular velocity). Rolling and
spinning friction have a length in them and are scaled too. The game side
and the trap interface still work in game units.

## Shapes and margins

| Shape | Used for | Margin |
|---|---|---|
| box | `.script` templates (`mins`/`maxs`) | 0.32 units, inside the box |
| convex hull | props with a `model` key | 1.28 units; the hull is shrunk by the margin first (`btConvexHullComputer`), so the surface stays on the model; only hull vertices are kept |
| sphere | Autoball | radius |
| world brushes | static world | 1.28 units (less for thin brushes); planes moved in by the margin, so the surface is the brush |
| patches | static world | 0.16 units |

## Sleeping, CCD, network

- A body sleeps when its whole island stays below 8 units/s and 17 deg/s for
  2 s. A sleeping body is not copied into its entity: snapshots carry
  nothing for props at rest. In the prop test box with 100 objects, the
  idle packet size went from about 1890 to about 205 bytes.
- Removing or teleporting a body wakes whatever touches it (stacks fall).
- CCD starts only when a body moves more than its thinnest side per step.
  Below that it cannot tunnel through anything. Above it Bullet's predictive
  contacts are used, and those have no restitution (a thin tyre hitting the
  floor at 960 units/s barely bounces).

## Measured (prop physics lab, before -> after the scale change)

| Case | Before | After |
|---|---|---|
| 6 crates stacked | collapses | stands (keeps a slight sway, does not sleep) |
| 5 tyres stacked | collapses | stands (sleeps after about 9 s, or keeps a slight sway) |
| 3 bales stacked | stands, sleeps after 3 s | stands, sleeps after 10-15 s |
| round bale (hull) | rolls away, never sleeps | stands, sleeps after 2 s |
| bale on a 15 degree slope | creeps, never sleeps | sleeps after 2 s |
| crate sliding over a floor seam | sinks 0.6..1.1 units | -0.3..+0.9 units |
| crate on a corner tetrahedron | falls through (brush missing) | rests on it |
| 4-unit wall at 3000-6000 units/s | no tunnelling | no tunnelling |
| Autoball kick and bounces | | same heights, speeds within 2% |
| step time, 40 bodies | 1.33 ms per server frame | 1.24 ms |

## Spawning

`DropToFloor` used to trace down from the placed origin. An object placed a
little into the floor started inside the brush, the trace did not stop at
the surface and the prop ended up below the world. It now starts again from
above the object, or leaves it where it was placed.

## Ideas not done yet

- Car traces starting inside a prop: Bullet's sweep is inconsistent there
  (sometimes blocked at 0, sometimes free). A deliberate rule for cars
  would need its own driving tests.
- Rolling friction is scaled so tuned values (Autoball, Funland bumper cars)
  behave as before. The template default (0.1) therefore stays as weak as it
  was; a higher default would let stacks settle sooner.

- 240 Hz steps: tall stacks also go to sleep; costs about twice the step time
  while bodies are awake.
- Cylinder and cone shapes for barrels, tyres, round bales and cones, so they
  roll (the box templates cannot).
- Internal-edge handling (`btAdjustInternalEdgeContacts`) for patch meshes:
  props sliding over curved terrain can catch on triangle edges.
- Kinematic proxies for cars, so props that move into a parked car collide
  with its real shape (today they stop at the car's bounding box).

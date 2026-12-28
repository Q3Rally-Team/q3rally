# End-screen replay

The moment that decided the match plays again behind the end screen, in a
loop, for everyone on the server at the same time.

| Mode | The moment | The camera |
|---|---|---|
| Racing, Sprint, Drag, team races, Ghost Race | the winner crossing the line | TV cameras on the winner |
| Elimination | the end of the race (the last knockout) | TV cameras on the winner |
| Derby, Last Car Standing, Hot Potato | the last car blown up | TV cameras on that car, then they stay on the wreck |
| Autoball | the last goal | the sideline and goal cameras on the ball |
| CTF and other capture modes | the last capture | TV cameras on the car that scored |
| Deathmatch and the rest | the last frag | TV cameras on the car hit |
| nothing of these | the last 18 seconds | TV cameras on the leader |

A run shows 14 seconds before the moment and up to 4 after it (until the
match ended). A second of black separates two runs.

Server setting: `g_endReplay 1` (default); `0` turns it off.

The whole match is also recorded on each player's machine; R on the end screen
keeps it ([match replays](demo-player.md#match-replays)).

## How it works

`game/g_replay.c`: every 50 ms the server keeps the `entityState_t` of what it
sends of the cars, missiles, the events worth seeing and the props that move,
in a ring of 30 seconds (at most 24576 states; with many cars the ring gets
shorter). At the intermission it spawns copies of those entities and moves
them through the window, between the kept frames by interpolation. The real
missiles and props are hidden meanwhile; the cars already are.

- The copies carry `EF_REPLAY` (`0x40000`, within the 19 bits of `eFlags`
  that go out), `SVF_BROADCAST` and no `solid`, and run no game code
  (`G_RunFrame`, movers).
- Events: only `BG_ReplayEvent` ones are kept and fired (impacts, explosions,
  wrecks, glass, weapons fire), none that touch the HUD or the score
  (obituaries, pickups, announcers). Each player event of a copy gets the
  copy's own sequence bits, so it fires once a run and none from before
  the window plays at its start.
- Times on the clock (trajectories) move to the time they are shown.
- A blown-up car is `ET_INVISIBLE` with its gib event; that is kept too.
- Hot Potato: the copy carrying the bomb has the fuse left in
  `otherEntityNum2` (1/10 s, plus one).

`CS_REPLAY` tells cgame `loopStart length moment focus kind`: the level time a
run starts, its length and the moment in it in ms, the copy in focus and the
kind (`REPLAY_KIND_*`). `cgame/cg_replay.c` films the copy in focus with the TV
cameras (`CG_TVCam_Track`, cg_view.c), clears the local entities (the last
run's wrecks and debris) for every run and draws the fade. A copy's wheels,
brake and reverse lights come from the copy itself (`CG_CarStateEntity`).

Tests: `python -m pytest tests/test_end_replay.py`.

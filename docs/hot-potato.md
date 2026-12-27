# Hot Potato

Game type 10 (`GT_HOTPOTATO`), entity and arena name `hotpotato`.

## Rules

- One car carries a bomb. It gets rid of it only by **ramming** another car.
  Any hard hit between the carrier and another car passes it on, whoever
  rammed whom. A hit counts from a change of speed of 25 units/s for the
  lighter car (a touch stays under 10).
- The new carrier can't hand the bomb straight back to the one it came from
  for 2 seconds.
- The fuse goes on burning across a pass. When it runs out, the carrier
  blows up and is out; every other car still in scores a point.
- The first bomb comes 3 seconds after the start, every next one 4 seconds
  after a blast, each time to a random car still in.
- **Fuse:** 5 seconds for every car still in when the bomb is handed out, but
  never less than 20 seconds. Eight cars: 40 s, seven: 35 s, five: 25 s, four
  and fewer: 20 s.
- The last car left wins. The ranking follows the order the cars went out.
- Cars take no damage except from the bomb and the map (lava, slime, hurt
  triggers, crushers, a car stuck on its roof).
- No weapons: only NOS pickups stay on the map. `g_hotPotatoWeapons 1` brings
  the weapons back.
- No fuel use: the tank stays full whatever `g_useFuel` says, since an
  eight-car round would run dry (`BG_GametypeUsesFuel`).
- On the Autoball arenas the ball is left out.

## Bomb shield

Up to `g_hotPotatoShields` times a match (2 by default) a bomb shield appears
on the map: a glassy bubble with a crossed-out bomb in it. It lands at a
random moment on one of the map's deathmatch spawn points, preferably one
well away from every car, so no map needs a new entity.

- The car that takes it can't get the bomb for `g_hotPotatoShieldTime`
  seconds (20): a ram doesn't pass the bomb to it, and a new bomb never goes
  to it (unless every car still in has a shield).
- The carrier can't take it.
- Which bombs bring a shield is drawn when the match starts, among the bombs
  that go to three or more cars: the last duel never gets one, and a shield
  still waiting on the map goes when only two cars are left.
- It appears between two seconds into a bomb and six seconds before that
  bomb goes off.
- A shielded car wears a cyan shell, which blinks in its last three
  seconds. Its driver sees the time left in the fuse panel (cyan bar).
- Bots go for a shield when the carrier isn't right on them, and a bot with
  the bomb hunts the nearest car without one.

## Mutators

- Random fuse (`g_hotPotatoRandomFuse 1`, "Random Fuse" in the start server
  menu): every bomb gets a fuse of 15 to 25 seconds
  (`g_hotPotatoRandomFuseMin` / `Max`) instead of the fuse per car.

## Settings

| Cvar | Default | |
|---|---|---|
| `g_hotPotatoFusePerCar` | 5 | seconds of fuse per car still in |
| `g_hotPotatoMinFuse` | 20 | the shortest fuse, in seconds |
| `g_hotPotatoWeapons` | 0 | 1 = weapons on the map (next map) |
| `g_hotPotatoRandomFuse` | 0 | 1 = a random fuse for every bomb (mutator) |
| `g_hotPotatoRandomFuseMin` | 15 | its shortest, in seconds |
| `g_hotPotatoRandomFuseMax` | 25 | its longest, in seconds |
| `g_hotPotatoShields` | 2 | bomb shields a match, 0 to 4 ("Bomb Shields" in the menu) |
| `g_hotPotatoShieldTime` | 20 | seconds a shield keeps the bomb away |
| `g_derbyMinPlayers` | 2 | cars needed to start, as in Derby and LCS |
| `timelimit` | 10 | as in the other modes |

Server config: `q3r_hotpotato.cfg`; Hot Potato is also in
`server_mixed_combat_rotation.cfg`. Matches are reported to the Ladder
(service 1.0.19 or newer). The Ladder keeps a Hot Potato survival board
(blasts survived) and a career card with wins, completed rounds and bomb
passes.

## Maps

Every map whose `.arena` type lists `q3r_hotpotato`: the deathmatch maps, the
Derby and LCS arenas and the three Autoball arenas (Sundown Stadium, Rooftop
Arena, Cooling Tower). A map needs no special entities: deathmatch spawn
points are enough.

## HUD

- The mode card shows the cars left, your score, who has the bomb and how long
  the fuse has left; the "Still in" list marks the carrier with BOMB.
- At the top of the screen: the fuse, big and red with "YOU HAVE THE BOMB" for
  the carrier.
- Toasts for every new bomb and every pass.
- Corner brackets round the carrier's car, with its distance.
- A bomb with a burning fuse floats over the carrier's car, in a red glow that
  pulses faster as the fuse runs down.
- The fuse ticks: the carrier hears every second, everyone hears the last five
  seconds twice a second. Getting the bomb sounds an alarm.

## Bots

With the bomb, a bot hunts the nearest car without a shield. Without it, a bot
goes for a bomb shield on the map unless the carrier is right on it, flees
from the carrier into open floor (it weighs open floor ahead, the way back to
the middle and the way away from the carrier, so it doesn't end up pinned at
the wall), and roams once the carrier is far away or while it is shielded.

## Code

- `game/g_hotpotato.c`: bomb, fuse, passing, damage and item rules.
  `CS_HOTPOTATO` (shares the `CS_KOTHSTATUS` slot) holds
  `"carrier fuseEnd round fuseLength shieldOut"` and four `"client
  shieldEnd"` pairs (client -1: unused).
- `BG_GametypeIsLastStanding()`: Derby, LCS and Hot Potato share the race
  start, the survival ranking and spectating once out.
- `cgame/cg_hotpotato.c`: toasts, fuse display, brackets, bomb model, sounds,
  the shield's shell and the pickup's glow.
- `game/ai_dmnet.c`, `Bot_HotPotatoThink`: the bots.
- Assets: `tools/hotpotato/make_hotpotato_assets.py` makes
  `models/hotpotato/bomb.md3` and the shield pickup `shield.md3` with their
  textures and
  `sound/feedback/potato_tick.wav` and `potato_alarm.wav`. The shaders are in
  `scripts/q3r_hotpotato.shader`.
- Profile: `hotPotatoWins`, `hotPotatoCompleted`, `hotPotatoPasses`. Wins
  count for the Last One Standing achievement; passes have their own,
  Bomb Passes (category 22): Hot Hands 1, Not It! 25, Quick Release 100,
  Fuse Dodger 250, Bomb Courier 500, Potato Juggler 1,000, Detonation
  Dealer 2,500, Master of the Fuse 5,000. Medals
  `menu/achievements/medal_hotpotato_*`, Paintshop sticker `ach_hotpotato`.
- Ladder: each player in the match report carries `hotPotatoPasses` (the
  bombs that car rammed on, `gclient_t.potatoPasses`) and `survivalMs`; the
  profile snapshot carries the three career fields. The service files the
  mode as survival (`ladder_service/php_webservice/index.php`).

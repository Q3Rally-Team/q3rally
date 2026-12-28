# The in-game HUD of v0.9

For controls and the player overview, see the [HUD section of the game manual](q3rally_manual.html#hud).

The HUD follows the menus: dark panels with a 1px line and an orange top
edge, the menu fonts, and the centre of the screen left to the race. Each
module sits in the same corner in every game mode; only the content of the
mode card and the standings changes.

| Where | What |
|---|---|
| top left | mode card: place, lap, lap and best time, gap to the car ahead (or the lead) |
| top right | standings: up to six rows around your place |
| top centre | rear view, below it the notification lane (pickups, rewards, achievements, rank, messages) |
| bottom left | jukebox (one line, opened for 15 s on a change of track), the car: integrity, armor, trunk items and weapons |
| bottom right | minimap, slipstream (while active), cockpit: speed, gear, revs, NOS, fuel |

## Design and code

- The design is a set of 1600x900 pages, one per game mode, written by
  `tools/ui_webstyle/hud_design/gen.py` (also the Design canvas "Q3Rally HUD –
  Entwurf v0.9"). `measure_hud_design.py` measures a page in Chrome into
  `tests/fixtures/hud_*_layout.json`.
- `engine/code/cgame/cg_hud_modernlayout.c` lays the modules out in design
  pixels (900 to the screen height) the way Chrome lays out the page;
  `tests/test_native_hud_race.py` holds it against the measurements (0.5 px).
- `engine/code/cgame/cg_hud_modern.c` fills it from the game and draws it,
  scaled by the screen height. The corners follow the screen edges, so 4:3
  and ultrawide keep the same distances from the edges.
- The icons are drawn by Chrome from the design's SVG (also the weapons:
  `hud_gun`, `hud_mine`, `hud_smoke`)
  (`build_hud_icons.py` → `baseq3r/menu/art/hud_*.png`).
- The menu fonts have extra atlas sizes for the HUD (up to 4K) and an em dash;
  the italic face carries lowercase too ("1,252 m").

## Game modes

| Mode | v0.9 HUD |
|---|---|
| Race | yes |
| Sprint | yes: the way to the finish instead of the lap, a progress bar with the checkpoints (ticks up to 12), total time |
| Ghost Race | yes: the gap to the ghost at the last checkpoint instead of the place (blue ahead, orange behind), the ghost and its lap in the card; at the right the splits of the lap (sector time and how it went against the ghost) and the sector you are in |
| Team Racing | yes: the race with "YOUR TEAM" in the card, the teams' average time over the order ("--" until the first car is home) and a square in the team colour before every driver |
| Racing DM, Team Racing DM | yes: SCORE (frags) in the card instead of the gap, the car's card 330px wide with FRONT and REAR weapon (ammo, name) before the items, a kill feed of the last three kills (6 s) under the order; in teams the frags in the team cells |
| Elimination | yes: place among those still in, LEFT x/y, NEXT OUT (who is last now, how many are through the lap that decides), total time; "Still in" with SAFE/DANGER and the drivers out under it; a big message when someone is out; weapons and kill feed with g_eliminationWeapons |
| Last Car Standing | yes: LEFT x / y and SCORE, match time and the leader; "Still in" with everyone's integrity as a bar (in percent, orange when low), those out under it, the latest out first, with the match time they went out at ("OUT 1:12"); weapons and kill feed; a big message when someone is out |
| Derby | yes: SCORE and NO RAM (time left to ram someone), the car from above with the zones that took the hits (OK / WORN / CRITICAL, the zone just hit blinks, front up as drawn); "Derby order" with everyone's integrity; a big message when someone is out; a notification for each hit you deal ("Rear hit on Josh", the damage, RAM BONUS when fuel or NOS came with it: the server's `derbyHit`, at most every 300 ms, hits on the same car add up) |
| Deathmatch | yes: frags against the frag limit and the rank ("=3rd" when tied), time left (or played) and the leader; "Frag order" from the scores; weapons and kill feed |
| Team Deathmatch | yes: your team in its colour and your frags, the clock and the frag limit; "Team frag order" with the teams' frags over it and team squares; weapons and kill feed |
| Capture the Flag, Four team CTF | yes: your team in its colour, a line per flag (AT BASE, CARRIED with the carrier when in sight, DROPPED with the time until it returns), the clock; "CTF order" with the teams' captures over it, every driver's captures and team squares; weapons and kill feed |
| Domination | yes: a tile per control point in its owner's colour, CAPTURING with how far (the server sends it while the car is on the point) or the points your team holds, your team and the clock; "Domination order" with the teams' score over it and team squares; markers for the points in the scene (letter, owner, distance; `cg_sigilLocator`); weapons and kill feed |
| King of the Hill | yes: who holds the hill (icon and team in its colour), what goes on there (CAPTURING with how far, CONTESTED, HOLDING, HILL EMPTY) with each team's players on the hill ("2 v 1", red v blue), the next respawn wave and the clock; "KOTH driver order" with the teams' points over it and team squares; weapons and kill feed |
| Autoball | yes: a score bug at the top centre in place of the rear view (RED score, the clock over the state: TIME LEFT, KICK-OFF, GOAL, OVERTIME, BLUE score); your team, the ball (in whose half, how far), your goals and your team's possession (the team of the last touch while the ball is in play, counted from when you joined); "Autoball order" by goals; the goal as a big message ("BLUE SCORES!", scorer and speed); the ball marker out of view clear of the panels (`cg_autoballIndicator`) |
| Drag | yes: the time slip in the card (reaction, 60 ft, 330 ft and 1/8 mile taken by the client from where the car stood staged, the 1/4 mile ET and the trap speed from the server; FOUL, DNF), "YOU" and the lane; "Duel · Heat 2/3" with the lanes L/R and each ET; the tree under it (PRE, STAGE, three ambers, GO per lane, red after a false start); a tachometer across the bottom in place of minimap and cockpit: RPM, the launch window and what to do (WAIT FOR GREEN, SELECT FIRST, SHIFT UP, OVER-REV), gear and speed, 40 segments with the launch window in blue and the rev limit in orange; a "Heat 2 of 3" notification with the score of the match |

The gaps in the race order come from the checkpoints (`cg_race_gap.c`,
tested in `tests/test_race_gap.py`): at the last checkpoint both drivers
have crossed, growing while the one ahead is past the next one. The order
itself is the server's (by the way still to go); where the two disagree
right after an overtake, a place is shown no closer than the one ahead.

All game modes have the new HUD, and it is the only one: the old HUD
(`cg_hudStyle`, the bottom strip, the old scoreboard and end screens, the
old Derby panel) is gone. The HUD toggles (`cg_hudShowTimes`,
`cg_hudShowLaps`, `cg_hudShowPosition`, `cg_hudShowOpponentList`,
`cg_hudShowDerbyList`, `cg_hudShowSlipstream`, `cg_drawRearView`,
`cg_drawMMap`, `cg_drawStatus`, `cg_checkpointArrowMode`) work as before; `cg_mmap_size` scales the
minimap, `cg_mmap_fov` its zoom.

The minimap (on by default) looks straight down from 2800 units above the
car, about 3200 units across at `cg_mmap_fov 60`. Under a solid roof (a
bridge, a tunnel, an indoor arena) the camera drops just under it, at once,
and the field of view widens (up to 120) to show about as much; after the
roof it rises again within 0.4 s. North (+y) is up; `cg_mmap_rotate 1`
("Rotation: With car" in the HUD options) turns the map with the car. Over
the picture: an orange arrow for the car, a dot for every other driver the
snapshot has (in their team's colour in team modes), pinned smaller to the
edge when off the map. Drivers out of sight of the server's PVS are not
sent, so they are not shown.

The weather strip sits over the cockpit (over the slipstream strip when
both show), drawn like it: label, value and bar. RAIN or SNOW while it
falls on the car, WET TRACK or SNOW ON TRACK while the ground still is,
each with the grip the weather takes from the surface under the car
("-12% GRIP"; the bar is full at 60 %); blue for rain, white for snow. A
minute before a shower: FORECAST with "RAIN IN 45 S" and a bar filling up.
Hidden in the drag tachometer, while dead and for observers.

In these modes the big messages in the middle are in the menu fonts too
(the `Meldungen.dc.html` board): the countdown ("3", "2", "1", "GO!" in the
accent), WRONG WAY, and every centerprint (also target_print) with its first
line big and the next ones in small capitals under it. One at a time:
countdown before wrong way before a centerprint. A spectator gets a panel at
the bottom in the middle: the view (following, track camera, free camera)
and whom it shows. FIRE goes to the next driver, the rear attack key
(`+button12`, default KP INS, shown in the panel) to the next view:
follow, track cameras, free camera, follow. A driver who has finished skips
the free camera.

## Chat

In every mode with the new HUD the chat is drawn under the mode's card at
the top left (the Deathmatch board of the design): a dark line a message,
up to four, the oldest at the top. The name is bold in the accent, for team
chat in your team's colour and for a private message (`tell`) in violet;
the message in light grey. A message wider than 460px breaks once at a
space, the rest cut with "…". A message stays 8 s, the last second fading.
It also shows while you are dead or watching (in the same place) but not
over the TAB table, the end screen or the intro camera.

What the server prints ("Jim connected", "Player called a vote.", "Vote
passed.") and deaths in modes without the kill feed ("Player killed
himself.") are lines in the same stack: no name, the text in grey
(#b3b3b3), the same 8 s (`CG_ModernHUD_Notice`; canvas board "Chat:
Systemzeilen ohne Label"). Deaths in the modes with the kill feed are only
there. A print of more than two lines (a listing) stays in the notify
lines.

While the HUD shows a message it goes into the console with
`[skipnotify]`, so the engine's notify lines at the top left do not show it
twice; otherwise (TAB, end screen, `cg_drawStatus 0`) it
prints as before. Code: `CG_ModernHUD_Chat` (cg_servercmds.c
"chat"/"tchat"), `MH_Chat` in cg_hud_modernlayout.c, `CG_ModernHUD_DrawChat`
(cg_draw.c).

The line you type (messagemode, messagemode2, messagemode3/4 for `tell`) is
drawn under the chat in the same style: a darker box as wide as the chat
(460px), a 3px bar at the left and the label in the mode's colour ("SAY" in
the accent, "TEAM" in your team's colour, "TO SAM" in violet), the text in
white and a blinking caret in the accent. A text too long for the box
scrolls so the caret stays in view. While you type, the last messages stay
and do not fade.

The engine knows the line, the cgame draws it: while the HUD shows the chat
the cgame sets `cg_hudChatInput 1`, and the engine (client/cl_console.c)
then leaves out its "say:" line and puts what is typed into the read-only
cvar `cl_chatInput` ("<mode> <client> <cursor> <text>", mode 0 say, 1 team,
2 tell). Whether the line is open the cgame takes from the key catcher
(`KEYCATCH_MESSAGE`). An older engine never sets `cl_chatInput` and keeps
drawing its own line; an older cgame never sets `cg_hudChatInput`.

## End screens

The race (Racing) ends on its own screen in the intermission (the
`EndRacing.dc.html` board), in place of the scoreboard; TAB shows the
scoreboard while held.

- At the left: your place ("P2 / 8"), your time and the gap to the winner,
  best lap, top speed, places gained (from the grid), average lap, and your
  laps as bars: what each lost to your best one (the last twelve).
- In the middle: the podium, second, winner, third, each with the driver's
  own car turning in 3D (`CG_DrawShowroomCar`: body, paint, wheels,
  plate), then the highlights: the fastest lap, the best sector (between
  two checkpoints) and the biggest gain from the grid.
- At the right: the classification, the time (the winner's total, the
  others' gap, DNF) and every driver's best lap, the fastest in purple.
  Over 8 drivers the rows are lower; over 16 the first 15 and yours.
- At the bottom: FIRE READY, TAB DETAILS, ESC MENU, and how many drivers
  are ready (bots do not count). Q3 waits for them; there is no next-map
  clock.

The figures come from what the server sends every client during the race
(start, laps, checkpoints, finish, positions), collected by
`cg_race_result.c` (tested in `tests/test_race_result.py`). Who joins during
a race sees what happened from then on. A spectator sees the winner's race.
A screen narrower than 16:9 shows the page scaled down.

A team race (Team Racing) ends on the same page for the teams
(`EndTeamRacing.dc.html`), ranked by their average time as the server ranks
them (`level.teamTimes`):

- At the left: your team's place ("P1 / 3") in the team's colour, its
  average and the margin (won by, or to the winner), then your place, your
  time, how far you were under or over your team's average and your best
  lap; instead of the lap chart the team averages: a row a team, a dot a
  driver home on the time axis and the average as a tick, with the gap to
  the winners.
- The podium of teams, each card in the team's colour with its drivers'
  cars in turn (three seconds each, the driver on show in the team's
  colour) and the drivers under it (their places), as on the team modes'
  podiums (team deathmatch, CTF, Autoball ...); YOUR TEAM on yours. Highlights: the fastest lap, the team player (the furthest under
  the team's average) and the biggest gain.
- The classification with the teams' averages over it and each driver's
  team as a square.

A sprint, one run from A to B (Sprint, and an A to B course in a race),
ends on the race's page set for the run (`EndSprint.dc.html`):

- At the left: the place and the time as in a race; the average speed
  (the course's length over your time), top speed, places gained and in
  how many sectors you were the quickest. In place of the laps your
  sectors, checkpoint to checkpoint and the last one to the finish: what
  each lost to the quickest anybody drove there (yours in blue), under a
  rule your place at its end, lit where it changed. Past eight sectors the
  run in eight stretches, named by the checkpoint they end at (CP3, CP6
  .. FIN).
- Highlights: the best sector, the closest finish between two drivers and
  the biggest gain.
- The classification with the average speed, or the last checkpoint
  reached by those not home (CP 5).

The client keeps when each driver passed each checkpoint (`cpAt` in
`cg_race_result.c`); the finish line's own split is no checkpoint.

A ghost race (Ghost) ends on the race's page set for the duel with the
recorded lap (`EndGhost.dc.html`):

- At the left the margin to the ghost big (blue: beaten, orange: the ghost
  wins), your best lap under it with the ghost's name and lap; where your
  lap would rank on the ghost ladder, how it compares with your personal
  best (NEW when it is one), top speed and the laps faster than the ghost.
  In place of the laps your best lap against the ghost, checkpoint by
  checkpoint (bars up from a line: gained, down: lost), the running gap
  under each; past eight sectors in eight stretches.
- In the middle you and the ghost side by side in place of the podium, the
  ghost's car (its vehicle, your own for a personal or server ghost) under
  a blue veil, its card saying where it comes from (LADDER #3, PERSONAL,
  SERVER). Highlights: the biggest gain in a sector, the fastest lap, a
  new personal best.
- At the right everybody's best lap with the margin to their own ghost
  (the server's `lghostresult`), under it the ghost ladder (when the list
  is loaded), six rows around where your lap ranks, the ghost raced marked
  VS. Without a ghost the race's podium and NO GHOST.

The client keeps the splits of your best lap against the ghost
(`cg.ghostBestSplit*`) and the personal best before the run's ghost
replaced it (`cg.ghostPrevPersonalMs`).

The combat modes end on the race's page with the score (`EndDeathmatch`,
`EndDerby`, `EndTeamDM` on the canvas):

- Deathmatch: the place, the score and how far behind the winner; kills,
  deaths, best streak, damage dealt; in place of the laps your frags a
  minute (the best one lit) with your place at the end of each under it.
  The podium with the cars and the frags; the best streak, the most damage
  and your nemesis (who got you most); the classification with K / D.
- Derby and Last Car Standing: the place, how long you lasted and how long
  before the end you went out (LAST CAR STANDING, or TIME UP with how many
  were still in); score, cars you wrecked, damage dealt and taken; your
  damage a minute with the drivers left under it. The podium with the
  points and when each went out; the last car standing, the most damage
  and who took you out; the classification with when each went out (LAST,
  IN).
- Team Deathmatch: your team's place in its colour, its score and margin;
  your place, frags, deaths and best streak; your frags a minute with your
  team's lead under it; the teams on the podium with their drivers, the
  teams' scores over the classification and each driver's team square.

The server sends the scores (score, damage) and every kill; the client
writes the match down (`cg_combat_log.c`, tested in
`tests/test_combat_log.py`): who killed whom and when, the streaks, who went
out when, and each minute's scores. Who joins later sees it from then on.
Past eight minutes the chart shows eight stretches.

The race variants (`EndRacingDM`, `EndElimination` on the canvas):

- Racing DM: the race's page with frags and deaths in place of the last
  two figures, K / D in place of the best lap in the classification, and
  the fastest lap, the most frags and your nemesis as highlights. The
  kills are written down as in the combat modes.
- Team Racing DM: the team race's page with the same swaps (your frags and
  deaths in place of the team figures, K / D in the classification).
- Elimination: the order is who lasted longest (from the server's
  `elim_event`: the round each went out in, the winner one past the last).
  SURVIVED with your time in the race and the lap you went out in (OUT IN
  THE LAST LAP, OUT IN LAP 4) and who won; best lap, top speed, LAPS
  SURVIVED ("6 / 7") and places gained; under every lap how many drivers
  were left after it. The podium with the laps each made and when they
  went out; the fastest lap, who went out first and the biggest gain; the
  classification with OUT (WINNER, LAP n) and the best lap.
  If the race ends on the lap limit before the last one is out, the first
  home wins (the server sends no event then), the ones still in follow in
  the race's order (IN), and the laps count against the winner's.

The objective modes (`EndCTF`, `EndDomination`, `EndKOTH`, `EndAutoball` on
the canvas) end on the team deathmatch's page: the team's place and score
at the left, the teams on the podium (four teams: the first three, all four
in the list's team cells), the classification with team squares.

- CTF and CTF4: TEAM X · CAPTURES; your captures, assists, defends and
  frags (the server's scoreboard); TEAM CAPTURES a bar a minute, under it
  your team's lead; MOST CAPTURES, BEST DEFENDER, YOUR NEMESIS; the last
  column CAPS.
- Domination: your captures (the zone you were taking went to your team
  within a second: counted on the client, the server tells nobody else's),
  frags, deaths and ZONES HELD on average; ZONES HELD a bar a minute (the
  average), under it your team's place; LONGEST HOLD (a team, a zone),
  MOST FRAGS, YOUR NEMESIS; the last column K / D.
- King of the Hill: hill time, contested, hill kills (the scoreboard) and
  frags; HILL HELD in seconds a minute, under it your team's lead; KING OF
  THE HILL (the most time on it), MOST HILL KILLS, LONGEST REIGN; the last
  column HILL.
- Autoball: TEAM X · GOALS, "WON 3:2"; your goals, assists, saves and best
  shot (the server's `abStats`); in place of the chart the goals one by
  one (the last six): the minute, the scorer with the team's square (an own
  goal: "Own goal"), the shot, the score red : blue after it; MAN OF THE
  MATCH, HARDEST SHOT, MOST SAVES; the last column G / A.

The client writes down every frame who holds the hill or the zones
(`CG_CombatZones` in `cg_combat_log.c`: the ms a team held them a minute,
the longest hold) and every goal from the Autoball status (`CG_CombatGoal`).

A drag race ends on its own page (`EndDrag.dc.html`), the duel:

- At the left: the match ("2-1 / 3", the best of), whether you won it and
  your quickest run with how much quicker or slower it was than your
  rival's; best reaction, top trap speed, best total and fouls; your heats
  as bars against your quickest (a foul an orange line).
- In the middle a time slip a lane of the deciding heat (the last one
  with a winner): the car, the lane, reaction, 60 ft, 330 ft, 1/8 mile,
  1/4 mile and trap speed, the better figure of each line in blue; the
  winner's slip with WIN and the accent on top. Practice alone: one slip.
  Highlights: the best reaction and the quickest run of the match.
- At the right the heats: who won each, the elapsed time, the margin over
  the line (FOUL, DNF, SOLO, or RERUN for a heat without a winner).

The server sends only each car's current state; the client writes every
heat down as it runs (`cg_drag_log.c`, tested in `tests/test_drag_log.py`),
with the 60 ft, 330 ft and 1/8 mile splits the HUD measures, now for both
lanes.

A drag tournament (`g_dragTournament 1`) shows the match's own end screen
first; five seconds later (TAB holds the heat results) the tournament:

- Between the matches the bracket (`Tourney.dc.html`, `Tourney16.dc.html`):
  at the left the match up next, big, who rides it (YOU, BOT), your way
  through the rounds (won, lost, up next, the ones to come) and, when two
  bots are up next, the hint to `/dragskip` (it works right there, between
  the matches, and the bracket takes the result at once). At the right a column a
  round, a card a match: the drivers with the heats they won, the winner
  white, the one out grey, bots in grey type with BOT, your lines lit, the
  match up next outlined with UP NEXT; the winner's card and third place
  after the final. 16 drivers get lower lines.
- After the final (`TourneyEnd.dc.html`), the end screen's page for the
  whole tournament: your place of the field, your last match and how it
  went, matches and heats won and lost, your way; the podium (champion,
  finalist, third) with their cars and scores; a clean sweep and the most
  heats won as highlights; every match with its winner, heats and the one
  beaten.

The server sends away the bots that do not ride the match up next; the
podium still shows their cars: the client keeps every entrant's car (the
showroom's handles) whenever it sees it, and the tournament with its
cgame lives across the map restarts between the matches. A bot it never
saw (a match skipped with `/dragskip`, or a client that joined late) gets
its car from the bot file: the server sends each bot's model with the
bracket (`dragTourneyCars`), and the client loads it once.

The bracket's bookkeeping (rounds, pairings, a driver's way, the places)
is shared with the classic bracket in `cg_drag_bracket.c`, tested in
`tests/test_drag_bracket.py`.

## The TAB table

Held with TAB (`+scores`), the game dimmed behind it and the HUD out of the
way (`TabRacing`, `TabTeamRacing`, `TabDeathmatch`, `TabCTF` on the
canvas). It no longer comes up on its own when you are wrecked; between
maps it shows by itself in the modes that have no end screen yet, with how
many drivers are ready in place of the clock.

- Over it: the mode, the map with the lap or the limit and how many drive,
  at the right the race time or the clock.
- Races (Racing, Sprint, Ghost, Elimination, Racing DM, Drag): place,
  driver with the car, lap, gap to the leader (LEADER, +1 LAP, OUT, DNF, a
  flag once home), last and best lap (the fastest in purple), ping; one-lap
  races show the time instead of the laps, Drag RT, ET, total, km/h and the
  status, Racing DM the frags. Team races put the teams over it (by their
  drivers' average place) and a square in the team's colour before each
  name.
- Combat (Deathmatch, Derby, Last Car Standing): the score big, the damage
  dealt and taken; those out in grey.
- Teams (TDM, CTF, CTF4, Domination, KOTH, Autoball): a panel a team side
  by side (four two by two), its score in the head, the mode's columns:
  captures, assists and defends; hold time and hill kills; goals, assists,
  saves and shots; or the damage.
- Your row is lit, bots show BOT in place of a ping, a ping from 100 on is
  orange. Under it the spectators and the server with how full it is.

## HUD options (Shift+H)

A panel in the middle of the screen (boards PanelRace, PanelDeathmatch,
PanelDerby; `MH_OptionsLayout`, `CG_ModernHUD_DrawOptions`, cg_hud_panel.c),
where the HUD keeps the screen free, so every change shows in the corners
at once. It lists only the toggles that do something in the mode
(`CG_HUDOptions_Build`, the table in cg_hud_core.c), in groups on two
columns: Card, On track, Order and Effects at the left, Car and cockpit and
Mini-map at the right (the car's group goes left in a mode without the
card's toggles). A small screen beside each group's name shows where its
part of the HUD is. The choices are buttons; the mini-map's size and field
of view are sliders under its toggle while it is on. The order's toggle
takes the order's name in the HUD (Race order, Frag order, Splits ..; in
Derby it is `cg_hudShowDerbyList`). Escape, Shift+H or "Back to race / match"
close it; it draws over everything, the big messages too.

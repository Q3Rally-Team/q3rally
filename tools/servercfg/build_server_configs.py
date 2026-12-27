#!/usr/bin/env python3
"""Writes the server configs in baseq3r from the .arena files.

One config per game mode (q3r_<mode>.cfg) and the mixed rotations
(server_*_rotation.cfg, q3r_team_*_rotation.cfg). The map rotation of a
mode lists every map whose .arena "type" line has that mode, except maps
marked testmap "1". Bot counts follow the map's "starts". Every rotation
line sets g_gametype, so a mode changed by a vote lasts one map.

Run after adding a map or changing an .arena file:
    python3 tools/servercfg/build_server_configs.py
"""
import glob, os, re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
BASE = os.path.join(ROOT, "baseq3r")


def parse_arena(path):
    txt = re.sub(r"//[^\n]*", "", open(path, encoding="latin-1").read())
    body = txt[txt.index("{") + 1:txt.rindex("}")]
    toks = [a if a or not b else b for a, b in re.findall(r'"([^"]*)"|(\S+)', body)]
    return {k.lower(): v.strip() for k, v in zip(toks[0::2], toks[1::2])}


maps = {}
for p in sorted(glob.glob(os.path.join(BASE, "scripts", "*.arena"))):
    d = parse_arena(p)
    if d.get("testmap") == "1" or d.get("type") == "school":
        continue
    maps[d["map"]] = (d.get("type", "").split(), int(re.match(r"\d+", d.get("starts", "8")).group()), d.get("longname", d["map"]))

def mapsfor(*types):
    return [m for m, (t, s, n) in maps.items() if any(x in t for x in types)]

LADDER = '''// Ladder: report finished matches to ladder.q3rally.com
sv_ladderEnabled 1
sv_ladderUrl "https://ladder.q3rally.com/index.php/matches"
sv_ladderApiKey ""'''

MODES = [
 # file, gt, title, about, limits, hostname, motd, maxclients, bots(per map fn) , botnote, extra, maps, ladder
 ("q3r_racing", 0, "Racing", "Laps against the field: the first over the line wins.",
  ["timelimit 10", "laplimit 3"], "Racing", "Happy Racing!", 16, 8, None, [], mapsfor("q3r_racing"), True),
 ("q3r_racing_dm", 1, "Racing Deathmatch", "Laps with weapons: race to the line and shoot whoever is in the way.",
  ["timelimit 10", "laplimit 3"], "Racing Deathmatch", "Race and fight!", 16, 8, None, [], mapsfor("q3r_racing_dm"), True),
 ("q3r_derby", 3, "Demolition Derby", "Ram the others: the last car running wins.",
  ["timelimit 10"], "Demolition Derby", "Happy Smashing!", 16, 8, None, [], mapsfor("q3r_derby"), True),
 ("q3r_lcs", 4, "Last Car Standing", "Weapons and rams: the last car alive wins.",
  ["timelimit 10"], "Last Car Standing", "Happy Surviving!", 16, 8, None, [], mapsfor("q3r_lcs"), True),
 ("q3r_hotpotato", 10, "Hot Potato", "Pass the bomb by ramming: whoever holds it when the fuse runs out is out, the last car wins.",
  ["timelimit 10"], "Hot Potato", "Don't hold the bomb!", 16, 8, None,
  ["// Fuse: seconds per car alive when a bomb is handed out, never below the minimum",
   "g_hotPotatoFusePerCar 5", "g_hotPotatoMinFuse 20", "// 1 = weapons are allowed", "g_hotPotatoWeapons 0",
   "// Mutator: 1 = every bomb gets a random fuse between the two lengths, in seconds",
   "g_hotPotatoRandomFuse 0", "g_hotPotatoRandomFuseMin 15", "g_hotPotatoRandomFuseMax 25",
   "// Bomb shields a match (0-4): a pickup that keeps the bomb away for the shield time",
   "g_hotPotatoShields 2", "g_hotPotatoShieldTime 20"],
  mapsfor("q3r_hotpotato"), False),
 ("q3r_elimination", 5, "Elimination", "A race where the last car is knocked out at every interval.",
  ["timelimit 0", "laplimit 0"], "Elimination", "Survive the countdown!", 16, 8, None,
  ["// Elimination timing in milliseconds: first knockout, interval, warning",
   "g_eliminationStartDelay 30000", "g_eliminationInterval 15000", "g_eliminationWarning 5000",
   "// 1 = weapons are allowed", "g_eliminationWeapons 0"], mapsfor("q3r_elimination"), True),
 ("q3r_dm", 6, "Deathmatch", "Frags against everyone.",
  ["fraglimit 30", "timelimit 10"], "Deathmatch", "Happy Fragging!", 16, 8, None, [], mapsfor("q3r_dm"), True),
 ("q3r_sprint", 7, "Sprint", "Point to point: one run from start to finish.",
  ["timelimit 10"], "Sprint", "Flat out to the finish!", 16, 8, None, [], mapsfor("q3r_sprint"), True),
 ("q3r_ghost", 8, "Ghost Race", "Solo laps against a ghost, no AI drivers.",
  ["timelimit 10", "laplimit 3"], "Ghost Race", "Beat your ghost!", 8, 0, None, [], mapsfor("q3r_racing", "q3r_sprint"), False),
 ("q3r_drag", 9, "Drag Race", "Two lanes, equal cars: best of three heats.",
  ["timelimit 0"], "Drag Race", "Launch hard!", 8, 2, None,
  ["// Heats per match: 1, 3, 5 or 7", "g_dragBestOf 3",
   "// 1 = knockout tournament for g_dragTournamentSize drivers",
   "g_dragTournament 0", "g_dragTournamentSize 8"], mapsfor("q3r_drag"), True),
 ("q3r_team_dm", 16, "Team Deathmatch", "Frags in two teams.",
  ["fraglimit 30", "timelimit 10"], "Team Deathmatch", "Happy Fragging!", 16, 4, "per team", [], mapsfor("q3r_team_dm"), True),
 ("q3r_team_racing", 17, "Team Racing", "Laps in two teams: the places add up for the team.",
  ["timelimit 10", "laplimit 3"], "Team Racing", "Happy Racing!", 16, 4, "per team", [], mapsfor("q3r_team_racing"), True),
 ("q3r_team_racing_dm", 18, "Team Racing Deathmatch", "Team racing with weapons.",
  ["timelimit 10", "laplimit 3"], "Team Racing Deathmatch", "Race and fight!", 16, 4, "per team", [], mapsfor("q3r_team_racing_dm"), True),
 ("q3r_ctf", 19, "Capture the Flag", "Take the other team's flag home.",
  ["capturelimit 10", "timelimit 12"], "Capture the Flag", "Happy Flagging!", 16, 4, "per team", [], mapsfor("q3r_ctf"), True),
 ("q3r_ctf4", 20, "4-Team Capture the Flag", "Four teams, four bases, one flag each.",
  ["capturelimit 10", "timelimit 12"], "4-Team CTF", "Happy Flagging!", 16, 2, "per team, four teams", [], mapsfor("q3r_ctf4"), True),
 ("q3r_dom", 21, "Domination", "Hold the zones: every held zone scores for your team.",
  ["capturelimit 100", "timelimit 20"], "Domination", "Hold the zones!", 16, 4, "per team", 
  ["// Points every interval (ms) per held zone, time to take a zone (ms)",
   "g_dominationScoreInterval 10000", "g_dominationCaptureDelay 1500"], mapsfor("q3r_dom"), True),
 ("q3r_koth", 22, "King of the Hill", "Hold the hill: time on it scores for your team.",
  ["timelimit 15"], "King of the Hill", "Take the hill!", 16, 4, "per team",
  ["// Team score that wins the map", "g_kothScoreWin 100",
   "// Points per tick on the hill, for taking it and for defending it",
   "g_kothPtsTick 1", "g_kothPtsCapture 5", "g_kothPtsDefend 3",
   "// 1 = overtime while the hill is contested at the time limit",
   "g_kothOvertime 1"], mapsfor("q3r_koth"), True),
 ("q3r_autoball", 23, "Autoball", "Car football: push the ball into the other team's goal.",
  ["capturelimit 5", "timelimit 5"], "Autoball", "Kick it in!", 8, 3, "per team",
  ["// Seconds before kickoff and after a goal, start turbo (ms), demolition speed",
   "g_autoballKickoffDelay 3", "g_autoballGoalDelay 4", "g_autoballStartTurbo 5000", "g_autoballDemoSpeed 110",
   "// 1 = weapons on the pitch", "g_autoballWeapons 0",
   "// Mutators (reset every map unless set here)",
   "g_autoballBalls 1", "g_autoballBallScale 1", "g_autoballBallGravity 1",
   "// Balance data for tools/autoball/analyze_log.py",
   "g_log games.log", "g_autoballStats 1"], mapsfor("q3r_autoball"), True),
]

def write_mode(m):
    (fn, gt, title, about, limits, host, motd, maxc, bots, per, extra, mlist, ladder) = m
    L = ["// ************************************",
         f"// Q3Rally {title} server",
         "// ************************************",
         "//",
         f"// {about}",
         f"// Start: +set dedicated 2 +exec {fn}.cfg",
         "// Every server setting with its default: server_example.cfg",
         "// Written by tools/servercfg/build_server_configs.py from the .arena files.",
         ""]
    if fn == "q3r_ghost":
        L[5:5] = ["// The game rejects bots in this mode (addbot and bot_minplayers have no",
                  "// effect) and does not report to the ladder. Every finished lap is saved",
                  "// as a ghost and feeds the racing lines of the bots in the other modes.",
                  "// Base ghosts for clients (\"Server base\" playback) and bot routes are",
                  "// read from ghosts/<map>_tl<length>_rev<0|1>_*.ghost on this server.",
                  "// Ghost Race runs on every lap and Sprint track."]
    L += ["// Mode and limits (0 = no limit)", f"g_gametype {gt}"] + limits + [""]
    L += ["// Server", f'sv_hostname "Q3Rally {host}"', f'g_motd "{motd}"', f"sv_maxClients {maxc}", ""]
    if bots:
        note = f"// Bots fill up to {bots} drivers" + (f" {per}" if per else "") + "; joining players replace them"
        L += ["// Bots", "bot_enable 1", note, f"bot_minplayers {bots}", ""]
    else:
        L += ["// No bots in this mode", "bot_enable 0", "bot_minplayers 0", ""]
    if extra:
        L += [f"// {title} rules"] + extra + [""]
    if ladder:
        L += [LADDER, ""]
    else:
        L += ["// Ghost races are never reported to the ladder" if fn == "q3r_ghost" else
              "// Not reported to the ladder yet: the Ladder service does not know the mode", "sv_ladderEnabled 0", ""]
    L += ["// Network", "sv_maxRate 25000", "sv_dlRate 1000", ""]
    L += [f"// Map rotation: every {title} map"]
    # per-map bot count where a map has fewer starts than the fill target
    total = bots * (4 if gt == 20 else 2 if gt >= 16 else 1)
    vary = bots and any(maps[x][1] < total for x in mlist)
    for i, mp in enumerate(mlist):
        nxt = 1 if i + 1 == len(mlist) else i + 2
        pre = f"set g_gametype {gt} ; "
        if vary:
            n = min(bots, maps[mp][1] // (total // bots)) if gt >= 16 else min(bots, maps[mp][1])
            pre += f"set bot_minplayers {n} ; "
        L.append(f'set d{i+1} "{pre}map {mp} ; set nextmap vstr d{nxt}"\t// {maps[mp][2]}')
    L += ["vstr d1", ""]
    open(os.path.join(BASE, fn + ".cfg"), "w", newline="\n").write("\n".join(L))


BYGT = {m[1]: m for m in MODES}

def bots_line(gt, mp):
    m = BYGT[gt]; bots = m[8]
    if not bots: return 0
    teams = 4 if gt == 20 else 2 if gt >= 16 else 1
    return min(bots, maps[mp][1] // teams)

def write_rotation(fn, title, about, host, motd, gts, prefix):
    L = ["// ************************************", f"// Q3Rally {title} rotation", "// ************************************", "//",
         f"// {about}", f"// Start: +set dedicated 2 +exec {fn}.cfg",
         "// Every server setting with its default: server_example.cfg",
         "// Written by tools/servercfg/build_server_configs.py from the .arena files.",
         "// Each rotation line sets the mode, its limits and the bot count (per",
         "// team in team modes), so nothing carries over from the previous map.", ""]
    L += ["// Server", f'sv_hostname "Q3Rally {host}"', f'g_motd "{motd}"', "sv_maxClients 16", ""]
    L += ["// Bots fill up; joining players replace them", "bot_enable 1", ""]
    extras = []
    for gt in gts:
        ex = [x for x in BYGT[gt][10] if not x.startswith(("g_log", "g_autoballStats", "// Balance data"))]
        if ex: extras += [f"// {BYGT[gt][2]} rules"] + ex + [""]
    L += extras
    L += [LADDER, "", "// Network", "sv_maxRate 25000", "sv_dlRate 1000", "", "// Map rotation"]
    entries = [(gt, mp) for gt in gts for mp in BYGT[gt][11]]
    for i, (gt, mp) in enumerate(entries):
        nxt = 1 if i + 1 == len(entries) else i + 2
        lim = " ; ".join("set " + x for x in BYGT[gt][4])
        L.append(f'set {prefix}{i+1} "set g_gametype {gt} ; {lim} ; set bot_minplayers {bots_line(gt, mp)} ; map {mp} ; set nextmap vstr {prefix}{nxt}"\t// {BYGT[gt][2]}: {maps[mp][2]}')
    L += [f"vstr {prefix}1", ""]
    open(os.path.join(BASE, fn + ".cfg"), "w", newline="\n").write("\n".join(L))
    return len(entries)

ROT = [
 ("server_racing_modes_rotation", "Racing Modes", "Every race mode on every track: Racing, Racing Deathmatch, Sprint, Elimination, Team Racing and Team Racing Deathmatch.",
  "Racing Modes", "Every race mode in rotation", [0, 1, 7, 5, 17, 18], "r"),
 ("server_mixed_combat_rotation", "Combat Modes", "The arena modes on every arena: Deathmatch, Team Deathmatch, Demolition Derby, Last Car Standing, Hot Potato and Domination.",
  "Combat Modes", "DM, TDM, Derby, LCS, Hot Potato & Domination", [6, 16, 3, 4, 10, 21], "m"),
 ("server_ctf_rotation", "Flag Modes", "Capture the Flag and 4-Team Capture the Flag on every flag map.",
  "Flag Modes", "CTF & 4-Team CTF", [19, 20], "c"),
 ("q3r_team_comp_rotation", "Team Competition", "The team versions of fragging and racing: Team Deathmatch, Team Racing and Team Racing Deathmatch.",
  "Team Competition", "Frag & Race in teams", [16, 17, 18], "d"),
 ("q3r_team_objectives_rotation", "Team Objectives", "The objective modes: Capture the Flag, 4-Team CTF, Domination, King of the Hill and Autoball.",
  "Team Objectives", "Flags, zones, hills & goals", [19, 20, 21, 22, 23], "d"),
]
if __name__ == "__main__":
    for m in MODES:
        write_mode(m)
        print(f"{m[0]}.cfg: {len(m[11])} maps")
    for r in ROT:
        print(f"{r[0]}.cfg: {write_rotation(*r)} entries")

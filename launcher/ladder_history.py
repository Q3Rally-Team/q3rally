"""Read public Ladder history for the two official dedicated servers."""
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime, timezone
from http.client import HTTPException
import json
import logging
from pathlib import Path
import re

from .core import opener
from .servers import MODES, clean_label


LADDER_URL = "https://ladder.q3rally.com/index.php/"
OFFICIAL_SERVERS = {
    "77.177.34.20:27960": "Q3Rally Official | Racing & DM",
    "77.177.34.20:27961": "Q3Rally Official | Autoball",
}
RECENT_COUNT = 5
RACE_MODES = {"GT_RACING", "GT_RACING_DM", "GT_SPRINT", "GT_TEAM_RACING", "GT_TEAM_RACING_DM"}
TEAM_NAMES = {1: "Red", 2: "Blue", 3: "Green", 4: "Yellow"}
MATCH_ID = re.compile(r"[a-zA-Z0-9_-]{1,128}\Z")
ARENA_NAME = re.compile(r'^\s*(map|longname)\s+"([^"\r\n]+)"', re.MULTILINE | re.IGNORECASE)


def bundled_map_names():
    assets = Path(__file__).with_name("assets") / "arenas"
    scripts = assets if assets.is_dir() else Path(__file__).resolve().parents[1] / "baseq3r" / "scripts"
    names = {}
    for path in scripts.glob("*.arena"):
        try:
            fields = {key.lower(): clean_label(value) for key, value in ARENA_NAME.findall(
                path.read_text(encoding="utf-8-sig", errors="replace")
            )}
        except OSError:
            continue
        if fields.get("map") and fields.get("longname"):
            names[fields["map"].casefold()] = fields["longname"]
    return names


def load_map_names():
    try:
        maps = read_json(opener(), "maps/metadata", 256 * 1024).get("maps")
        if not isinstance(maps, dict):
            raise ValueError("Missing Ladder map metadata")
        names = {}
        for key in maps:
            label = text_field(maps, key)
            if key and label:
                names[key.casefold()] = label
        return names
    except (OSError, ValueError, HTTPException):
        logging.warning("Could not load Ladder map metadata", exc_info=True)
        return {}


def map_title(names, map_id):
    return names.get(map_id.casefold(), map_id)


def official_name(server):
    if server and OFFICIAL_SERVERS.get(server.address) == server.name:
        return server.name
    return None


def read_json(client, resource, limit):
    with client.open(LADDER_URL + resource, timeout=6) as response:
        body = response.read(limit + 1)
    if len(body) > limit:
        raise ValueError("Ladder response too large")
    data = json.loads(body)
    if not isinstance(data, dict):
        raise ValueError("Invalid Ladder response")
    return data


def text_field(data, field):
    value = data.get(field)
    return clean_label(value) if isinstance(value, str) else ""


def integer(data, field, default=0):
    value = data.get(field)
    return value if type(value) is int else default


def humans(match):
    players = match.get("players")
    return [p for p in players if isinstance(p, dict) and p.get("isBot") is False] if isinstance(players, list) else []


def group_matches(rows):
    grouped = {name: [] for name in OFFICIAL_SERVERS.values()}
    for row in rows:
        if not isinstance(row, dict) or row.get("source") != "online":
            continue
        server = text_field(row, "serverName")
        match_id = row.get("matchId")
        if server not in grouped or not isinstance(match_id, str) or not MATCH_ID.fullmatch(match_id):
            continue
        try:
            started = datetime.fromisoformat(text_field(row, "startTime"))
        except ValueError:
            continue
        if started.tzinfo is not None:
            started = started.astimezone(timezone.utc)
        grouped[server].append((started.replace(tzinfo=None), row))
    for name, matches in grouped.items():
        grouped[name] = [row for _, row in sorted(matches, key=lambda match: match[0], reverse=True)]
    return grouped


def recent_matches(matches, players_only):
    return [match for match in matches if not players_only or humans(match)][:RECENT_COUNT]


def match_mode(match):
    return MODES.get(integer(match, "gametype", -1), text_field(match, "mode") or "Unknown")


def match_result(match, detail):
    if match.get("mode") == "GT_AUTOBALL" and detail:
        scores = detail.get("teamScores")
        if isinstance(scores, list) and len(scores) >= 3 and all(type(n) is int and n >= 0 for n in scores[1:3]):
            return f"Red {scores[1]}–{scores[2]} Blue"
    team = TEAM_NAMES.get(integer(match, "winnerTeam"))
    winner = text_field(match, "winner")
    return f"{team or winner} won" if team or winner else "—"


def record_candidate(match):
    mode = match.get("mode")
    if not isinstance(mode, str) or mode not in RACE_MODES:
        return False
    time_field = "totalRaceMs" if mode == "GT_SPRINT" else "bestLapMs"
    return any(integer(player, time_field) > 0 for player in humans(match))


def track_records(matches, details):
    best = {}
    for match in matches:
        if not record_candidate(match):
            continue
        report = details[match["matchId"]]
        if report.get("validationErrors"):
            continue
        settings = report.get("settings")
        if not isinstance(settings, dict):
            settings = {}
        length = {0: "Short", 1: "Medium", 2: "Long"}.get(integer(settings, "trackLength", -1), "Length unreported")
        reversed_track = settings.get("trackReversed")
        direction = "Reverse" if reversed_track is True else "Forward" if reversed_track is False else "Direction unreported"
        weather_report = report.get("weather")
        weather = text_field(weather_report, "condition") if isinstance(weather_report, dict) else ""
        weather = (weather or text_field(match, "weather")).capitalize() or "Weather unreported"
        sprint = match.get("mode") == "GT_SPRINT"
        key = (text_field(match, "map"), match_mode(match), direction, weather, length)
        if not key[0]:
            continue
        for player in humans(report):
            if sprint and integer(player, "finishRaceTime") <= 0:
                continue
            time = integer(player, "totalRaceMs" if sprint else "bestLapMs")
            if time > 0 and (key not in best or time < best[key][0]):
                best[key] = (time, text_field(player, "cleanName") or text_field(player, "name") or "—")
    return [(key, *time_and_player) for key, time_and_player in sorted(best.items())]


def load_history(cancel, emit):
    """Deliver the index before fetching scores and comparable record details."""
    try:
        client = opener()
        rows = read_json(client, "matches/index", 16 * 1024 * 1024).get("matches")
        if not isinstance(rows, list):
            raise ValueError("Missing Ladder match index")
        grouped = group_matches(rows)
    except (OSError, ValueError, HTTPException):
        logging.warning("Could not load Ladder match index", exc_info=True)
        emit("error", None)
        return
    emit("matches", grouped)

    autoball = {}
    for matches in grouped.values():
        for match in recent_matches(matches, False) + recent_matches(matches, True):
            if match.get("mode") == "GT_AUTOBALL":
                autoball[match["matchId"]] = match
    candidates = {name: [m for m in matches if record_candidate(m)] for name, matches in grouped.items()}

    def fetch(match):
        match_id = match["matchId"]
        if not cancel.is_set():
            try:
                report = read_json(client, f"matches/{match_id}", 2 * 1024 * 1024)
                server = report.get("server")
                if (report.get("matchId") == match_id and report.get("source") == "online"
                        and isinstance(server, dict) and text_field(server, "name") == text_field(match, "serverName")):
                    return match_id, report
            except (OSError, ValueError, HTTPException):
                logging.warning("Could not load Ladder match %s", match_id, exc_info=True)
        return match_id, None

    with ThreadPoolExecutor(max_workers=4) as pool:
        emit("scores", {match_id: match_result(autoball[match_id], report)
                        for match_id, report in pool.map(fetch, autoball.values())})
        records = {}
        for name, matches in candidates.items():
            details = dict(pool.map(fetch, matches))
            records[name] = track_records(matches, details) if all(details.values()) else None
    emit("records", records)

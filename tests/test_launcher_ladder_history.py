import threading
import unittest
from unittest.mock import patch

from launcher.ladder_history import (
    OFFICIAL_SERVERS, bundled_map_names, group_matches, load_history, map_title, official_name, recent_matches,
)
from launcher.servers import Server


RACING, AUTOBALL = OFFICIAL_SERVERS.values()


def match(match_id, server, *, mode="GT_RACING", start="2026-12-01T10:00:00", players=None):
    return {
        "matchId": match_id, "serverName": server, "source": "online", "mode": mode,
        "map": "q3r_country01", "startTime": start, "weather": "wet", "players": players or [],
    }


class LadderHistoryTests(unittest.TestCase):
    def test_map_titles_from_bundled_arenas_fall_back_to_short_id(self):
        names = bundled_map_names()
        self.assertEqual(map_title(names, "Q3R_COUNTRY01"), "Roll On Down The Line")
        self.assertEqual(map_title(names, "community_night_run"), "community_night_run")

    def test_only_official_endpoint_and_online_reports_match(self):
        address = next(iter(OFFICIAL_SERVERS))
        server = Server(address, RACING, "q3r_country01", "Racing", 4, 8, 1, 21, "0.8.5")
        impostor = Server("192.0.2.1:27960", RACING, server.map, server.mode, 4, 8, 1, 21, "0.8.5")
        self.assertEqual(official_name(server), RACING)
        self.assertIsNone(official_name(impostor))
        human = match("human", RACING, players=[{"isBot": False}])
        bots = match("bots", RACING, start="2026-12-01T11:00:00", players=[{"isBot": True}])
        offline = dict(human, matchId="offline", source="offline")
        grouped = group_matches([human, bots, offline, match("../unsafe", RACING), match("ball", AUTOBALL)])
        self.assertEqual(recent_matches(grouped[RACING], False), [bots, human])
        self.assertEqual(recent_matches(grouped[RACING], True), [human])

    def test_records_exclude_bots_and_unfinished_sprints_and_keep_conditions(self):
        human = {"cleanName": "Driver", "isBot": False, "bestLapMs": 42000}
        bot = {"cleanName": "Bot", "isBot": True, "bestLapMs": 12000}
        unfinished = dict(human, finishRaceTime=0, totalRaceMs=17000)
        finisher = dict(human, finishRaceTime=55000, totalRaceMs=40000)
        forward = match("forward", RACING, players=[bot, human])
        reverse = match("reverse", RACING, players=[dict(human, bestLapMs=39000)])
        sprint = match("sprint", RACING, mode="GT_SPRINT", players=[unfinished, finisher])
        ball = match("ball", AUTOBALL, mode="GT_AUTOBALL", players=[bot])
        rows = [forward, reverse, sprint, ball]
        reports = {
            f"matches/{entry['matchId']}": dict(entry, server={"name": entry["serverName"]},
                                                settings={"trackReversed": entry is reverse, "trackLength": 0})
            for entry in rows
        }
        reports["matches/ball"]["teamScores"] = [0, 5, 3, 0, 0, 0]
        reports["matches/index"] = {"matches": rows}
        events = {}
        with patch("launcher.ladder_history.opener"), patch(
                "launcher.ladder_history.read_json", side_effect=lambda _, resource, limit: reports[resource]):
            load_history(threading.Event(), events.__setitem__)
        self.assertEqual(events["scores"], {"ball": "Red 5–3 Blue"})
        self.assertEqual(events["records"][RACING], [
            (("q3r_country01", "GT_RACING", "Forward", "Wet", "Short"), 42000, "Driver"),
            (("q3r_country01", "GT_RACING", "Reverse", "Wet", "Short"), 39000, "Driver"),
            (("q3r_country01", "GT_SPRINT", "Forward", "Wet", "Short"), 40000, "Driver"),
        ])
        self.assertEqual(events["records"][AUTOBALL], [])

    def test_missing_record_details_preserve_recent_history(self):
        row = match("race", RACING, players=[{"isBot": False, "bestLapMs": 42000}])
        events = {}
        with patch("launcher.ladder_history.opener"), patch(
                "launcher.ladder_history.read_json", side_effect=[{"matches": [row]}, {"matchId": "different"}]):
            load_history(threading.Event(), events.__setitem__)
        self.assertEqual(events["matches"][RACING], [row])
        self.assertIsNone(events["records"][RACING])

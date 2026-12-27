"""Hot Potato in the PHP Ladder: career counters, score, achievements and the browser board."""
from __future__ import annotations

import json
import re
import shutil
import subprocess

import pytest

from test_php_drag_ladder import PHP_SOURCE, PLAYER_A, PLAYER_B, _js_function, php_ladder


def hp_player(slot, *, score, passes, survival):
    return {
        "clientNum": slot, "playerId": PLAYER_A if slot == 0 else PLAYER_B,
        "name": "Alice" if slot == 0 else "Bob", "isBot": False,
        "score": score, "hotPotatoPasses": passes,
        "survivalMs": survival, "totalRaceMs": survival,
    }


def hp_match(match_id, *, winner=0, online=True, players=None):
    players = players if players is not None else [
        hp_player(0, score=3, passes=4, survival=120000),
        hp_player(1, score=2, passes=1, survival=90000),
    ]
    return {
        "matchId": match_id, "mode": "GT_HOTPOTATO", "gametype": 10, "map": "qrdm02",
        "server": {"name": "Bomb Test", "dedicated": online},
        "source": "online" if online else "offline", "weather": {"condition": "dry"},
        "settings": {"g_gametype": 10},
        "winnerClientNum": winner, "players": players,
    }


def test_hot_potato_career_counts_wins_rounds_and_bomb_passes(php_ladder):
    run, _ = php_ladder
    first = hp_match("hp-1")
    second = hp_match("hp-2", winner=1, players=[
        hp_player(0, score=1, passes=2, survival=60000),
        hp_player(1, score=3, passes=5, survival=150000),
    ])
    rows = run([first, first, second])
    assert all("payload" in row for row in rows), rows
    assert rows[0]["index"]["mode"] == "GT_HOTPOTATO" and rows[0]["index"]["winner"] == "Alice"

    alice, bob = rows[0]["profiles"]
    assert (alice["hotPotatoWins"], alice["hotPotatoCompleted"], alice["hotPotatoPasses"]) == (1, 1, 4)
    assert (bob["hotPotatoWins"], bob["hotPotatoCompleted"], bob["hotPotatoPasses"]) == (0, 1, 1)
    assert alice["playerScore"] == 3  # remote score: the blasts survived

    replay = rows[1]["profiles"][0]
    assert replay["hotPotatoCompleted"] == 1 and replay["hotPotatoPasses"] == 4  # same match counts once

    alice, bob = rows[2]["profiles"]
    assert (alice["hotPotatoWins"], alice["hotPotatoCompleted"], alice["hotPotatoPasses"]) == (1, 2, 6)
    assert (bob["hotPotatoWins"], bob["hotPotatoCompleted"], bob["hotPotatoPasses"]) == (1, 2, 6)
    assert alice["lcsWins"] == 0 and alice["lcsCompleted"] == 0  # not filed as Last Car Standing


def test_hot_potato_snapshot_is_taken_as_is(php_ladder):
    run, _ = php_ladder
    payload = hp_match("hp-snapshot", online=False)
    payload["players"][0]["profile"] = {
        "valid": True, "playerScore": 80, "wins": 5,
        "hotPotatoWins": 5, "hotPotatoCompleted": 9, "hotPotatoPasses": 27,
    }
    alice = run([payload])[0]["profiles"][0]
    assert (alice["hotPotatoWins"], alice["hotPotatoCompleted"], alice["hotPotatoPasses"]) == (5, 9, 27)
    assert alice["playerScore"] == 80


def test_hot_potato_wins_unlock_last_one_standing(php_ladder):
    run, _ = php_ladder
    rows = run([hp_match("hp-a"), hp_match("hp-b"), hp_match("hp-c")])
    tiers = [row["profiles"][0]["achievementTiers"][15] for row in rows]
    assert tiers == [1, 1, 2]  # thresholds 1, 3, ...


def test_browser_survival_board_keeps_hot_potato_apart_from_lcs(tmp_path, php_ladder):
    node = shutil.which("node")
    if not node:
        pytest.skip("Node is not installed")
    source = (PHP_SOURCE / "index.php").read_text(encoding="utf-8")
    _, php_root = php_ladder
    html = subprocess.run([shutil.which("php"), str(php_root / "index.php")], check=True,
                          capture_output=True, text=True, encoding="utf-8", timeout=10).stdout
    rendered_js = "\n".join(re.findall(r"<script[^>]*>(.*?)</script>", html, re.S))
    assert "gt_hotpotato: 'Hot Potato'" in rendered_js
    assert "{ key: 'gt_hotpotato', type: 'survival' }" in rendered_js
    assert "title: 'Hot Potato'" in rendered_js and "'hotPotatoPasses'" in rendered_js
    script = """const assert = require('node:assert/strict');
const SURVIVAL_MODE_KEYS = new Set(['gt_lcs', 'gt_hotpotato']);
const OBJECTIVE_MODE_PRIORITY = { gt_lcs: ['wins', 'score'], gt_hotpotato: ['score', 'wins'] };
const OBJECTIVE_DEFAULT_PRIORITY = ['score', 'wins'];
const seen = [];
function ingestObjectiveEntries(aggregation, entries, context, target) { seen.push(context.modeKey); }
"""
    script += _js_function(source, "ingestSurvivalEntries") + "\n"
    script += """
const agg = { survivalBest: new Map() };
ingestSurvivalEntries(agg, [], { modeKey: 'gt_hotpotato' });
ingestSurvivalEntries(agg, [], { modeKey: 'gt_lcs' });
ingestSurvivalEntries(agg, [], {});
assert.deepEqual(seen, ['gt_hotpotato', 'gt_lcs', 'gt_lcs']);
"""
    probe = tmp_path / "hotpotato-frontend.cjs"
    probe.write_text(script)
    subprocess.run([node, str(probe)], check=True, timeout=10, capture_output=True, text=True)


def test_bomb_passes_unlock_their_own_achievement(php_ladder):
    run, _ = php_ladder
    rows = run([
        hp_match("hp-pass-1", players=[hp_player(0, score=3, passes=1, survival=1000),
                                       hp_player(1, score=0, passes=0, survival=500)]),
        hp_match("hp-pass-2", players=[hp_player(0, score=3, passes=24, survival=1000),
                                       hp_player(1, score=0, passes=0, survival=500)]),
    ])
    first, second = (row["profiles"][0]["achievementTiers"] for row in rows)
    assert first[22] == 1 and second[22] == 2  # 1 pass, then 25
    bob = rows[1]["profiles"][1]["achievementTiers"]
    assert len(bob) < 23 or not bob[22]  # nothing passed yet

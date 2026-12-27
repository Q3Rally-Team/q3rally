import json
import re
import shutil
import subprocess

import pytest

from test_php_drag_ladder import ROOT, match, php_ladder


def snapshot_match(match_id, sequence, tiers):
    payload = match(match_id, online=False)
    payload["serverMatchSeq"] = sequence
    payload["players"][0]["profile"] = {
        "valid": True,
        "achievementTiers": tiers,
    }
    return payload


def test_legacy_and_late_snapshots_preserve_existing_achievements(php_ladder):
    run, _ = php_ladder
    current = snapshot_match("new-profile", 20, [2] * 22)
    legacy = snapshot_match("legacy-profile", 21, [1] * 11)
    late = snapshot_match("late-profile", 19, [3] * 22)
    rows = run([current, legacy, late, current])
    assert all(row["profiles"][0]["achievementTiers"] == [2] * 22 for row in rows)


def test_dedicated_drag_wins_unlock_tiers_and_replays_do_not_count(php_ladder):
    run, _ = php_ladder
    first, second, third = (match(name) for name in ("drag-online-1", "drag-online-2", "drag-online-3"))
    rows = run([first, second, second, third])
    profiles = [row["profiles"][0] for row in rows]
    assert [profile["dragWins"] for profile in profiles] == [1, 2, 2, 3]
    assert [profile["achievementTiers"][13] for profile in profiles] == [1, 1, 1, 2]
    assert profiles[-1]["achievementTiers"][12] is None


def test_offline_and_dedicated_reporters_have_independent_sequences(php_ladder):
    run, _ = php_ladder
    offline_key = "a" * 16
    dedicated_key = "b" * 16
    offline = {**snapshot_match("offline-before-server", 25, [0] * 11), "ingestKeyId": offline_key}
    online = {**match("dedicated-after-offline"), "serverMatchSeq": 2, "ingestKeyId": dedicated_key}
    late_offline = {**snapshot_match("late-before-server", 23, [8] * 22), "ingestKeyId": offline_key}
    rows = run([offline, online, late_offline])
    profiles = [row["profiles"][0] for row in rows]
    assert [profile["dragWins"] for profile in profiles] == [1, 2, 2]
    assert profiles[1]["achievementTiers"][13] == 1
    assert profiles[2]["achievementTiers"] == profiles[1]["achievementTiers"]


def test_dedicated_koth_scores_team_wins_and_combines_zone_time(php_ladder):
    run, _ = php_ladder
    payload = match("koth-online")
    payload.update(mode="GT_KOTH", gametype=22, map="koth_test", winnerTeam=1, teamScores=[0, 5, 3, 0, 0, 0])
    payload["settings"] = {"g_gametype": 22}
    for team, player in enumerate(payload["players"], 1):
        player.update(team=team, zoneHoldMs=150000)
    second = {**payload, "matchId": "koth-online-next"}
    rows = run([payload, second])
    first, last = (row["profiles"][0] for row in rows)
    assert first["kothWins"] == 1 and first["achievementTiers"][18] == 1
    assert first["achievementTiers"][16] == 0
    assert last["kothZoneHoldMs"] == 300000 and last["achievementTiers"][16] == 1


def test_published_php_thresholds_follow_the_native_category_order():
    php = shutil.which("php")
    if php is None:
        pytest.skip("PHP is not installed")
    local = ROOT / "ladder_service/php_webservice/achievements.php"
    code = "require $argv[1]; echo json_encode([LADDER_ACHIEVEMENT_COUNT, LADDER_ACHIEVEMENT_CAREER_RULES]);"
    result = subprocess.run([php, "-r", code, str(local)], capture_output=True, check=True, text=True)
    total, rules = json.loads(result.stdout)
    native = (ROOT / "engine/code/game/bg_achievements.c").read_text(encoding="utf-8")
    thresholds = {
        name: [float(value) for value in re.findall(r'\{\s*(\d+(?:\.\d+)?)\s*,\s*"', body)]
        for name, body in re.findall(r"const bgAchievementTierDef_t (\w+)\[\] = \{(.*?)\};", native, re.S)
    }
    categories = native.split("bg_achievementCategories[BG_ACHIEVEMENT_CATEGORY_COUNT]", 1)[1].split("};", 1)[0]
    order = re.findall(r'\{\s*"[^"]+",\s*(\w+),', categories)
    assert total == len(order) == 23
    rules = rules.items() if isinstance(rules, dict) else enumerate(rules)
    by_index = {int(index): rule[1] for index, rule in rules}
    # 19-21 come only from the client snapshot
    assert sorted(by_index) == list(range(19)) + [22]
    assert all(by_index[i] == thresholds[order[i]] for i in by_index)

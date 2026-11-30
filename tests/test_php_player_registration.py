"""Exercise self-service and manual registration against the real PHP service."""
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import tempfile
import time
import unittest
from urllib.error import HTTPError, URLError
from urllib.parse import urlencode
from urllib.request import Request, urlopen
import uuid


ROOT = Path(__file__).resolve().parents[1]
PHP_SOURCE = ROOT / "ladder_service/php_webservice"
PLAYER_ID = "4b5a44da-bada-4f27-a3eb-9fcaba140c40"
OTHER_ID = "47bdbc70-e1b7-49cb-8a11-48ecfb62c7ef"
TOKEN = "ab" * 32


@unittest.skipUnless(shutil.which("php"), "PHP is not installed")
class PlayerRegistrationTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory(dir=ROOT / "tests")
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name) / "service"
        shutil.copytree(PHP_SOURCE, self.root, ignore=shutil.ignore_patterns("data"))
        router = self.root / "router.php"
        router.write_text("""<?php
$path = parse_url($_SERVER['REQUEST_URI'], PHP_URL_PATH);
if (str_starts_with($path, '/index.php/')) {
    $_SERVER['PATH_INFO'] = substr($path, strlen('/index.php'));
    require __DIR__ . '/index.php';
    return true;
}
return false;
""", encoding="utf-8")
        with socket.socket() as sock:
            sock.bind(("127.0.0.1", 0))
            port = sock.getsockname()[1]
        self.url = f"http://127.0.0.1:{port}"
        server = subprocess.Popen(
            ["php", "-S", f"127.0.0.1:{port}", "-t", str(self.root), str(router)],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
            env={**os.environ, "LADDER_NOTIFY_EMAIL": ""},
        )
        self.addCleanup(server.wait, timeout=5)
        self.addCleanup(server.terminate)
        for _ in range(50):
            try:
                status, _ = self.request("/register_player.php")
                if status == 405:
                    return
            except URLError:
                time.sleep(0.1)
        self.fail("PHP service did not start")

    def request(self, path, *, form=None, payload=None, key=None):
        headers = {"Accept": "application/json"}
        data = None
        if form is not None:
            data = urlencode(form, doseq=True).encode()
            headers["Content-Type"] = "application/x-www-form-urlencoded"
        elif payload is not None:
            data = json.dumps(payload).encode()
            headers["Content-Type"] = "application/json"
        if key is not None:
            headers["Authorization"] = f"Bearer {key}"
        request = Request(self.url + path, data=data, headers=headers)
        try:
            with urlopen(request, timeout=5) as response:
                return response.status, json.load(response)
        except HTTPError as error:
            with error:
                return error.code, json.load(error)

    def register(self, **fields):
        form = {
            "owner_name": "Driver", "server_name": "Driver_OFFLINE", "agree": "1",
            "player_id": PLAYER_ID, "registration_token": TOKEN,
        }
        return self.request("/register_player.php", form={**form, **fields})

    def key_records(self):
        return json.loads((self.root / "data/private/server_keys.json").read_text())

    def match(self, path="/index.php/api/v1/matches", *, key, players, server_name="Driver_OFFLINE"):
        return self.request(path, key=key, payload={
            "matchId": "test-race", "mode": "GT_RACING", "map": "q3r_country01",
            "server": {"name": server_name, "dedicated": True},
            "players": [
                {"clientNum": i, "playerId": player_id, "cleanName": name,
                 "name": name, "totalRaceMs": 60000 + i * 1000, "position": i + 1}
                for i, (player_id, name) in enumerate(players)
            ],
        })

    def ghost(self, player_id, key):
        header = [
            "map q3r_country01", "vehicle evo", "track_length 1", "track_reversed 0",
            "best_time_ms 6000", "player Driver", f"player_id {player_id}", "frames 61",
        ]
        frames = [f"{i * 100} {i} 0 0 0 0 0 0 0 0 0 0 0" for i in range(61)]
        return self.request("/index.php/api/v1/ghosts", key=key, payload={
            "server": {"name": "Driver_OFFLINE", "dedicated": True},
            "player": {"id": player_id, "name": "Driver"},
            "map": "q3r_country01", "vehicle": "evo", "trackLength": 1, "trackReversed": 0,
            "lapMs": 6000, "frames": 61, "gametype": 8, "physicsVersion": 1,
            "mapChecksum": 4242, "courseLengthUnits": 0, "data": "\n".join(header + frames),
        })

    def test_activation_is_immediate_and_retries_reuse_the_key(self):
        status, registration = self.register()
        self.assertEqual(status, 201)
        self.assertEqual(registration["status"], "active")
        self.assertEqual(self.register(server_name="Renamed_OFFLINE"), (200, registration))
        record, = self.key_records()
        self.assertEqual(record["type"], "offline")
        self.assertEqual(uuid.UUID(record["playerId"]).version, 4)
        self.assertNotEqual(record["playerId"], PLAYER_ID)
        self.assertNotIn(TOKEN, json.dumps(record))
        self.assertEqual(self.register(player_id=OTHER_ID)[0], 409)

        # A second registration naming the same local ID gets a separate Ladder identity.
        self.assertEqual(self.register(registration_token="cd" * 32)[0], 201)
        self.assertNotEqual(self.key_records()[1]["playerId"], record["playerId"])

    def test_key_only_credits_its_own_player_in_matches_and_ghosts(self):
        _, registration = self.register()
        key = registration["key"]
        record, = self.key_records()
        ladder_id = record["playerId"]
        self.assertEqual(self.match(key=key, players=[(OTHER_ID, "Other")])[0], 403)
        players = [(PLAYER_ID, "Driver"), (OTHER_ID, "Other")]
        status, match = self.match(key=key, players=players)
        self.assertEqual(status, 201, match)
        self.assertNotEqual(match["matchId"], "test-race")
        self.assertEqual(self.match(key=key, players=players), (200, match))
        stored = json.loads((self.root / "data" / f"{match['matchId']}.json").read_text())
        self.assertEqual(stored["source"], "offline")
        self.assertEqual(stored["players"][0]["playerId"], ladder_id)
        self.assertNotIn("playerId", stored["players"][1])
        self.assertEqual(self.request(f"/index.php/api/v1/players/{ladder_id}")[0], 200)

        self.assertEqual(self.ghost(OTHER_ID, key)[0], 403)
        status, ghost = self.ghost(PLAYER_ID, key)
        self.assertEqual(status, 201, ghost)
        self.assertTrue(ghost["ghostId"].endswith("." + ladder_id))
        status, replay = self.request("/index.php/api/v1/ghosts/" + ghost["ghostId"])
        self.assertEqual(status, 200, replay)
        self.assertIn(f"player_id {ladder_id}\n", replay["data"])

    def test_manual_server_key_starts_pending(self):
        self.assertEqual(self.register(server_name="Dedicated Test")[0], 201)
        status, response = self.request("/register.php", form={
            "owner_name": "Operator", "owner_email": "op@example.invalid",
            "server_name": "Dedicated Test", "agree": "1",
        })
        self.assertEqual(status, 200)
        self.assertEqual(response["status"], "pending")
        self.assertEqual(self.match(key=response["key"], players=[(PLAYER_ID, "Driver")],
                                    server_name="Dedicated Test")[0], 403)

    def test_registration_rate_limit_allows_replay_of_a_previous_request(self):
        self.assertEqual(self.register(agree="0")[0], 422)
        self.assertEqual(self.register(**{"player_id[]": PLAYER_ID, "player_id": []})[0], 422)
        for i in range(10):
            self.assertEqual(self.register(registration_token=f"{i:064x}")[0], 201)
        self.assertEqual(self.register()[0], 429)
        self.assertEqual(self.register(registration_token="0" * 64)[0], 200)


if __name__ == "__main__":
    unittest.main()

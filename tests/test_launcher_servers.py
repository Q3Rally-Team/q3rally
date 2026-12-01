import ipaddress
import socket
import threading
import unittest
from unittest.mock import patch

from launcher.servers import (
    PACKET_MARKER, Server, discover_servers, format_address, master_addresses, parse_address, query_server,
)


class ServerBrowserTests(unittest.TestCase):
    def test_validate_join_address_for_engine_command_buffer(self):
        for value, expected in {
            "q3rally.EXAMPLE": "q3rally.example:27960",
            "192.168.178.47:27961": "192.168.178.47:27961",
            "::1": "[::1]:27960",
            "[2001:db8:0::2]:27961": "[2001:db8::2]:27961",
        }.items():
            with self.subTest(value=value):
                self.assertEqual(format_address(*parse_address(value)), expected)
        for value in ("example.net;quit", "example.net +quit", 'example.net"\nquit', "127.0.0.1:0",
                      "127.0.0.1:65536", "127.0.0.1:", "q3rally://server", "[localhost]:27960"):
            with self.subTest(value=value), self.assertRaises(ValueError):
                parse_address(value)

    def test_master_reply_parses_both_address_types_and_rejects_truncation(self):
        ipv4 = ipaddress.IPv4Address("192.0.2.1")
        ipv6 = ipaddress.IPv6Address("2001:db8::2")
        classic = PACKET_MARKER + b"getserversResponse"
        extended = PACKET_MARKER + b"getserversExtResponse"
        entry4 = b"\\" + ipv4.packed + (27960).to_bytes(2, "big")
        entry6 = b"/" + ipv6.packed + (27961).to_bytes(2, "big")
        self.assertEqual(master_addresses(classic + b"\\EOT\0\0\0"), [])
        self.assertEqual(master_addresses(classic + entry4 + b"\\EOT"), [(ipv4, 27960)])
        self.assertEqual(master_addresses(extended + entry4 + entry6 + b"\\EOT"), [(ipv4, 27960), (ipv6, 27961)])
        for broken in (classic + entry4, classic + entry6 + b"\\EOT", extended + entry6[:-1] + b"\\EOT"):
            self.assertIsNone(master_addresses(broken))

    def test_master_results_are_deduplicated_and_saved_servers_are_queried(self):
        game = ("192.0.2.1", 27960)
        saved = "localhost:27961"
        with patch("launcher.servers.query_master", return_value=(True, {game})), \
                patch("launcher.servers.query_server", return_value=None) as query:
            servers, responded = discover_servers({saved}, threading.Event())
        self.assertEqual((servers, responded), ([], 2))
        self.assertCountEqual([c.args[0] for c in query.call_args_list], [saved, format_address(*game)])

    def test_status_query_keeps_challenge_and_server_version(self):
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as listener:
            listener.bind(("127.0.0.1", 0))
            listener.settimeout(3)

            def serve():
                request, endpoint = listener.recvfrom(1024)
                challenge = request.split()[1]
                info = (b"\\gamename\\Q3Rally\\hostname\\^1Official\\mapname\\q3r_rooftop"
                        b"\\gametype\\23\\clients\\5\\sv_maxclients\\8\\g_humanplayers\\2")
                reply = PACKET_MARKER + b"infoResponse\n\\challenge\\"
                listener.sendto(reply + b"wrong" + info, endpoint)
                listener.sendto(reply + challenge + info, endpoint)
                request, endpoint = listener.recvfrom(1024)
                challenge = request.split()[1]
                listener.sendto(
                    PACKET_MARKER + b"statusResponse\n\\challenge\\" + challenge +
                    b"\\version\\Q3Rally v0.8.5 linux-x86_64 Nov 30 2026\n0 0 \"player\"\n", endpoint,
                )

            worker = threading.Thread(target=serve, daemon=True)
            worker.start()
            address = format_address(*listener.getsockname())
            reply = query_server(address, threading.Event())
            worker.join(timeout=3)
        self.assertIsInstance(reply, Server)
        self.assertEqual((reply.address, reply.name, reply.mode, reply.map, reply.version),
                         (address, "Official", "Autoball", "q3r_rooftop", "0.8.5"))
        self.assertEqual((reply.clients, reply.humans, reply.slots), (5, 2, 8))

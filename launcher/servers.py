"""Discover and query Q3Rally servers using the native game's UDP protocol."""
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
import ipaddress
import re
import secrets
import socket
import time


MASTER_SERVERS = ("dpmaster.deathmask.net", "directory.ioquake3.org")
MASTER_PORT = 27950
GAME_PORT = 27960
GAME_NAME = "Q3Rally"
PROTOCOL = 71
MAX_SERVERS = 128
PACKET_MARKER = b"\xff\xff\xff\xff"
HOST_LABEL = re.compile(r"[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?\Z", re.I | re.ASCII)
SERVER_VERSION = re.compile(r"^Q3Rally v?(\d+\.\d+(?:\.\d+)?[a-z]?)(?:\s|$)")
COLOR_CODE = re.compile(r"\^[^\^]")
MODES = {
    0: "Racing", 1: "Racing Deathmatch", 2: "Single Player", 3: "Demolition Derby",
    4: "Last Car Standing", 5: "Elimination", 6: "Deathmatch", 7: "Sprint", 8: "Ghost Race",
    16: "Team Deathmatch", 17: "Team Racing", 18: "Team Racing Deathmatch",
    19: "Capture the Flag", 20: "4-Team CTF", 21: "Domination", 22: "King of the Hill",
    23: "Autoball",
}


def format_address(host, port):
    return f"[{host}]:{port}" if ":" in host else f"{host}:{port}"


def parse_address(value):
    """Return a literal IP or DNS name and port safe for the engine's command buffer."""
    if not isinstance(value, str) or len(value) > 260:
        raise ValueError("Enter a server host name or IP address.")
    address = value.strip()
    port = ""
    bracketed = address.startswith("[")
    if bracketed:
        match = re.fullmatch(r"\[([^\[\]]+)\](?::([0-9]{1,5}))?", address)
        if not match:
            raise ValueError("Use [IPv6 address]:port for an IPv6 address with a port.")
        host, port = match.groups(default="")
    elif address.count(":") == 1:
        host, port = address.split(":")
        if not port:
            raise ValueError("Enter a port between 1 and 65535.")
    else:
        host = address
    if port and (not re.fullmatch(r"[0-9]{1,5}", port) or not 1 <= int(port) <= 65535):
        raise ValueError("Enter a port between 1 and 65535.")
    try:
        if "%" in host:
            raise ValueError
        ip = ipaddress.ip_address(host)
    except ValueError:
        if (bracketed or len(host) > 253 or re.fullmatch(r"[0-9.]+", host)
                or not all(HOST_LABEL.fullmatch(label) for label in host.removesuffix(".").split("."))):
            raise ValueError("Enter a server host name or IP address.") from None
        host = host.lower()
    else:
        if bracketed and ip.version != 6:
            raise ValueError("Use brackets only around an IPv6 address.")
        host = str(ip)
    return host, int(port) if port else GAME_PORT


@dataclass(frozen=True)
class Server:
    address: str
    name: str
    map: str
    mode: str
    clients: int | None
    slots: int | None
    humans: int | None
    ping_ms: int
    version: str | None


def master_addresses(packet):
    """Parse classic and extended master replies, including an empty reply."""
    classic = PACKET_MARKER + b"getserversResponse"
    extended = PACKET_MARKER + b"getserversExtResponse"
    if packet.startswith(classic):
        data, types = packet[len(classic):], {ord("\\"): 4}
    elif packet.startswith(extended):
        data, types = packet[len(extended):], {ord("\\"): 4, ord("/"): 16}
    else:
        return None

    addresses = []
    offset = 0
    while offset < len(data):
        if len(data) - offset in (4, 7) and data[offset:] in (b"\\EOT", b"\\EOT\0\0\0"):
            return addresses
        width = types.get(data[offset])
        if not width or offset + width + 3 >= len(data):
            return None
        offset += 1
        ip = ipaddress.ip_address(data[offset:offset + width])
        port = int.from_bytes(data[offset + width:offset + width + 2], "big")
        addresses.append((ip, port))
        offset += width + 2
    return None


def query_master(host, cancel):
    received = False
    addresses = set()
    try:
        sockets = socket.getaddrinfo(host, MASTER_PORT, type=socket.SOCK_DGRAM)
    except OSError:
        return received, addresses
    endpoints = {family: address for family, _, _, _, address in sockets}
    for family, address in endpoints.items():
        if cancel.is_set():
            break
        command = "getserversExt" if family == socket.AF_INET6 else "getservers"
        request = PACKET_MARKER + f"{command} {GAME_NAME} {PROTOCOL} empty full".encode("ascii")
        try:
            with socket.socket(family, socket.SOCK_DGRAM) as sock:
                sock.connect(address)
                sock.send(request)
                deadline = time.monotonic() + 1.5
                while not cancel.is_set() and (remaining := deadline - time.monotonic()) > 0:
                    sock.settimeout(remaining)
                    reply = master_addresses(sock.recv(16384))
                    if reply is not None:
                        received = True
                        addresses.update((str(ip), port) for ip, port in reply
                                         if port and ip.is_global and not ip.is_multicast)
                        if len(addresses) >= MAX_SERVERS:
                            break
        except OSError:
            continue
    return received, addresses


def info_fields(packet, response, challenge):
    header, separator, body = packet.partition(b"\n")
    if not separator or header != PACKET_MARKER + response:
        return None
    fields = body.split(b"\n", 1)[0].strip(b"\0").decode("utf-8", errors="replace").split("\\")
    if fields[0] != "" or len(fields) % 2 != 1:
        return None
    info = dict(zip(fields[1::2], fields[2::2]))
    return info if info.get("challenge") == challenge else None


def read_info(sock, command, response):
    challenge = secrets.token_hex(8)
    sock.send(PACKET_MARKER + command + b" " + challenge.encode("ascii"))
    deadline = time.monotonic() + 0.9
    while (remaining := deadline - time.monotonic()) > 0:
        sock.settimeout(remaining)
        try:
            packet = sock.recv(16384)
        except OSError:
            return None
        if (info := info_fields(packet, response, challenge)) is not None:
            return info
    return None


def number(info, field):
    value = info.get(field, "")
    return int(value) if re.fullmatch(r"[0-9]{1,4}", value) else None


def clean_label(value):
    return "".join(char for char in COLOR_CODE.sub("", value) if char.isprintable()).strip()[:100]


def query_server(address, cancel):
    if cancel.is_set():
        return None
    host, port = parse_address(address)
    try:
        endpoints = socket.getaddrinfo(host, port, type=socket.SOCK_DGRAM)
    except OSError:
        return None
    for family, _, _, _, endpoint in endpoints:
        if cancel.is_set():
            break
        try:
            with socket.socket(family, socket.SOCK_DGRAM) as sock:
                sock.connect(endpoint)
                started = time.monotonic()
                info = read_info(sock, b"getinfo", b"infoResponse")
                if not info or info.get("gamename", "").casefold() != GAME_NAME.casefold():
                    continue
                ping = round((time.monotonic() - started) * 1000)
                status = {} if cancel.is_set() else (read_info(sock, b"getstatus", b"statusResponse") or {})
        except OSError:
            continue
        build = SERVER_VERSION.match(status.get("version", ""))
        return Server(
            address, clean_label(info.get("hostname", "")) or address, clean_label(info.get("mapname", "")),
            MODES.get(number(info, "gametype"), "Unknown"), number(info, "clients"),
            number(info, "sv_maxclients"), number(info, "g_humanplayers"), ping,
            build.group(1) if build else None,
        )
    return None


def discover_servers(favorites, cancel, masters=MASTER_SERVERS):
    with ThreadPoolExecutor(max_workers=16) as pool:
        replies = pool.map(lambda host: query_master(host, cancel), masters)
        online_masters = 0
        addresses = set()
        for responded, endpoints in replies:
            online_masters += int(responded)
            addresses.update(format_address(host, port) for host, port in endpoints)
        # Always query saved servers, even when every directory is unreachable.
        candidates = sorted(favorites) + sorted(addresses.difference(favorites))[:MAX_SERVERS]
        results = pool.map(lambda address: query_server(address, cancel), candidates)
        return [server for server in results if server is not None], online_masters

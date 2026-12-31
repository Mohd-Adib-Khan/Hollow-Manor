#!/usr/bin/env python3
"""Zero-dependency UDP Room-Code Relay Server for Hollow Manor Co-Op.

Forwards UDP packets between two players sharing a 4-character room code,
working across home Wi-Fi NAT and mobile 4G/5G CGNAT with zero VPN apps.

Usage:
    python3 relay/relay_server.py [port]   # default UDP port: 54001
"""

from __future__ import annotations

import os
import secrets
import signal
import socket
import struct
import sys
import time
from dataclasses import dataclass, field
from typing import Dict, Optional, Tuple

PKT_RELAY_CREATE = 20
PKT_RELAY_CREATED = 21
PKT_RELAY_JOIN = 22
PKT_RELAY_JOINED = 23
PKT_RELAY_DATA = 24

CODE_ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"  # unambiguous (no 0/O/1/I)
ROOM_TTL_SEC = 900.0
CLEANUP_INTERVAL_SEC = 30.0
MAX_ROOMS = 500
MAX_PACKET_BYTES = 1600

Addr = Tuple[str, int]


@dataclass
class Peer:
    addr: Addr
    token: int
    last_seen: float = field(default_factory=time.monotonic)


@dataclass
class Room:
    code: str
    host: Peer
    client: Optional[Peer] = None
    last_active: float = field(default_factory=time.monotonic)


def make_code(existing: Dict[str, Room]) -> str:
    for _ in range(1000):
        code = "".join(secrets.choice(CODE_ALPHABET) for _ in range(4))
        if code not in existing:
            return code
    raise RuntimeError("No free room codes")


def _read_sfml_u8(buf: bytes, off: int) -> Optional[Tuple[int, int]]:
    if off + 1 > len(buf):
        return None
    return buf[off], off + 1


def _read_sfml_u32(buf: bytes, off: int) -> Optional[Tuple[int, int]]:
    if off + 4 > len(buf):
        return None
    return struct.unpack_from(">I", buf, off)[0], off + 4


def _make_relay_created(ok: bool, code: str) -> bytes:
    cb = code.encode("ascii")[:4].ljust(4, b" ")
    return struct.pack(">BB4s", PKT_RELAY_CREATED, 1 if ok else 0, cb)


def _make_relay_joined(ok: bool, code: str) -> bytes:
    cb = code.encode("ascii")[:4].ljust(4, b" ")
    return struct.pack(">BB4s", PKT_RELAY_JOINED, 1 if ok else 0, cb)


def run_server(port: int) -> None:
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.bind(("0.0.0.0", port))
    sock.settimeout(1.0)

    rooms: Dict[str, Room] = {}
    last_cleanup = time.monotonic()
    running = True

    def _stop(_sig: int, _frame: object) -> None:
        nonlocal running
        running = False

    signal.signal(signal.SIGINT, _stop)
    signal.signal(signal.SIGTERM, _stop)
    print(f"[HollowManor Relay] Listening on UDP 0.0.0.0:{port}", flush=True)

    while running:
        now = time.monotonic()
        if now - last_cleanup >= CLEANUP_INTERVAL_SEC:
            last_cleanup = now
            expired = [c for c, r in rooms.items() if now - r.last_active > ROOM_TTL_SEC]
            for c in expired:
                del rooms[c]

        try:
            data, addr = sock.recvfrom(MAX_PACKET_BYTES)
        except socket.timeout:
            continue
        except OSError:
            break

        if not data:
            continue

        pkt_type = data[0]
        if pkt_type == PKT_RELAY_CREATE:
            tok_res = _read_sfml_u32(data, 1)
            tok = tok_res[0] if tok_res else 0
            # Reclaim existing room if host reconnects with same non-zero token
            existing_code = None
            if tok != 0:
                for c, r in rooms.items():
                    if r.host.token == tok:
                        existing_code = c
                        r.host.addr = addr
                        r.host.last_seen = now
                        r.last_active = now
                        break
            if existing_code is not None:
                sock.sendto(_make_relay_created(True, existing_code), addr)
                continue
            if len(rooms) >= MAX_ROOMS:
                sock.sendto(_make_relay_created(False, "FULL"), addr)
                continue
            code = make_code(rooms)
            rooms[code] = Room(code=code, host=Peer(addr=addr, token=tok, last_seen=now), last_active=now)
            sock.sendto(_make_relay_created(True, code), addr)
            print(f"[ROOM +] {code} host={addr[0]}:{addr[1]} (active={len(rooms)})", flush=True)

        elif pkt_type == PKT_RELAY_JOIN:
            if len(data) < 5:
                continue
            code = data[1:5].decode("ascii", errors="ignore").upper()
            tok_res = _read_sfml_u32(data, 5)
            tok = tok_res[0] if tok_res else 0
            room = rooms.get(code)
            if room is None:
                sock.sendto(_make_relay_joined(False, code), addr)
                continue
            # Allow reconnect if same token, same address, or client slot empty/stale (>15s)
            slot_reclaimable = (
                room.client is None
                or (tok != 0 and room.client.token == tok)
                or room.client.addr == addr
                or (now - room.client.last_seen > 15.0)
            )
            if not slot_reclaimable:
                sock.sendto(_make_relay_joined(False, code), addr)
                continue
            room.client = Peer(addr=addr, token=tok, last_seen=now)
            room.last_active = now
            sock.sendto(_make_relay_joined(True, code), addr)
            sock.sendto(_make_relay_joined(True, code), room.host.addr)
            print(f"[JOIN  ] {code} client={addr[0]}:{addr[1]}", flush=True)

        elif pkt_type == PKT_RELAY_DATA:
            if len(data) < 6:
                continue
            code = data[1:5].decode("ascii", errors="ignore").upper()
            room = rooms.get(code)
            if room is None:
                continue
            room.last_active = now
            if addr == room.host.addr:
                room.host.last_seen = now
                if room.client is not None:
                    sock.sendto(data, room.client.addr)
            elif room.client is not None and addr == room.client.addr:
                room.client.last_seen = now
                sock.sendto(data, room.host.addr)

    sock.close()
    print("[HollowManor Relay] Stopped.", flush=True)


if __name__ == "__main__":
    p = int(sys.argv[1]) if len(sys.argv) > 1 else int(os.environ.get("PORT", "54001"))
    run_server(p)

#!/usr/bin/env python3
"""Zero-dependency UDP Room-Code Relay Server for Hollow Manor Co-Op (up to 4 players!).

Forwards UDP packets between a Host (slot 0) and up to 3 Clients (slots 1..3)
sharing a 4-character room code, working across Wi-Fi NAT and 4G/5G CGNAT.

Wire format:
  RelayCreate  (20): [20, token:u32]
  RelayCreated (21): [21, ok:u8, code:4B]
  RelayJoin    (22): [22, code:4B, token:u32]
  RelayJoined  (23): [23, ok:u8, code:4B, slot:u8]      (slot 0=host notified, 1..3=client)
  RelayData    (24): [24, code:4B, slot:u8, inner...]   (host->relay: slot=0xFF bcast or 1..3 unicast;
                                                         relay->host: slot=senderSlot 1..3;
                                                         relay->client: slot=0)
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

MAX_CLIENTS = 3  # Host (0) + Clients (1..3) = 4 players total
CODE_ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"
ROOM_TTL_SEC = 900.0
PEER_STALE_SEC = 18.0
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
    clients: Dict[int, Peer] = field(default_factory=dict)  # slot (1..3) -> Peer
    last_active: float = field(default_factory=time.monotonic)


def make_code(existing: Dict[str, Room]) -> str:
    for _ in range(1000):
        code = "".join(secrets.choice(CODE_ALPHABET) for _ in range(4))
        if code not in existing:
            return code
    raise RuntimeError("No free room codes")


def _read_u32(buf: bytes, off: int) -> Optional[int]:
    if off + 4 > len(buf):
        return None
    return struct.unpack_from(">I", buf, off)[0]


def _make_relay_created(ok: bool, code: str) -> bytes:
    cb = code.encode("ascii")[:4].ljust(4, b" ")
    return struct.pack(">BB4s", PKT_RELAY_CREATED, 1 if ok else 0, cb)


def _make_relay_joined(ok: bool, code: str, slot: int) -> bytes:
    cb = code.encode("ascii")[:4].ljust(4, b" ")
    return struct.pack(">BB4sB", PKT_RELAY_JOINED, 1 if ok else 0, cb, slot & 0xFF)


def _find_or_assign_slot(room: Room, addr: Addr, tok: int, now: float) -> Optional[int]:
    # 1) Reclaim matching token or same address
    for slot, p in room.clients.items():
        if (tok != 0 and p.token == tok) or p.addr == addr:
            return slot
    # 2) Free slot 1..MAX_CLIENTS
    for slot in range(1, MAX_CLIENTS + 1):
        if slot not in room.clients:
            return slot
    # 3) Reclaim stale slot (>18s silent)
    for slot, p in room.clients.items():
        if now - p.last_seen > PEER_STALE_SEC:
            return slot
    return None


def _client_slot_by_addr(room: Room, addr: Addr) -> Optional[int]:
    for slot, p in room.clients.items():
        if p.addr == addr:
            return slot
    return None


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
    print(f"[HollowManor Relay] Listening on UDP 0.0.0.0:{port} (max 4 players/room)", flush=True)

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
            tok = _read_u32(data, 1) or 0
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
            tok = _read_u32(data, 5) or 0
            room = rooms.get(code)
            if room is None:
                sock.sendto(_make_relay_joined(False, code, 0), addr)
                continue
            slot = _find_or_assign_slot(room, addr, tok, now)
            if slot is None:
                sock.sendto(_make_relay_joined(False, code, 0), addr)
                continue
            room.clients[slot] = Peer(addr=addr, token=tok, last_seen=now)
            room.last_active = now
            sock.sendto(_make_relay_joined(True, code, slot), addr)
            sock.sendto(_make_relay_joined(True, code, slot), room.host.addr)
            print(f"[JOIN  ] {code} P{slot + 1} client={addr[0]}:{addr[1]}", flush=True)

        elif pkt_type == PKT_RELAY_DATA:
            if len(data) < 7:
                continue
            code = data[1:5].decode("ascii", errors="ignore").upper()
            target_slot = data[5]
            payload = data[6:]
            room = rooms.get(code)
            if room is None:
                continue
            room.last_active = now

            if addr == room.host.addr:
                room.host.last_seen = now
                out = struct.pack(">B4sB", PKT_RELAY_DATA, data[1:5], 0) + payload
                if target_slot == 0xFF:
                    for p in list(room.clients.values()):
                        sock.sendto(out, p.addr)
                elif target_slot in room.clients:
                    sock.sendto(out, room.clients[target_slot].addr)
            else:
                sender_slot = _client_slot_by_addr(room, addr)
                if sender_slot is not None:
                    room.clients[sender_slot].last_seen = now
                    out = struct.pack(">B4sB", PKT_RELAY_DATA, data[1:5], sender_slot) + payload
                    sock.sendto(out, room.host.addr)

    sock.close()
    print("[HollowManor Relay] Stopped.", flush=True)


if __name__ == "__main__":
    p = int(sys.argv[1]) if len(sys.argv) > 1 else int(os.environ.get("PORT", "54001"))
    run_server(p)

# Hollow Manor — Free UDP Room-Code Relay

Zero-dependency Python 3 UDP relay (~140 lines) that lets two players connect over the internet (**PC ↔ Android** or **Phone ↔ Phone**) using a **4-character room code** (e.g. `K7Q2`), with **no VPN or third-party app installs** for players.

## Option A — Test locally (same machine or LAN)
```bash
python3 relay/relay_server.py 54001
```

## Option B — Deploy FREE on Fly.io (~2 minutes)
```bash
cd relay
fly launch --copy-config --no-deploy
fly deploy
```
Note your app hostname (e.g. `hollow-manor-relay.fly.dev`).

## Option C — Deploy FREE on Oracle Cloud Always Free VM
```bash
# Open UDP port 54001 in Oracle Security List + VM firewall, then:
python3 relay/relay_server.py 54001
```

## Pointing the game to your relay
Create `relay.cfg` beside `build/DungeonGame` (or set `HM_RELAY_HOST` / `HM_RELAY_PORT` env vars):
```
your-relay-host.example.com 54001
```
Or bake it into both PC and Android builds at compile time via `-DHM_DEFAULT_RELAY_HOST="your-relay-host.example.com"`.

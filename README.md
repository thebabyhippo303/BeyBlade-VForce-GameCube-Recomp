# Beyblade VForce: Super Tournament Battle · GameCube to Linux

A native static-recompilation port of **Beyblade VForce: Super Tournament
Battle** (GameCube, `GBTE70`) built with the TNRP method: the game's
PowerPC code is lifted ahead of time to C (**Nimbus Lifter Kit 07**) and
compiled to a native module, and a fresh host supplies guest RAM, the
Flipper device registers, timing/interrupts, pads, memory card, disc and
the audio DSP's work. Graphics go only through **Eye of Providence (EoP)**,
the TNRP Vulkan renderer, opened as a GX window session. There is no
emulator and no interpreter anywhere in this tree, and no fallback path:
an unlifted guest address, an unknown device register or an unrecognised
DSP command is a loud stop that names itself.

## Tournament gameplay

| | |
|---|---|
| ![Title screen with New Game and Continue](docs/screenshots/title.png) | ![The BBA hall: walking to the Tournament entrance](docs/screenshots/hall.png) |
| ![The launch scene: "Here goes!" while the spin counter climbs](docs/screenshots/launch.png) | ![Dragoon V and Flash Leopard 2 colliding: "Feel the shock of the collision!!"](docs/screenshots/battle.png) |
| ![Ozuma's Bit-Beast attack against our Defense](docs/screenshots/bit-beast.png) | ![Our Bit-Beast on B: "Go, my Bit Beast!"](docs/screenshots/go-bit-beast.png) |
| ![Against Ray in the dark stadium, our Bit-Beast on Offense](docs/screenshots/ray-stadium.png) | ![A round ends: Sleep Out, "It stopped spinning! Game over!"](docs/screenshots/sleep-out.png) |

All pictures are from the native port in the EoP window on Linux, played
live with the keyboard (tournament matches against Ozuma and Ray).

## No game code or assets are in this repository

You need your own disc of the USA release (`GBTE70`): a plain ISO, an NKit
ISO, or the 7z/zip archive it came in. Setup checks the game ID and the
SHA-256 of its `main.dol`. Everything made from the disc (the lifted C, the
compiled cores, saves, renderer caches) is written to `../work` next to this
checkout and is never committed (see `.gitignore`).

## Requirements

- Linux x86-64 with a Vulkan driver (the renderer needs `libvulkan.so.1`,
  `libpng16` and `libfreetype`; see EoP's `REQUIREMENTS.txt`).
- Clang 20 (or clang), CMake 3.25+, Ninja, Python 3.12+, git, curl, patch,
  binutils (`nm`).
- For the launcher window: `python3-gi` with GTK 3. For archives: `7z`.

On Ubuntu:

```sh
sudo apt-get install build-essential git cmake ninja-build clang-20 python3 python3-gi \
  gir1.2-gtk-3.0 p7zip-full curl libvulkan1 libpng16-16t64 libfreetype6
```

## Quick start

```sh
# 1. Once: download Eye of Providence 0.1.1 (checksum pinned), build the host,
#    unpack and check your disc, lift and compile the game (all into ../work).
scripts/setup.sh "/path/to/your/Beyblade disc or archive"

# 2. Play: the graphical launcher ...
scripts/launcher.sh
#    ... or straight from the command line
scripts/run.sh

# optional: a "Play Beyblade VForce" desktop entry with your disc's banner as icon
scripts/desktop.py
```

The lift (Nimbus Lifter, pinned) makes one native core: `main.dol` plus the
game's two REL modules, `menu.rel` and `battle.rel`, built into the same
`.so`. It takes a few minutes and about 300 MB in `../work`. To build Eye of
Providence from source instead of downloading the release, run
`EOP_FROM_SOURCE=1 scripts/setup.sh …` (see its `BUILD.md`; about half an
hour). `EOP_LIB=/path/to/libsagas_live_graphics.so` uses a library you
already have.

### Launcher

![The launcher: disc, renderer, host and game ready; internal resolution, full screen, vertical sync, overlay and volume](docs/screenshots/launcher.png)

**Choose disc…** takes an ISO, NKit ISO or an archive (unpacked once into
`../work/disc`); the cover is your disc's own banner. **Set up…** runs
`scripts/setup.sh` with a live log. **PLAY** starts the game with the
settings on the right: internal resolution 1x to 6x, full screen, vertical
sync, the performance overlay and volume. These are Eye of Providence
settings: the launcher writes them to the renderer's files in
`../work/eop/user` before each start, and the in-game **F1** menu changes the
same files. **Controls** lists the keys, **Saves folder** opens
`../work/saves`. If the game stops, the launcher shows the last lines of its
log (kept in `../work/logs`).

## Controls

| Keyboard | GameCube |
|---|---|
| Arrow keys | Control stick |
| `X` | A: talk, launch, legend power on hits |
| `Z` | B: run, Bit-Beast attack or dodge, Bit-Beast launch |
| `C` / `S` | X / Y |
| `D` | Z: camera |
| `Q` / `W` | L / R |
| `Return` | Start: pause |
| `F1` / `F3` / `F11` | Renderer menu / performance overlay / full screen |

A controller works as player 1 (through the renderer's SDL3 input; bind
buttons in F1 → Controls). A second, third and fourth controller attach to
the game's channels 2-4 for the multiplayer modes.

- **Lobby:** the stick walks (B runs), A talks. Walk to *Tournament* or
  *Free Battle* to start a match.
- **Launch:** after the Gimmick screen ("Push A") and the 3-2-1 countdown,
  your INDICATOR bar fills gold during "Let it…": press **A** while it
  fills, before "Rip!". Pressing during the countdown, or too late, is a
  missed launch (a point to the opponent). **B** instead of A is a Bit-Beast
  launch when Legend Power is full.
- **Battle:** the stick steers, A on a hit builds Legend Power, B fires your
  Bit-Beast (or dodges the opponent's), Z switches the camera.

## Status

**Fights are playable natively**: tournament matches with launches,
collisions, Bit-Beast attacks on both sides and Sleep Out results, driven
live in the EoP window on Linux; the game's MusyX/AX audio frames are mixed
by the host; the memory card creates the game's save and reads it back.
Not yet verified: continuing a saved player after a restart, a second
controller in a 4-player mode (the channels attach, no game was played that
way), Windows/Android, netplay, and listening to the audio.
`docs/STATUS.md` has the exact verified list and the open faults.

## Performance

PERFORMANCE_PLACEHOLDER

## Replay and diagnostics

Run options: `--frames N`, `--seconds N`, `--uncapped`, `--status-every N`,
`--trace-{mmio,spr,di,si,dsp,exi} N`, `--save-dir DIR`, `--card-a FILE`,
`--eop-dir DIR`; see `build/beyblade-gc --help`. `scripts/run.sh` passes
any of them through.

The pad of channel 1 can be recorded and replayed by video field:
`BEY_PAD_RECORD=FILE` writes `FIELD BUTTONS X Y` lines,
`BEY_PAD_REPLAY=FILE` plays them back and then hands the pad back to live
input. A run is deterministic, so a recorded route replays exactly; give
each replay its own empty `--save-dir`. Other switches: `BEY_TRACE_PAD`,
`BEY_TRACE_MC` (memory-card commands), `BEY_TRACE_PERF` (the overlay's
numbers once a second), `BEY_DUMP_RAM=FILE` (guest RAM at a loud stop).

## Smoke test

```sh
tests/smoke.sh ../work/ppc/native/*.so /path/to/disc.iso /path/to/libsagas_live_graphics.so 120
ctest --test-dir build --output-on-failure   # Hashi gc-dev contract test
scripts/gate.sh                               # source rules (EoP required, no FIFO path)
```

## Source layout

| Path | What |
|---|---|
| `host/gc_host.cpp` | The host: DOL/disc loader, Flipper device model (CP/PE/VI/PI/MI/DSP+ARAM+AI/DI/SI/EXI/GP), timing and interrupts, EoP session (Direct GX records, audio, pads, overlay numbers), memory card, IPL RTC/SRAM/font, REL core switching |
| `host/gc_ax.cpp` | The AX DSP microcode's frame work: SDK and MusyX command lists, voice decode (ADPCM/PCM), resampling, mixing, AI-DMA output |
| `lift/` | Lift profiles: the main one (with the two REL modules as `images`), one per REL, and the Direct GX descriptors |
| `launcher/launcher.py` | The GTK launcher (`--check` prints what is ready without a window) |
| `scripts/setup.sh` · `run.sh` · `launcher.sh` · `desktop.py` | One-time setup, command-line play, the launcher, a desktop entry |
| `scripts/build_eop.sh` · `build_host.sh` · `make_core.sh` | The renderer (release download or source build), the host, the lift |
| `scripts/beydisc.py` | Disc check, archive import, banner |
| `scripts/gate.sh` | Source gate: EoP required, no FIFO or emulator path |
| `third_party/hashi/` | Vendored Hashi components (MIT): `gc-dev` (DTK, memory card, SRAM) and `gc-cheats` |
| `docs/PORTING.md` · `docs/STATUS.md` | How each piece was built · what is verified |

## Timeline

Times from this repository's history (CST), from the first commit.

- **T+0 (12-17 20:40)** — The template: Kit 07 lift of `main.dol` (2,345
  functions), a fresh GPLv3 host, the EoP window session.
- **T+1h51m** — Boot: typed Direct GX stream with no FIFO path, boot block,
  disc, video, pixel engine, audio interface and timer fixes; intro movies,
  title and menus in the window.
- **T+2h08m** — `menu.rel` lifted for its run-time link
  address and switched by PC; the BBA hall, Free Battle menus and
  character select.
- **T+2h31m** — `battle.rel` core, pad record/replay; the tournament route
  reaches the Gimmick screen and the battle HUD.
- **T+3h18m** — The game hung at round 2 waiting for a sound to end: the AX
  DSP's frames (SDK and MusyX lists) are now done by the host. **First
  natively played fight**: launch, collisions, both Bit-Beasts, Sleep Out.
- **T+3h25m** — The memory card raises its interrupt after erase and program:
  the game creates its save and reads it back.
- **T+3h42m** — Second live run: matches against Ray and Goki, launches
  timed off the INDICATOR bar.
- **12-18 night** — Overlay numbers for EoP's performance overlay, pacing
  under a time limit, controllers on channels 2-4, the GTK launcher, setup
  and run scripts, disc check and archive import, EoP 0.1.1 release download,
  and a clean-room `setup.sh` run from the original archive.
- **12-18 ~02:00** — One native core: the Nimbus Lifter gained an `images`
  option (taught by this game), so `main.dol`, `menu.rel` and `battle.rel`
  are lifted into a single `.so`; the kit patch this repository carried is
  now part of the lifter (commit `709d190`).

## License and provenance

The host, scripts, launcher and documents are **GPL-3.0-only** (`LICENSE`).
The vendored Hashi components keep their MIT notice
(`third_party/hashi/LICENSE-MIT.txt`). Nimbus Lifter (pinned Kit 07 commit),
Eye of Providence (0.1.1 release) and the game disc are not bundled and stay
under their own terms. The AX and MusyX command handling was written from
the CPU side of the public SDK reconstruction and the public MusyX runtime
(AxioDL, CC0); no emulator code is used. Exact revisions, digests and
borrowed components are in `PROVENANCE.md`; the rules this port follows
(native lift only, one renderer, loud stops, game data outside the tree)
are in `docs/PORTING.md`.

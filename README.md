# Beyblade VForce: Super Tournament Battle · GameCube to Linux - Windows & Android coming soon

If you stumbled upon this you are viewing a live experiment! Hopefully your favorite games will be finished by us or others (feel free to fork!) Windows and Android come soon. Visit us @ nimbusrecomp.org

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
| ![Free Battle against Tyson: the Gimmick screen, overlay at 60 FPS](docs/screenshots/gimmick-tyson.png) | ![A missed launch: "Oh no! Launch missed!!", both blades in the stadium](docs/screenshots/missed-launch.png) |

All pictures are from the native port in the EoP window on Linux, played
live with the keyboard (tournament matches against Ozuma and Ray). The last
row is a Free Battle against Tyson, started from the launcher with the Eye of
Providence 0.1.4 release.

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
# 1. Once: download Eye of Providence 0.1.6 (checksum pinned), build the host,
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

![The launcher: disc, renderer (Eye of Providence 0.1.4 release), host and game ready; internal resolution, full screen, vertical sync, overlay and volume](docs/screenshots/launcher.png)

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

All numbers in this section were measured with the Eye of Providence
**0.1.2** release. They have not been re-measured on 0.1.4, 0.1.5 or 0.1.6, which
setup now downloads.

**Correction (later on 12-18).** The host fired the second VI display
interrupt of each frame half a line early, so this game, which renders a
full picture every field into alternating buffers, had only every other
picture shown: 30 on screen while it rendered 60. The tables further down
were measured before that fix and count rendered pictures. The host is
fixed (the overlay now reads 60 FPS in battle) and GPU sync is now
deterministic, so a replay is exact. Re-measured since, whole recorded route
(registration, hall, tournament, battle; 21,000 fields), uncapped, Eye of
Providence 0.1.2 release, renderer at 1×. Each arm turns one thing off;
every deterministic arm replays the identical route (20,849 pictures):

| Arm | Avg FPS | 1% low | Lowest second | Frame ms p99 |
|---|---|---|---|---|
| everything on (two runs) | 304.0 / 304.1 | 127.0 / 127.5 | 130 / 131 | 7.9 / 7.8 |
| core at `-O0` | 63.6 | 31.7 | 7 | 31.5 |
| original-texture cache at 64 MiB (EoP 0.1.1 limit) | 137.3 | 7.3 | 1 | 137.9 |
| no idle-loop skip | 263.8 | 125.1 | 91 | 8.0 |
| no thread placement | 291.4 | 114.7 | 127 | 8.7 |
| no 2 MiB pages | 301.7 | 128.2 | 116 | 7.8 |
| no deterministic GPU sync | 348.6 | 131.2 | 130 | 7.6 (a different match: not exact) |

At real speed the overlay shows 60 FPS, Speed 100% and Max 466–486%
(headroom) in the tournament. A real-speed frame-time table on a new route
recorded under deterministic sync is still to do; the route used above was
recorded before the sync existed, so in the battle stretch it replays a
different (but every time the same) sequence of Gimmick screens and launches
than the one played.

Measured 2026-12-18 on the laptop (Intel Core Ultra 7 155H, Arc
graphics, Linux, 15 GB), with the Eye of Providence **0.1.2 release** and
the `-O2` core `setup.sh` builds. Every run replays the same recorded
tournament route (21,000 video fields = 350 guest seconds: boot, hall,
menus, battle intro and a battle in the stadium) from an empty card, with
the performance overlay on. FPS counts **game pictures** (display copies
to the XFB; this game makes up to one full 640×448 picture a field), timed from
`BEY_FRAME_LOG`; 1% low is the FPS of the slowest 1% of frame times.

**At real speed** (what you play; renderer at 1×, 640×480):

| Stretch | Avg FPS | 1% low | Lowest second | Frame ms p50 / p99 |
|---|---|---|---|---|
| Hall and menus | 59.2 | 30.3 | 49 | 16.4 / 33.0 |
| Battle intro | 59.0 | 30.3 | 49 | 16.7 / 33.0 |
| Stadium (battle) | **59.7** | **52.5** | 48 | 16.2 / 19.1 |

Through the launcher at its default 2× (1280×960) the same route gives the
same picture: stadium 59.7 FPS average, 1% low 52.4, frame ms p99 19.1;
the overlay showed Speed 100% and Max 253% (headroom) in the stadium.

![Stadium at 2× through the launcher, performance overlay on](docs/screenshots/performance-overlay.png)

The 33 ms frames in the hall and intro are the game's own 30-picture
moments (the same before and after this pass); the one long frame of the
route (250 ms) is a load during the boot logos.

**Uncapped** (how much headroom there is; `--uncapped`, renderer at 1×,
Vulkan present mode Mailbox because this laptop's driver refused Immediate):

| Stretch | Avg FPS | 1% low | Frame ms p50 / p99 / max |
|---|---|---|---|
| Hall and menus | 544 | 335 | 1.7 / 3.0 / 52.5 |
| Battle intro | 352 | 158 | 2.7 / 6.3 / 75.2 |
| Stadium | **376** | **213** | 2.6 / 4.7 / 37.1 |
| Whole route | 400 | 201 | 2.3 / 5.0 / 80.2 |

The whole route ran in 49 s instead of 350 s (7× real time).

**Where it came from.** Before this pass the same route ran at 43.6 FPS
average uncapped with a 1% low of 7.4, and at real speed the battle intro
fell to 5–6 FPS. Each lever was measured with only that lever turned off,
whole route, uncapped (two runs with everything on differ by about 10%):

| Turned off | Avg FPS | 1% low |
|---|---|---|
| nothing (two runs) | 385 / 422 | 195 / 210 |
| original-texture cache back to 64 MiB (EoP 0.1.2 source with `GC_TEX_ORIG_MB=64`, i.e. the 0.1.1 limit) | 239 overall; **stadium 3.2** | 49.6; stadium 2.0 |
| core at `-O0` instead of `-O2` | 73.8 | 45.1 |
| idle-loop skip | 282 | 164 |
| thread placement (CPU thread on its own P-core, renderer on E-cores) | 352 | 173 |
| 2 MiB pages for the core's code and guest RAM | 417 | 222 (no measurable gain here: this laptop gave only 2 of 52 MiB) |

- **Renderer texture cache (the stutter at transitions).** Profiling showed
  the renderer's GPU thread at about 93% of a core decoding textures while
  the GPU itself was 25% busy. Eye of Providence 0.1.1 kept decoded original
  textures in a fixed 64 MiB / 512-entry cache; this game's battle uses
  about 390 MiB in about 690 textures, so every picture evicted and decoded
  them again (about 250 ms a picture). Fixed in Eye of Providence and
  released as 0.1.2, see "Changes made to Eye of Providence".
- **`-O2` core.** The lifter's default is `-O0` (a debugging build);
  `make_core.sh` now asks for `-O2` (`BEY_OPT` overrides).
- **Idle-loop skip.** Before, 45% of the CPU thread's time went to the SDK
  idle loop spinning (`0x8004F0B4`); `--idle` jumps to the next event
  instead.
- **Thread placement** puts the CPU thread on the fastest P-core with its
  sibling free and the renderer's threads on the E-cores (`BEY_PLACE=off`
  turns it off).

**What limits it now.** Uncapped, the CPU thread is no longer the limit:
the renderer's GX thread is about 97% and its GPU thread 100% busy. The
next work is in the renderer, not this host.

**The overlay's FPS row** counts pictures that reach the screen. Before the
VI fix it showed 30 here, and it was right: only every other rendered
picture was shown. It now shows 60.

Not measured yet: Windows and Android (no builds of this port for them
yet), PGO/BOLT, and the paced run through the launcher on other machines.

## Replay and diagnostics

Run options: `--frames N`, `--seconds N`, `--uncapped`, `--status-every N`,
`--trace-{mmio,spr,di,si,dsp,exi} N`, `--save-dir DIR`, `--card-a FILE`,
`--eop-dir DIR`, `--idle ADDR:SDA`; see `build/beyblade-gc --help`.
`scripts/run.sh` passes any of them through and sets `--idle` for this
game's idle loop. `--frames` and `--seconds` only stop a run; only
`--uncapped` lifts the real-speed pacing.

The pad of channel 1 can be recorded and replayed by video field:
`BEY_PAD_RECORD=FILE` writes `FIELD BUTTONS X Y` lines,
`BEY_PAD_REPLAY=FILE` plays them back and then hands the pad back to live
input. A run is deterministic, so a recorded route replays exactly; give
each replay its own empty `--save-dir`. Other switches: `BEY_TRACE_PAD`,
`BEY_TRACE_MC` (memory-card commands), `BEY_TRACE_PERF` (the overlay's
numbers once a second), `BEY_DUMP_RAM=FILE` (guest RAM at a loud stop).

Performance switches: `BEY_DET_SYNC=0` raises GPU draw-done / token
interrupts when the renderer reports them instead of at the emulated point
that published them (faster, but replays are no longer exact);
`BEY_TRACE_VI=LO:HI` prints every VI register access in that field range;
`BEY_FRAME_LOG=FILE` writes one line per game
picture (field, monotonic ns, REL module, draws) for frame-time statistics;
`BEY_TRACE_FIN=LO:HI` prints, for each field in that range, the GPU sync
state (draw-done and token requests against completions, display copies
with their source size and destination, the VI buffer registers); `BEY_PLACE=off` leaves thread placement to the
scheduler; `BEY_HUGETEXT=0` / `BEY_HUGERAM=0` keep the core's code / guest
RAM on 4 KiB pages (use `BEY_HUGETEXT=0` when profiling, so `perf` can name
the core's functions).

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
| `third_party/hashi/` | Vendored Hashi components (GPL-3.0): `gc-dev` (DTK, memory card, SRAM) and `gc-cheats` |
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
- **12-18 ~03:00** — Performance pass: the core is compiled at `-O2`, the
  SDK idle loop is skipped, the CPU thread gets its own P-core and the
  renderer's threads the E-cores, and the core's code is put on 2 MiB pages.
  Profiling showed the crawl at transitions was the renderer's texture
  cache: Eye of Providence kept decoded original textures in a fixed 64 MiB,
  and this game's battle needs about 390 MiB, so it decoded the same
  textures again every picture. Fixed in Eye of Providence itself and
  released as v0.1.2 (see "Changes made to Eye of Providence").
- **12-18 ~05:00** — VI display interrupts fire on the half-line their HCT
  selects: the game's 60 pictures a second all reach the screen (it showed
  30 before). GPU draw-done and tokens are raised deterministically, so a
  replay is exact. The overlay's host statistics match the renderer's layout
  again (`gpu_wait` was dropped in the first performance commit).
- **12-18 ~19:20** — Setup pins the Eye of Providence 0.1.4 release. Played
  through the launcher with it on the laptop: a Free Battle against Tyson
  (Gimmick screen, countdown, rounds in the stadium; both launches missed,
  Tyson won 2-0 and his WIN card showed) with no loud stop.

## Changes made to Eye of Providence

This port needed one change in the renderer, made in Eye of Providence's
own repository and released there, so the port uses an unmodified
release:

- **0.1.2** (EoP commit `0f2509e`): the cache of decoded original textures
  is sized from available memory (256–1024 MiB, Android 128–512 MiB, 8192
  entries) instead of a fixed 64 MiB / 512 entries. All 69 EoP tests pass
  and its trial scene renders pixel-identical to 0.1.1. Details and
  measurements: `PROVENANCE.md`.

The port has since moved to later releases. Their changes were not made for
this port:

- **0.1.3** (EoP commit `7607433`): `sagas_gx_efb_peek_z`, GXPeekZ for hosts.
- **0.1.4** (tag commit `c0dd6c3`): TMEM preload fixes (`8d5b4ef`,
  `09f3cde`) and NaN light attenuation (`b6b670d`). All 69 EoP tests pass
  and its trial scene renders pixel-identical to 0.1.3.
- **0.1.5** (tag commit `2da1430`): the CPU-written XFB (`49ef132`,
  `1824c61`, `2da1430`), made for the Dino Thunder, Finding Nemo and Cars
  movies. All 69 EoP tests pass and its trial scene renders pixel-identical
  to 0.1.4; this game's boot was checked on it off screen (2,373 frames, no
  flashed frame).
- **0.1.6** (tag commit `d5b8fdf`): a texture copy sampled through a larger
  descriptor sits at its top-left, made for the Budokai shadows.
  `build_eop.sh` pins this release; this game was not re-run on it.

## License and provenance

The host, scripts, launcher and documents are **GPL-3.0-only** (`LICENSE`).
The vendored Hashi components are GPL-3.0, as upstream Hashi now is
(`third_party/hashi/LICENSE`). Nimbus Lifter (pinned Kit 07 commit),
Eye of Providence (0.1.6 release) and the game disc are not bundled and stay
under their own terms. The AX and MusyX command handling was written from
the CPU side of the public SDK reconstruction and the public MusyX runtime
(AxioDL, CC0); no emulator code is used. Exact revisions, digests and
borrowed components are in `PROVENANCE.md`; the rules this port follows
(native lift only, one renderer, loud stops, game data outside the tree)
are in `docs/PORTING.md`.

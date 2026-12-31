<div align="center">

# Beyblade VForce: Super Tournament Battle

**Native static recompilation of *Beyblade VForce: Super Tournament Battle* (GameCube, USA · `GBTE70`)**

[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE)
[![Release: v0.2.5](https://img.shields.io/badge/Release-v0.2.5%20(Linux%20%2B%20Windows%20%2B%20Android)-brightgreen)](https://github.com/thebabyhippo303/BeyBlade-VForce-GameCube-Recomp/releases/tag/v0.2.5)
[![Platform](https://img.shields.io/badge/platform-Linux%20x86--64%20%7C%20Windows%2011%20x64%20%7C%20Android%20arm64-2f81f7.svg)](#quick-start)
[![Host: Kami-No-Shinden](https://img.shields.io/badge/host-Kami--No--Shinden%206d4b543-8957e5.svg)](https://github.com/thebabyhippo303/Kami-No-Shinden)
[![Lifter: Nimbus Lifter](https://img.shields.io/badge/lifter-Nimbus%20Lifter%20Kit%2007-d29922.svg)](https://github.com/thebabyhippo303/Nimbus-Lifter)
[![Renderer: Eye of Providence](https://img.shields.io/badge/renderer-Eye%20of%20Providence%20v0.1.26-0e8a16.svg)](https://github.com/thebabyhippo303/eye-of-providence)
[![Multiplayer](https://img.shields.io/badge/multiplayer-Local%20%2B%20UDP%20LAN%20lockstep-8957e5.svg)](#status)
[![Visit nimbusrecomp.org](https://img.shields.io/badge/web-nimbusrecomp.org-ff69b4.svg)](https://nimbusrecomp.org)

<br>

<img src="docs/screenshots/battle.png" alt="Dragoon V and Flash Leopard 2 colliding natively in Beyblade VForce" width="760">

*Dragoon V and Flash Leopard 2 colliding natively through **Eye of Providence** (Direct GX, zero emulation, zero interpreter fallback).*

</div>

---

> **Playability Status:** Mostly playable according to DecompBuddy standards. A finished playthrough has not been completed yet.

> **Android Touch Controls:** On-screen touch controls are available in every game on Android — and always have been — alongside Bluetooth/USB controllers and handheld rumble (`F1` / on-screen Eye button → **Controls**). Any source reporting on a week-old `v0.1.x` build as an official release or claiming touch controls are missing is fake news; nothing has been publicly announced outside our personal subreddit (~12 weekly visitors).

## Standalone Single-File Releases

This standalone release was built as a streamlined single-file port packaging system for **Linux x86-64 (`.run`)**, **Windows x64 (`.exe`)**, and **Android arm64 (`.apk`)**.

- **More efficient & lightweight:** each game ships as one self-contained standalone launcher instead of a full multi-console hub, with direct intake for `.iso`, `.gcm`, `.nkit.iso`, `.rvz`, `.wia`, `.ciso`, `.gcz`, `.zip`, `.7z`, and `.rar` discs.
- **Pre-built Aurora shader warmup:** ships with a verified initial Aurora shader pipeline table (`initial_pipeline_cache.db`, **31 pipelines**) precompiled at startup so shaders warm up before gameplay begins, while any unseen shaders still compile seamlessly on demand.
- **Same-day upgrades across every port:** because every title shares the same open packaging pipeline, once shader tooling or any new host, renderer, or launcher feature is integrated, **all ports can be updated together quickly** so every game receives the update together.

**Related standalone GameCube ports:**
[Beyblade VForce: Super Tournament Battle](https://github.com/thebabyhippo303/BeyBlade-VForce-GameCube-Recomp) (`GBTE70`) · [Darkened Skye](https://github.com/thebabyhippo303/Darkened-Sky-Recomp) (`GDQE7L`) · [Finding Nemo](https://github.com/thebabyhippo303/Finding-Nemo-Recomp) (`GNEE78`) · [Disney-Pixar Cars](https://github.com/thebabyhippo303/Cars-Recomp-GC-Bringup) (`GKJE78`) · [Hello Kitty Roller Rescue](https://github.com/thebabyhippo303/Hello-Kitty-Roller-Rescue-GC-Recomp) (`GH6EAF`) · [TMNT 3: Mutant Nightmare](https://github.com/thebabyhippo303/TMNT3-GC-RECOMP) (`G3QEA4`) · [Samurai Jack: The Shadow of Aku](https://github.com/thebabyhippo303/Samurai-Jack-The-Shadow-of-Aku-GC-Recomp) (`GJCE8P`) · [BIONICLE Heroes](https://github.com/thebabyhippo303/Bionicle-heros-recomp) (`GVHE4F`) · [Power Rangers: Dino Thunder](https://github.com/thebabyhippo303/Power-Rangers-Dino-Thunder-Recomp) (`GRUE78`) · [BIONICLE](https://github.com/thebabyhippo303/Bionicle-GC-Recomp) (`GVOE69`) · [Teenage Mutant Ninja Turtles (2003)](https://github.com/thebabyhippo303/TMNT-GC-RECOMP) (`GTFEA4`) · [Battalion Wars](https://github.com/thebabyhippo303/Batallion-Wars-recomp) (`G8WE01`) · [Army Men: RTS](https://github.com/thebabyhippo303/Army-Men-RTS-Recomp-) (`GARE5H`) · [Godzilla: Destroy All Monsters Melee](https://github.com/thebabyhippo303/Godzilla-KOAM-GC-Recomp) (`GZDE70`) · [Harvest Moon: A Wonderful Life](https://github.com/thebabyhippo303/Harvest-Moon-AWL-GC-RECOMP) (`GYWEE9`) · [TMNT 2: Battle Nexus](https://github.com/thebabyhippo303/TMNT2-GC-RECOMP) (`GNIEA4`) · [Dragon Ball Z: Sagas, Budokai & Budokai 2](https://github.com/thebabyhippo303/SAGAS-BK-BK2-RECOMP-Rebuilt-on-the-new-Dev-Stack-to-feed-the-other-ports-made-with-it-) (`GZEE70`/`GD7E70`/`GZ3E70`) · **[TNRP GameCube Vault](https://github.com/thebabyhippo303/TNRP-GameCube-Vault)** (all 19 games in one package)

---

If you stumbled upon this, you are viewing a live experiment — feel free to fork and follow along at **[nimbusrecomp.org](https://nimbusrecomp.org)**!

A native static-recompilation port of **Beyblade VForce: Super Tournament Battle** (GameCube, `GBTE70`) built with the TNRP method: the game's PowerPC code (`main.dol`, `menu.rel`, and `battle.rel`) is lifted ahead of time to C (**Nimbus Lifter Kit 07**) and compiled into a single native module. A clean GPL-3.0 host supplies guest RAM, Flipper device registers, timing/interrupts, pads, memory card, disc, LAN input lockstep, and AX/MusyX audio DSP mixing. Graphics go exclusively through **Eye of Providence (EoP)**, the TNRP Vulkan renderer, opened as a Direct GX window session. There is no emulator and no interpreter anywhere in this tree, and no fallback path: an unlifted guest address, an unknown device register, or an unrecognised DSP command is a loud stop that names itself.

> **No game code or assets are in this repository.** Supply your own USA release disc (`GBTE70`: plain ISO, NKit ISO, or `.7z`/`.zip` archive). Setup checks the game ID and the SHA-256 of `main.dol`. Everything generated from the disc lives outside this checkout in `../work/` (see `.gitignore`).

---

## Cross-Platform `KMGL` LAN Lockstep (`Windows 11 x64` ↔ `Linux x86-64`)

| `1P` Host — Windows 11 x64 (`GBTE70.dll`) | `2P` Joiner — Linux x86-64 (`GBTE70.so`) |
| :---: | :---: |
| <img src="docs/screenshots/windows-lan-battle-royal.png" alt="Beyblade VForce Windows 11 P1 host in 4P Battle Royal over KMGL LAN lockstep" width="380"> | <img src="docs/screenshots/linux-lan-battle-royal.png" alt="Beyblade VForce Linux x86-64 P2 joiner in 4P Battle Royal over KMGL LAN lockstep" width="380"> |
| `59.7 FPS` · `140%` max · `71% CPU` · `Ping 18 ms (p95 35) delay 3 direct` | `59.9 FPS` · `171%` max · `58% CPU` · `Ping 18 ms (p95 33) delay 3 direct` |

*Multi-REL (`main.dol` + `menu.rel` + `battle.rel`, `-O3` + `psfast`, `1280×960`): New Game → BBA registration → 3D BBA Hall → 4P Battle Royal (`1P` Windows + `2P` Linux + `3P` Kai CPU + `4P` Dunga CPU) → live 4-blade stadium collision combat → clean disconnect (`The other player left.`). **1,320/1,320 consecutive 24 MiB guest-RAM hash checks matched** across **`81,379` fields (`22.6 min`)**, **`22,292,465` typed Direct GX draws**, **`0` FIFO bytes**, **`0` desyncs**, and **`0` loud stops**.*

---

## Tournament Gameplay Gallery

| | |
| :---: | :---: |
| ![Title screen with New Game and Continue](docs/screenshots/title.png) <br> *Title screen — New Game & Continue* | ![The BBA hall: walking to the Tournament entrance](docs/screenshots/hall.png) <br> *BBA hall — walking to the Tournament entrance* |
| ![The launch scene: "Here goes!" while the spin counter climbs](docs/screenshots/launch.png) <br> *Launch scene — spin counter climbing* | ![Dragoon V and Flash Leopard 2 colliding: "Feel the shock of the collision!!"](docs/screenshots/battle.png) <br> *Dragoon V vs. Flash Leopard 2 collision* |
| ![Ozuma's Bit-Beast attack against our Defense](docs/screenshots/bit-beast.png) <br> *Ozuma's Bit-Beast attack vs. Defense* | ![Our Bit-Beast on B: "Go, my Bit Beast!"](docs/screenshots/go-bit-beast.png) <br> *Bit-Beast activation on `B`* |
| ![Against Ray in the dark stadium, our Bit-Beast on Offense](docs/screenshots/ray-stadium.png) <br> *Dark stadium vs. Ray — Bit-Beast on Offense* | ![A round ends: Sleep Out, "It stopped spinning! Game over!"](docs/screenshots/sleep-out.png) <br> *Round end — Sleep Out* |
| ![Free Battle against Tyson: the Gimmick screen, overlay at 60 FPS](docs/screenshots/gimmick-tyson.png) <br> *Free Battle vs. Tyson — Gimmick screen at 60 FPS* | ![A missed launch: "Oh no! Launch missed!!", both blades in the stadium](docs/screenshots/missed-launch.png) <br> *Missed launch — both blades in the stadium* |

*All gameplay pictures above are from the native port in the Eye of Providence window on Linux, played live with the keyboard (tournament matches against Ozuma and Ray). The last row is a Free Battle against Tyson, started from the launcher with Eye of Providence `v0.1.26`.*

### Launcher, Windows 11 & Android arm64 (3× `1920×1440`)

| Linux GTK3 Launcher | Linux Stadium at 2× (`1280×960`) |
| :---: | :---: |
| ![The launcher: disc, renderer, host and game ready; internal resolution, full screen, vertical sync, overlay and volume](docs/screenshots/launcher.png) | ![Stadium at 2× through the launcher, performance overlay on](docs/screenshots/performance-overlay.png) |
| *Disc, renderer, host & core checks; 1×–6× scale, VSync, overlay, volume* | *Stadium running at `60 FPS` / `100%` speed / `253%` max headroom* |

| Windows 11 x64 Launcher & Match Result | Android arm64 (Retroid Pocket 5 at 3× `1920×1440`) |
| :---: | :---: |
| ![Windows 11 x64 launcher](docs/screenshots/windows-launcher.jpg) <br> *Windows 11 x64 portable Tk launcher (`kami-gc.exe`)* | ![Android arm64 launcher](docs/screenshots/android-launcher.png) <br> *Android arm64 launcher (`org.nimbusrecomp.beyblade`)* |
| ![Windows 11 Sleep Out WINNER result](docs/screenshots/windows-result.jpg) <br> *Windows 11 x64 Free Battle Round 2 Sleep Out WINNER at 59.9 FPS* | ![Android 3x 1920x1440 stadium at 59.9 FPS](docs/screenshots/android-3x-stadium.png) <br> *Retroid Pocket 5 running 3× (`1920×1440`) at `59.9 FPS` / `100%` speed / `134%` max headroom* |

---

## Quick Start

### Prebuilt Launchers ([`v0.2.5` on Releases](https://github.com/thebabyhippo303/BeyBlade-VForce-GameCube-Recomp/releases/tag/v0.2.5))

Download the standalone release for your platform (powered by [Eye of Providence `v0.1.26`](https://github.com/thebabyhippo303/eye-of-providence) with full-range radial sticks, per-axis invert/swap, C-stick sensitivity, fixed rebinding, and a live stick monitor), select your legally dumped USA `GBTE70` disc (`.iso`, `.gcm`, `.nkit.iso`, `.rvz`, `.wia`, `.ciso`, `.gcz`, `.zip`, `.7z`, or `.rar`), and click **Play** — no coding or setup required. Zero game assets or ROMs are included.

| Platform | Download (`v0.2.5`) | Size | How to run |
| :--- | :--- | ---: | :--- |
| **Linux x86-64** | [`beyblade-vforce-super-tournament-battle-gbte70-linux-x86_64.run`](https://github.com/thebabyhippo303/BeyBlade-VForce-GameCube-Recomp/releases/download/v0.2.5/beyblade-vforce-super-tournament-battle-gbte70-linux-x86_64.run) | 46.7 MiB | `chmod +x beyblade-vforce-super-tournament-battle-gbte70-linux-x86_64.run && ./beyblade-vforce-super-tournament-battle-gbte70-linux-x86_64.run` |
| **Windows x64** | [`beyblade-vforce-super-tournament-battle-gbte70-windows-x86_64.exe`](https://github.com/thebabyhippo303/BeyBlade-VForce-GameCube-Recomp/releases/download/v0.2.5/beyblade-vforce-super-tournament-battle-gbte70-windows-x86_64.exe) | 46.2 MiB | Double-click to launch |
| **Android arm64** | [`beyblade-vforce-super-tournament-battle-gbte70-android-arm64.apk`](https://github.com/thebabyhippo303/BeyBlade-VForce-GameCube-Recomp/releases/download/v0.2.5/beyblade-vforce-super-tournament-battle-gbte70-android-arm64.apk) | 54.5 MiB | Install APK, choose your disc, and tap **Play** |
| **Checksums** | [`SHA256SUMS`](https://github.com/thebabyhippo303/BeyBlade-VForce-GameCube-Recomp/releases/download/v0.2.5/SHA256SUMS) | — | Verify download integrity |
- **Cross-platform LAN:** Both players must run the same release build and matching disc; mismatched builds stop cleanly before play.
- **HD texture packs:** Use **HD textures…** in the launcher to attach an existing `.zip`/`.7z` pack or extracted folder for `GBTE70`.

### Building from source — Linux x86-64

Requirements: Vulkan driver (`libvulkan.so.1`, `libpng16`, `libfreetype`), Clang 20 (or clang), CMake 3.25+, Ninja, Python 3.12+, `git`, `curl`, `patch`, `binutils` (`nm`), `python3-gi` + GTK 3 (launcher), and `7z` (archives).

```sh
sudo apt-get install build-essential git cmake ninja-build clang-20 python3 python3-gi \
  gir1.2-gtk-3.0 p7zip-full curl libvulkan1 libpng16-16t64 libfreetype6
```

```sh
# 1. Once: download Eye of Providence 0.1.10 (checksum pinned), build the host,
#    unpack and check your disc, and lift main.dol + menu.rel + battle.rel (../work).
scripts/setup.sh "/path/to/your/Beyblade disc or archive"

# 2. Play via the graphical launcher...
scripts/launcher.sh
# ...or straight from the command line
scripts/run.sh

# Optional: desktop entry with your disc's banner as icon
scripts/desktop.py
```

`EOP_FROM_SOURCE=1 scripts/setup.sh …` builds Eye of Providence from source; `EOP_LIB=/path/to/libsagas_live_graphics.so` uses an existing library.

### Building from source — Windows 11 x64

Cross-build on Linux via `scripts/package_windows.sh` (or run `scripts\setup.ps1` + `scripts\launcher.cmd` / `PLAY.cmd` on Windows) using pinned LLVM-MinGW `20261215`, `Kami-No-Shinden 6d4b543`, and Eye of Providence `v0.1.26`.

### Building from source — Android arm64

Build from source with NDK r29 + API 35 via `android/make_core.sh` and `android/build.sh` (pinned to `Kami-No-Shinden 6d4b543` and Eye of Providence `v0.1.26`). Includes redesigned GameCube touch controls, optional direct Host IPv4 LAN join, HD texture pack import, and the Eye of Providence pre-boot loading screen.

---

## Rumble

Game vibration reaches controllers and Android handhelds, at 33% strength by default; `F1` → Controls → Rumble switches it off or changes the strength.

## Real-Time AI (A.P.I.S)

Eye of Providence `v0.1.26` integrates **[A.P.I.S — Asynchronous Pyramid Inference Shaders](https://github.com/thebabyhippo303/A.P.I.S-Asynchronous-Pyramid-Inference-Shaders)** for zero-stall real-time 4× texture upscaling directly on the GPU:

- **APIS Scout V2.1 (4×):** lightweight embedded real-time upscaler (~380K folded FP16 parameters) tailored for handhelds, iGPUs, and everyday GPUs.
- **APIS Worker V2 (4×):** higher-quality embedded real-time upscaler (~4.09M folded FP16 parameters) tailored for discrete GPUs.
- **Async off-thread compute & HD-pack lock:** runs on a dedicated worker thread and secondary GPU device so gameplay holds target frame rate without stalls. Press **`F9`** (or open **`F1` → AI**) to cycle **Off → Scout V2.1 → Worker V2 → Off**. When an HD texture pack is loaded, live AI locks off automatically (`Off (HD pack loaded)`).
- **Alpha & format accuracy:** preserves specular/matte alpha masks, dual-IA8 alpha pairing, tiled Wrap/Mirror borders, and skips streaming FMV frames cleanly. See the [A.P.I.S repository](https://github.com/thebabyhippo303/A.P.I.S-Asynchronous-Pyramid-Inference-Shaders) for architecture details, visual comparisons, the technical write-up, and Pack Forge releases.

## Controls

| Keyboard | GameCube / Host |
| :--- | :--- |
| Arrow keys | Control stick |
| `X` | `A`: talk, launch, Legend Power on hits |
| `Z` | `B`: run, Bit-Beast attack/dodge, Bit-Beast launch |
| `C` / `S` / `D` | `X` / `Y` / `Z` (camera) |
| `Q` / `W` | `L` / `R` |
| `Return` | Start (pause) |
| `F1` / `F3` / `F11` | Renderer menu / Performance overlay / Full screen |

Controllers attach automatically as Player 1 through Eye of Providence's SDL3 input; channels 2–4 attach for multiplayer modes.

- **Lobby:** control stick walks (`B` runs), `A` talks. Walk to *Tournament* or *Free Battle* to start a match.
- **Launch:** after the Gimmick screen (*Push A*) and 3-2-1 countdown, your INDICATOR bar fills gold during *Let it…* — press **`A`** before *Rip!* (**`B`** triggers a Bit-Beast launch when Legend Power is full).
- **Battle:** steer with the stick, tap `A` on collisions for Legend Power, `B` fires/dodges Bit-Beast attacks, `Z` switches camera.

---

## Status (`v0.1.0`)

- **Linux x86-64, Windows x64 & Android arm64 (`v0.1.0`):** Released on [`Kami-No-Shinden 6d4b543`](https://github.com/thebabyhippo303/Kami-No-Shinden) and **Eye of Providence `v0.1.26`** with pre-boot loading screen, pre-warmed `34/34` shader pipelines (`0` mid-game compiles in live runs across all three platforms), 60 FPS performance HUD, live speed selector, HD texture pack support, redesigned Android GameCube touch controls, and cross-platform UDP LAN lockstep (`3/3` matching LAN build IDs).
- **Known Issues:** Character selection and win screens currently fall short in visual polish while live stadium gameplay is solid; a follow-up patch is planned.
- **Not yet verified / open:** continuing a saved player after a restart, 4-player local controller gameplay, and listening to audio quality. See [`docs/STATUS.md`](docs/STATUS.md) for the detailed historical bring-up log.

---

## Performance

### `v0.1.0` Across All Three Platforms (`EoP 0.1.10` · `Kami 0bed44b`)

Uncapped throughput measured on the deterministic 12.75-minute gameplay replay (`45,871` fields, `716/716` 24 MiB RAM checkpoints matched, `24,183,466` typed Direct GX draws, `0` FIFO bytes) with idle hosts and matching baseline runs, plus cold-cache live launch verification:

| Platform / Hardware | Baseline | `v0.1.0` | Speedup | Live Cold-Cache Shaders |
| :--- | :---: | :---: | :---: | :---: |
| **Windows x64** (Ryzen 7 5700X3D · RTX 5070) | `308.9 FPS` | **`351.6 FPS`** (`5.86×`) | **`+13.8%`** | `34/34` (`0.7 s`, `0` mid-game) |
| **Linux x86-64** (Core Ultra 7 155H, turbo `4.6 GHz`) | `270.9 FPS` | **`317.3 FPS`** portable / **`320.2 FPS`** AVX2 | **`+17.1%` / `+18.2%`** | `34/34` (`0.8 s`, `0` mid-game) |
| **Android arm64** (Retroid Pocket 5 · SD865 / Adreno 650) | `258.9 FPS` | **`316.7 FPS`** (`5.28×`) | **`+22.3%`** | `34/34` (`0` mid-game) |

Live gameplay notes:
- **Android RP5 (`3× 1920×1440`):** `134.6–137.2 / 60 FPS` (`7.3–7.4 ms`, `228–232%` speed, `62–74%` CPU with Adreno 650 saturated at `100%`), sustaining `93.5–113.5 FPS` during multi-bey clashes across `71,065` fields / `24.9M` draws.
- **Windows x64 (`2× 1280×960`):** `59.8–60.3 / 60` (`16.6–16.7 ms`, `100%` speed, `210–272%` max headroom) across Title → Registration → BBA Hall → Free Battle → 3D Stadium → Sleep Out WIN → Round 2 (`11,045` fields, `2,991,610` draws).

### Earlier Optimization Milestones (Historical Baselines)

#### Android arm64 (Retroid Pocket 5 · Snapdragon 865 / Cortex-A77 · `ff88868` A/B)

Matched 8.0-second `4,000 Hz` `simpleperf` PMU comparison during live combat before/after amortizing `steady_clock::now()` in `run_loop` (ARM Erratum 1418040 trapped every 4k-cycle timer read into EL1), sharing a single `memfd` across REL aliases, and eliminating per-draw `host_gx_lift` heap allocations:

| Metric | Baseline | After Host Slice Fix (`ff88868`) | Delta |
| :--- | :---: | :---: | :---: |
| **`SDLThread` CPU cycles (8s)** | `21.02 B` | `10.83 B` | **`-48.5%`** |
| **`__kernel_clock_gettime` + EL1 trap** | `38.8%` | `0.00%` | **eliminated** |
| **Total app SoC cycles (8s)** | `35.55 B` (1× `640×480`, 28.4 FPS dips) | `20.85 B` (3× `1920×1440`, 59.9 FPS / 134% max) | **`-41.3%`** |

Commit `14eaa48` additionally latches `SelectThread` across non-interrupt VI half-lines to skip the remaining spin loop without re-lifting.

#### Linux x86-64 (Eye of Providence `v0.1.26` historical baseline)

Measured 2026-12-18 on Intel Core Ultra 7 155H (Arc graphics, Linux, 15 GB) with the `-O2` core across a deterministic recorded tournament route (21,000 fields = 350 guest seconds; 20,849 pictures), `BEY_FRAME_LOG`:

**At real speed (1×, `640×480`):**

| Stretch | Avg FPS | 1% low | Lowest second | Frame ms p50 / p99 |
| :--- | :---: | :---: | :---: | :---: |
| Hall and menus | 59.2 | 30.3 | 49 | 16.4 / 33.0 |
| Battle intro | 59.0 | 30.3 | 49 | 16.7 / 33.0 |
| **Stadium (battle)** | **59.7** | **52.5** | **48** | **16.2 / 19.1** |

At the launcher's default 2× (`1280×960`), the stadium held **59.7 FPS avg** / **52.4 1% low** / **19.1 ms p99** (`Speed 100%`, `Max 253%`).

**Uncapped (`--uncapped`, 1×, Vulkan Mailbox):**

| Stretch | Avg FPS | 1% low | Frame ms p50 / p99 / max |
| :--- | :---: | :---: | :---: |
| Hall and menus | 544 | 335 | 1.7 / 3.0 / 52.5 |
| Battle intro | 352 | 158 | 2.7 / 6.3 / 75.2 |
| **Stadium** | **376** | **213** | **2.6 / 4.7 / 37.1** |
| Whole route | 400 | 201 | 2.3 / 5.0 / 80.2 |

**Ablation table (after VI half-line fix & deterministic GPU sync, 1×, uncapped):**

| Arm | Avg FPS | 1% low | Lowest second | Frame ms p99 |
| :--- | :---: | :---: | :---: | :---: |
| everything on (two runs) | 304.0 / 304.1 | 127.0 / 127.5 | 130 / 131 | 7.9 / 7.8 |
| core at `-O0` | 63.6 | 31.7 | 7 | 31.5 |
| original-texture cache at 64 MiB (EoP `0.1.1` limit) | 137.3 | 7.3 | 1 | 137.9 |
| no idle-loop skip | 263.8 | 125.1 | 91 | 8.0 |
| no thread placement | 291.4 | 114.7 | 127 | 8.7 |
| no 2 MiB pages | 301.7 | 128.2 | 116 | 7.8 |
| no deterministic GPU sync | 348.6 | 131.2 | 130 | 7.6 *(non-exact match)* |

> *Before the initial optimization pass, the same route ran at 43.6 FPS avg uncapped (7.4 1% low) and dropped to 5–6 FPS at battle transitions due to EoP `0.1.1`'s 64 MiB texture cache (fixed upstream in EoP `0.1.2`). Uncapped, the bottleneck is now primarily the renderer's GX/GPU threads rather than the CPU host. See the `v0.1.0` table above for current cross-platform measurements on EoP `0.1.10`.*

---

## Replay, Diagnostics & Tests

Run options: `--frames N`, `--seconds N`, `--uncapped`, `--status-every N`, `--trace-{mmio,spr,di,si,dsp,exi} N`, `--save-dir DIR`, `--card-a FILE`, `--eop-dir DIR`, `--texture-pack DIR`, `--shader-seed DIR`, `--target-fps FPS`, `--idle ADDR:SDA` (see `build/kami-gc --help`).

- **Deterministic session record/replay (`KREC v1`):** `--record-session FILE`, `--replay-session FILE` (verifies 24 MiB RAM checkpoints every 64 fields), `--no-replay-verify`
- **Pad record/replay:** `KAMI_PAD_RECORD=FILE`, `KAMI_PAD_REPLAY=FILE`
- **Tracing:** `KAMI_TRACE_PAD`, `KAMI_TRACE_MC`, `KAMI_TRACE_PERF`, `KAMI_TRACE_VI=LO:HI`, `KAMI_TRACE_FIN=LO:HI`, `KAMI_FRAME_LOG=FILE`, `KAMI_DUMP_RAM=FILE`
- **Performance toggles:** `KAMI_DET_SYNC=0`, `KAMI_PLACE=off`, `KAMI_HUGETEXT=0`, `KAMI_HUGERAM=0`

```sh
tests/smoke.sh ../work/ppc/native/*.so /path/to/disc.iso /path/to/libsagas_live_graphics.so 120
ctest --test-dir build --output-on-failure   # Kami-No-Shinden contract tests (hashi_gc_dev + disc_table + retrace_wait)
scripts/gate.sh                               # source rules (EoP required, no FIFO path)
```

---

## Source Layout

| Path | What |
| :--- | :--- |
| `scripts/kami.py` | Fetches & verifies pinned **Kami-No-Shinden** (`0bed44b`) shared GPL-3.0 GameCube host (`kami-gc`: DOL/REL loader, Flipper devices, EoP Direct GX session, AX/MusyX audio, memory card, `KMGL` UDP LAN lockstep, `KREC v1` session record/replay, Hashi `gc-dev` + `gc-cheats`) |
| `scripts/psfast.py` | Paired-single register-local lowerer, `cg_ps.h`, and `.text.unlikely` cold `*_orig` section splitter |
| `CMakeLists.txt` | Thin CMake wrapper delegating `kami-gc` + `hashi_gc_dev` + `disc_table` + `retrace_wait` tests to `Kami-No-Shinden` |
| `lift/` | Lift profiles (`main.dol`, `menu.rel`, `battle.rel`), `rel-images.txt`, `idle.txt`, and Direct GX descriptors |
| `launcher/launcher.py` | Graphical launcher (`--check` prints readiness without a window) |
| `scripts/` | `setup.*`, `run.*`, `launcher.*`, `desktop.py`, `build_eop.sh`, `build_host.sh`, `make_core.*`, `package_linux.sh`, `package_windows.*`, `beyblade_launcher_stub.c`, `beydisc.py`, `beypack.py`, `gate.sh` |
| `android/` | Android arm64 launcher & multi-REL core builders (`libmain.so` built from `Kami-No-Shinden`) |
| `docs/PORTING.md` · `docs/STATUS.md` | Build methodology · verified list and open faults |

---

## Timeline (CST)

- **12-17 20:40 (`T+0`)** — Template created; Kit 07 lift of `main.dol` (`2,345` functions).
- **`T+1h51m`–`T+2h31m`** — Direct GX boot (zero FIFO); `menu.rel` and `battle.rel` cores lifted and switched by PC.
- **`T+3h18m`–`T+3h42m`** — AX/MusyX DSP frame mixing; memory card save/readback; **first natively played fights** (Ozuma, Ray, Goki).
- **12-18** — Overlay telemetry, GTK launcher, archive import, single-core multi-REL lift (`709d190`), `-O2`/idle/affinity/2 MiB pages, EoP `0.1.2` texture cache fix (`0f2509e`), VI half-line fix (60 FPS on screen), deterministic GPU sync, EoP `0.1.4` launcher Free Battle vs. Tyson.
- **12-20** — Multi-REL Windows x64 + Android arm64 builders (`6148009`), `-48.5%` ARM64 slice-timer fix + shared Android `memfd` (`ff88868`), latched `SelectThread` VI half-line skip (`d05d983` / `14eaa48`), migrated onto shared **Kami-No-Shinden** (`dc3b262` → `0bed44b`), upgraded to **EoP `0.1.10`** with pre-boot loading screen, `34/34` pre-warmed shader pipelines (`0` mid-game compiles), HD texture packs, redesigned Android GameCube touch controls, `KREC v1` deterministic replay, and **`v0.1.0`** published across Linux, Windows, and Android.

## Changes Made to Eye of Providence

- **`0.1.2` (`0f2509e`):** Decoded original-texture cache sized from available memory (`256–1024` MiB desktop, `128–512` MiB Android, `8,192` entries) instead of fixed `64` MiB / `512` entries.
- **Subsequent releases pinned by setup:** `0.1.3` (`sagas_gx_efb_peek_z`), `0.1.4` (TMEM preloads + NaN light attenuation), `0.1.5` (CPU-written XFB), `0.1.6` (texture-copy descriptor alignment), `0.1.7`, and **`0.1.10`** (currently pinned across Linux, Windows, and Android: pre-boot loading screen, `initial_pipeline_cache.db` shader seed loader, 60 FPS performance HUD, HD texture pack loading, and redesigned GameCube Android touch controls).

## License and Provenance

Host, scripts, launcher, and docs are **GPL-3.0-only** ([`LICENSE`](LICENSE)). The shared GameCube host (**Kami-No-Shinden**, pinned in `scripts/kami.py` and staged into binary packages with its full GPL-3.0 source and Hashi `gc-dev` / `gc-cheats` notices) is **GPL-3.0-only**. Nimbus Lifter (pinned Kit 07 commit), Eye of Providence (`0.1.10`), and the game disc are not bundled in this repository. AX/MusyX handling was written from the public SDK reconstruction and public MusyX runtime (AxioDL, CC0); no emulator code is used. Exact revisions and digests live in [`PROVENANCE.md`](PROVENANCE.md).

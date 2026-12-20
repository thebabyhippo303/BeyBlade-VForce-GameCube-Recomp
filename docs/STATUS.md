# Status — 2026-12-20 (3-Platform Multi-REL Bring-Up on Shared Kami-No-Shinden `3a2ebd5`; EoP `0.1.7` / `0.1.8`)

## 2026-12-20 — Windows 11 x64, Android arm64 (`3×` `1920×1440` at 60 FPS), & Shared `Kami-No-Shinden` Host

- **Shared `Kami-No-Shinden` host (`3a2ebd5`):** Removed duplicated `host/` and `third_party/` trees; Linux (`build/kami-gc`), Windows (`app\bin\kami-gc.exe`), and Android (`libmain.so`) all build from the pinned `Kami-No-Shinden` repository via `scripts/kami.py` (`hashi_gc_dev` + `disc_table` `2/2` tests PASS, `scripts/gate.sh` PASS).
- **Windows 11 x64 verified live through the extracted `beyblade-windows-x86_64.zip` Tk launcher** (Windows 11 PC with RTX 2080 SUPER, EoP `0.1.7`, `GBTE70.dll` combining `main.dol` + `menu.rel` `rel5_` + `battle.rel` `rel4_`): `launcher.py --check` all 4 green; clicked **PLAY** in Tk launcher -> New Game -> memory card save created -> 3D BBA Hall -> Free Battle vs Tyson (`battle.rel` `rel4_`) -> `F5`/`F7` state save/load round-trip -> successful launch -> collisions -> Round 2 `Sleep Out` `WINNER` at locked `59.9–60.2 FPS` (`1280×960`, `20,304,935` Direct GX draws, `fifo_records=0`, `fifo_bytes=0`, `50,049` fields, clean window close).
- **Android arm64 verified live through the `org.nimbusrecomp.beyblade` launcher on Retroid Pocket 5** (Snapdragon 865, EoP `0.1.8`, `GBTE70.so` `51.1 MiB` sharing a single `memfd` across `main.dol` + `rel5_` + `rel4_`): selected disc & core in launcher -> New Game -> 3D BBA Hall -> Magne Stadium collision & Bit-Beast attacks vs Kane, Kai, and Ozuma -> hardware-PMU profiled (`4,000 Hz` `simpleperf`) and eliminated ARM64 Erratum 1418040 `steady_clock` kernel traps (`-48.5%` `SDLThread` CPU cycles) + latched `SelectThread` VI half-line spin -> verified running at **`3×` (`1920×1440`) locked `59.9 FPS` / `100%` speed / `134%` max headroom**!

---

# Earlier Status — 2026-12-18 (60 pictures on screen; deterministic GPU sync; EoP 0.1.4)

A fight has been played natively: launch, collisions, both Bit-Beast attacks
and a Sleep Out result, driven live with keys in the EoP window on the laptop
(computer use, run `fight4`, direct host run of the current tree; pictures and
the launch clip are kept in the work folder, not in this repo). This was a
direct host run, not the launcher or a package, so it is not release proof.

## Eye of Providence 0.1.4 — 2026-12-18 (evening, CST)

- `scripts/build_eop.sh` pins the Eye of Providence 0.1.4 release (tag
  commit `c0dd6c3`, tarball SHA-256 `6c8d4ec6…44d8`). The changes since
  0.1.2 were not made for this port (PROVENANCE "Renderer release used by
  setup").
- Played through the launcher on the laptop, ~19:20-19:27 (computer use, on
  the SUNSHINE desktop): the launcher showed "Eye of Providence 0.1.4
  (release)" ready; PLAY started `beyblade-gc` as the launcher's child with
  the 0.1.4 library. New game, name entry, the BBA hall, Free Battle
  stadium, 1P vs CPU, Normal stadium, against Tyson: the Gimmick screen
  (overlay 60 FPS), the 3-2-1 countdown, the rounds in the stadium. Both
  launches were missed (the player's timing); Tyson won 2-0 and the WIN card
  showed. No loud stop.
- Open observation, not a measurement: on the WIN card the overlay read
  80 FPS, 79.96 Hz and Speed 89%; everywhere else in the run it read 60 FPS,
  59.9-60 Hz and 100%. Not investigated.
- The README "Performance" numbers were measured on 0.1.2 and have not been
  re-measured on 0.1.4.
- The recorded pad routes in `../work/smoke/*.pad` predate the later timing
  fixes and no longer replay (see the ARAM DMA section below).

## ARAM DMA direction — 2026-12-18 (found by the Super Mario Sunshine port)

- The host took the ARAM DMA direction from bit 30 of the size register;
  `ARStartDMA` writes it to bit 31 (0 = main memory to ARAM). Every upload
  to ARAM therefore copied ARAM's contents over the game's buffer instead,
  and ARAM never received the AX sample data. Fixed. Checked: smoke test
  1,800 fields; a 21,000-field run without a stop.
- The game's timing changes with it: the recorded deterministic route no
  longer matches (in a replay the registration dialogue is still showing
  where the route already pressed past it). It must be recorded again.
- AX voices may now play real samples; nobody has listened yet.

## Display, determinism and overlay fixes — 2026-12-18 (later)

- VI display interrupts now fire on the half-line their HCT selects. The
  SDK sets DI0 to line 263, second half (half-line 525, the first of the
  odd field); the host fired it on 524, so both of a frame's buffer swaps
  landed in the even field and the shown buffer changed only every few
  fields. The game copies a full 640×448 picture every field into
  alternating buffers; the screen now shows all of them: the overlay reads
  60 FPS where it read 30 (BEY_TRACE_FIN shows one copy and one buffer swap
  per field).
- Deterministic GPU sync (on by default, `BEY_DET_SYNC=0` turns it off):
  draw-done and token interrupts are raised at the emulated point where the
  host published them, after the renderer executed them. Two replays of the
  same route now give identical frame logs (13,762,341 draws each); without
  it the same inputs ended the match differently. Cost: about 10–20% of the
  uncapped average, none in the 1% lows.
- Fixed: the host's copy of the overlay's `SagasHostStats` had lost the
  `gpu_wait` field in the first performance commit (`7359883`), so the
  overlay read the host's numbers 8 bytes off; restored and filled.
- The recorded routes from before the VI fix no longer match the game's
  timing. A route recorded live on the fixed host but before deterministic
  sync (registration, hall, tournament, a battle against Mariam; in the
  work folder, not in this repo) replays exactly under the sync, but its
  battle stretch differs from what was played (Gimmick screens and
  launches). Re-measured uncapped with it (README "Performance"); a route
  recorded under the sync and a real-speed frame-time table are still to do.
- Earlier "60 FPS at real speed" figures in this file counted rendered
  pictures; until the VI fix only 30 a second reached the screen.

## Performance pass — 2026-12-18

- Measured on the laptop with the Eye of Providence 0.1.2 release, the `-O2`
  core and the recorded 21,000-field route (README "Performance" has the
  tables). Real speed: stadium 59.7 FPS average, 1% low 52.5 (before:
  37.1 / 5.4); battle intro 59.0 (before: 28.2, 5–6 FPS in its worst
  stretch). Uncapped: whole route 400 FPS average, 1% low 201 (before:
  43.6 / 7.4).
- The crawl at transitions was the renderer's original-texture cache
  (fixed 64 MiB in EoP ≤ 0.1.1; this battle needs about 390 MiB). Fixed in
  Eye of Providence and released as v0.1.2 (EoP commit `0f2509e`, 69/69
  tests, trial scene pixel-identical to 0.1.1); `build_eop.sh` pins it.
- Host: idle-loop skip (`--idle`, set by `run.sh`), CPU thread on its own
  P-core with the renderer on the E-cores, core code and guest RAM on
  2 MiB pages when the kernel has them (no measurable gain on this laptop),
  cached `BEY_*` switches, frame log (`BEY_FRAME_LOG`) and GPU-sync trace
  (`BEY_TRACE_FIN`). `--frames` / `--seconds` no longer turn pacing off.
- Lift: `make_core.sh` compiles at `-O2` (5× the `-O0` core's uncapped FPS).
  An `-O2` lift on the gaming desktop is byte-identical to the laptop's
  (`GBTE70.so` `c0fc7ba0…`).
- The overlay's FPS row counts XFB address swaps and shows 30 where the game
  makes 60 pictures (one 640×448 copy per field, same XFB); the README
  tables count copies.
- Fixed: `run.sh` and the launcher picked the oldest downloaded renderer
  when several were present; both now take the newest version.
- Fixed: `setup.sh` kept any existing lift, so a work folder set up before
  this pass kept the slow `-O0` core; it now stops and says to remove
  `work/ppc` when the lift is not what `make_core.sh` builds (`-O2`), and
  the launcher shows such a lift as "a slow build". The launcher now uses
  the disc `setup.sh` staged when none was chosen (as `run.sh` already
  did). `tests/smoke.sh` passes the one-core arguments and no longer fails
  on the renderer's harmless "Timestamp queries unsupported" note.
- Through the real launcher (laptop, work folder brought up to date with
  `setup.sh`: EoP 0.1.2 download, `-O2` core, staged disc; 2×, overlay on,
  the recorded route on the pad): stadium 59.7 FPS average, 1% low 52.4;
  overlay Speed 100%, Max 253%; closing the window stopped the host cleanly
  ("renderer window closed", `fifo_records=0`), the card was written and
  the launcher showed "Game closed".
- Not measured: Windows, Android, PGO/BOLT. Uncapped, the renderer (GX
  thread ~97%, GPU thread 100%) is now the limit, not the CPU thread.

## Verified

- Lift: 2,345 guest functions, Kit 07, now with Direct GX hooks
  (`gx_profile`): 269 Direct GX sites, 107 static records, core `GBTE70.so`.
  This title's `GXBegin` keeps the vertex count in `r31` (Sagas: `r30`);
  the lift needs that register variant (see PORTING.md).
- GX goes out as typed Direct GX records only: in a 60-guest-second run,
  370 draws plus 4,483 XF / 13,806 BP / 2,165 CP records, with
  `fifo_records=0 fifo_bytes=0`. A raw gather-pipe write that reaches the
  host is a loud stop. There is no FIFO path.
- Boot block (apploader hand-off): FST at the top of RAM, memory size,
  console type, arena top, ARAM size, bus/CPU clocks. The OS reports
  `Memory 24 MB` and arena `0x802b3c00 - 0x817ffda0`.
- Disc I/O: DVD inquiry and 20+ `A8` reads from the disc (DI register
  halves, SR write-1-clear, and the command-timeout alarm all fixed).
- Timers: timebase and decrementer at bus/4 (CPU/12); a decrementer
  that expires with EE off stays pending until EE is on.
- VI: half-line beam model with the four interrupt compare registers.
- PE: draw-done and token interrupts driven by the renderer's
  execution callbacks (`sagas_gx_stream_set_sync`).
- AI: AICR / AIVR / AISCNT / AIIT; the SDK sample-rate calibration
  (`__AI_SRC_INIT`) passes. AI-DMA completion raises DSPCR AIDINT.
- DSP: ROM hello, boot-task upload (IRAM/DRAM/length/start) and the AX
  microcode's `DSP_INIT` mail; CPU→DSP mailbox busy bit clears when read.
- Locked L1 cache (0xE0000000, 16 KiB) with DMAU/DMAL DMA.
- IPL ROM ANSI font (Yay0 OSFont archive generated from DejaVu Sans by
  `scripts/make_ipl_font.py`; Nintendo's ROM font is not used).
- Dispatch budget is bounded by the next event (≤4096 cycles), and
  device-register accesses cost bus time, so polling loops see fine time.

- REL modules: the game links `menu.rel` (module 5) at run time at
  `0x8040BC40`, BSS `0x804740C0`, and `battle.rel` (module 4) at the same
  base, BSS `0x804489A0` (menu.rel is unloaded first); the same in every
  run. Both are lifted into the one native core with the Nimbus Lifter's
  `images` option (symbol prefixes `rel5_`, `rel4_`); the lifter's link of
  the same bytes matches the live OSLink result byte for byte. The host
  picks the image by PC through the SDK's module list
  (`--rel-image ID:BASE:BSS:PREFIX`; a module linked anywhere else is a
  loud stop) and hands the Direct GX gather state across images.
- Longest run so far: 120 guest seconds without a stop, 227,910 typed
  draws, 754 disc reads, `fifo_bytes=0`.

- Input: SI poll reports in the channel input buffers every field; the
  EoP window drives the game (Start skips the intro movies, A selects).
- Seen in the EoP window on the laptop (computer use): Atari / d-rights
  intro movies (THP), title screen, New Game, memory-card message, BBA
  registration, the 3D BBA hall (walking with the stick), Free Battle
  menus, character select, VS screen, tournament preliminaries entrance.
- The battle scene (`battle.rel`) ran 200 guest seconds headless (1.16M
  typed draws, `fifo_bytes=0`).
- Routes are recorded and replayed by field (`BEY_PAD_RECORD` /
  `BEY_PAD_REPLAY`); a replay reproduces a run exactly.

- Audio DSP frames (`host/gc_ax.cpp`): the AX microcode's per-frame work is
  done by the host for both list builders the game uses, the SDK's
  `__AXNextFrame` and MusyX's `salBuildCommandList` (studios chained by
  SETUP / DL_AND_VOL_MIX / UPLOAD_LRS, lists chained by MORE). Voices are
  decoded from ARAM (DSP-ADPCM, PCM16, PCM8), resampled, enveloped, mixed
  to main/aux buses with the CPU's per-millisecond PB updates, and the DSP's
  fields (state, address, ADPCM history) are written back. Before this the
  game hung at round 2 waiting for a voice to end; with it the battle runs
  to its result. Unknown commands, formats or addresses are loud stops.
  AI-DMA buffers are handed to EoP audio as they finish playing.
- Played in the window (run `fight4`): tournament Round 1 vs Max (replayed
  route, ends with "You earned 20 BP!"), then vs Ozuma live: Gimmick screen,
  countdown, launch meter during "Let it…", launch ("Here goes!", spin
  counter climbing), collisions with HP and spin falling, Ozuma's Bit-Beast
  (Defense), our Bit-Beast on B ("Go, my Bit Beast!", spin restored), round
  ended by Sleep Out. Missed launches, WIN/WINNER screens and the
  consolation rematch also work. 58,800 fields in one run without a stop,
  19.7M typed draws, `fifo_bytes=0`.

- Second live run (`mc3`, new player "CCddss" registered on the saved
  card): tournament matches against Ray (Driger V2) and Goki played with
  six launches in a row landing (the launch is timed off the INDICATOR
  bar on the window feed), Bit-Beasts on both sides, Sleep Out results,
  then a consolation rematch; BP went 1000 → 1040.

- Launcher and scripts (on the laptop, EoP 0.1.1 release library at the
  time): the GTK
  launcher shows disc / renderer / host / game ready with the disc's banner
  as cover; PLAY starts the game through `scripts/run.sh` with the chosen
  settings written to the renderer's `settings.ini` / `performance.ini`;
  closing the game window shows "Game closed"; a failing start shows the
  last log lines. `scripts/run.sh` with no arguments finds the staged disc
  and the release library. The archive import unpacks the owner's 7z (named
  .zip) and verifies the disc.
- One core: `scripts/setup.sh` from an empty work folder and the owner's
  original archive (EoP 0.1.1 download, host, disc import, Nimbus Lifter
  `709d190`, one lift with `menu.rel` / `battle.rel` as images) finished
  cleanly, and its `GBTE70.so` is byte-identical to a second lift
  (`c9066406…`). The recorded tournament route replayed on it for 21,000
  fields (350 guest seconds) through the hall, menus and a battle against
  Goki (battle image `rel4_`, seen in the window) and stopped only at the
  frame limit.
- Performance overlay: EoP 0.1.1's overlay shows the host's numbers (FPS,
  Speed, Max, CPU), seen in the window. Pacing holds 60 fields/s at speed
  1.00 after startup stalls (the debt is no longer run off at full speed;
  before, a run with `--seconds` was not paced at all).
## Current state

Fights are playable from the tournament. The launch needs A pressed while
the gold meter fills during "Let it…" (pressing earlier, or not before
"Rip!", is a missed launch). The Free Battle VS screen stopped reading the
pad in one run (not investigated yet).

## Known faults

- Memory card (fixed after 8b2df6d): the card never raised its
  interrupt after an erase or page program, so the SDK's block-map update
  stopped after erasing block 4 and the card read as "damaged". The finished
  erase/program now sets EXIINT on channel 0 (when the game enabled card
  interrupts with command 81 01). Verified: on an empty card the game erases
  and programs 18 blocks and creates its save `bayblade2002` (GBTE70, 7
  blocks); ID, both directories and both block maps pass the SDK's checks;
  on the next boot the game reads all 7 blocks back. Not yet verified: a
  player profile saved and continued after a restart (the game did not
  write the card during tournament matches; it likely saves back in the
  lobby, which was not reached in that run).
- Stick Y was inverted until commit after fec94fa (fixed).

## Not yet verified / not implemented

- AX output has not been listened to (it is mixed and pushed; the
  surround fold, compressor and polyphase resampler are approximations:
  linear interpolation, clamp, S folded at half into L/R).
- A won fight, Stadium Out / Crash Out results, the other modes.
- Save → continue round trip with a player profile.
- Controllers on channels 2-4: the host attaches them when EoP reports a
  controller on that port; no second controller was connected to test it,
  and no multiplayer mode has been played.
- Windows/Android packaging, netplay.
- 2026-12-19 02:35 Eye of Providence 0.1.5 (tag commit `2da1430`, the CPU-written XFB) pinned in `scripts/build_eop.sh`. This game's boot checked on the published 0.1.5 library off screen: no flashed frame.
- 2026-12-19 08:35 Eye of Providence 0.1.6 (tag commit `d5b8fdf`: a texture copy sampled through a larger texture descriptor sits at its top-left, which puts Budokai's projected shadows back under the fighters) pinned in `scripts/build_eop.sh`. This game was not re-run on 0.1.6.

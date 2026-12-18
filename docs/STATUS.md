# Status — 2026-12-17 (boot bring-up, Direct GX, REL cores)

Not playable yet. No gameplay frame has been shown and no fight has been
reached. Everything below was observed in runs on the laptop with the EoP
window session; nothing here is menu/title proof.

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
  `0x8040BC40`, BSS `0x804740C0` (the same in every run). It is lifted as
  its own core (`--rel-core 5:0x8040BC40:0x804740C0:GBTR05.so`); the kit's
  link of the same bytes matches the live OSLink result byte for byte. The
  host picks the core by PC through the SDK's module list (a module linked
  anywhere else is a loud stop) and hands the Direct GX gather state across
  modules.
- Longest run so far: 120 guest seconds without a stop, 227,910 typed
  draws, 754 disc reads, `fifo_bytes=0`.

- Input: SI poll reports in the channel input buffers every field; the
  EoP window drives the game (Start skips the intro movies, A selects).
- Seen in the EoP window on the laptop (computer use): Atari / d-rights
  intro movies (THP), title screen, New Game, memory-card message, BBA
  registration, the 3D BBA hall (walking with the stick), Free Battle
  menus, character select, VS screen, tournament preliminaries entrance.
- `battle.rel` (module 4) links at `0x8040BC40`, BSS `0x804489A0` (menu.rel
  is unloaded first); lifted as its own core, it runs 200 guest seconds of
  the battle scene headless (1.16M typed draws, `fifo_bytes=0`).
- Routes are recorded and replayed by field (`BEY_PAD_RECORD` /
  `BEY_PAD_REPLAY`); a replay reproduces a run exactly.

## Current state

The fight itself has not yet been played and watched in the window. The
Free Battle VS screen stopped reading the pad in one run (not
investigated yet; the tournament route reaches the battle).

## Known faults

- The freshly formatted card image is reported as "damaged" by the game
  (Hashi gc-dev format vs this SDK's card check); saving is not possible yet.
- Stick Y was inverted until commit after fec94fa (fixed).

## Not yet verified / not implemented

- First presented game frame, title, menus, gameplay, a fight.
- AX mixing (mailbox level only; DTK streaming decode goes to EoP audio).
- Memory-card save/reload round trip; pads beyond channel 0.
- Linux/Windows/Android packaging, launcher flow, netplay.

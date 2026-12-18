# Porting route (GameCube, Beyblade GBTE70)

Method: *TNRP's Declassified Recomp Survival Guide*, Part II route
(intake → executable → gaps → strict lift → gated build → boot-and-close-
gaps → first fight + saves). Rules that never bend here:

1. **Native, no emulation, no interpreter.** Guest code is lifted ahead
   of time to C by Nimbus Lifter Kit 07 and compiled. An address with no
   lifted function is a loud stop. The only guest-code-adjacent execution
   in the host is the bounded vector-stub runner for low-memory SDK
   stubs (see below) — it never runs lifted-code addresses.
2. **EoP is the only renderer.** The host opens one Eye of Providence GX
   window session and refuses to start without it. No fallback renderer,
   no software raster path in this tree.
3. **Never invent success.** Unknown MMIO, unmapped addresses, unknown
   SI/DSP/DI commands and unrecognised stub words stop loudly, naming
   the address/word and the guest PC. Device answers below were each
   implemented after observing the game's traffic.
4. **Game data never enters the tree.** Disc, DOL, lifted source, core
   `.so`, saves and pictures live in `../work/` (or `$BEY_WORK`).

## Intake (measured by tools)

- Disc: `GBTE70`, "Beyblade Super Tournament Battle", DOL offset
  `0x1ec00`, FST offset `0xd1900` size `586`, DOL entry `0x80003140`,
  DOL SHA-256 `a064c55d…94f0` (full hashes in `PROVENANCE.md`).
- Lift: `nimbus-lift --profile lift/lift-profile.json --input <iso> --out
  <work>/ppc --compile` (`scripts/make_core.sh`) → one module: `main.dol`
  (2,345 functions) plus `menu.rel` (533) and `battle.rel` (377) as
  `images`. Unsupported reached instructions would fail the lift; this
  title lifted clean.

## REL modules in one core

The game links two REL modules at run time, both at `0x8040BC40`:
`menu.rel` (module 5, BSS `0x804740C0`) and `battle.rel` (module 4, BSS
`0x804489A0`). The Nimbus Lifter's `images` option takes them from the
disc by name, lifts each for that base and BSS (`rel_base`, `rel_bss`; the
result matches a live OSLink of the same bytes) and links them into the main
`.so` with every symbol they define prefixed (`rel5_`, `rel4_`), so the two
images at one address coexist. The host loads them with `--rel-image
ID:BASE:BSS:PREFIX`, picks the image by PC through the SDK's module list
(`0x800030C8`), stops loudly on a module linked anywhere else, and hands the
Direct GX gather state across images. The REL draws open through the DOL's
`GXBegin` (`GXBegin_external` in `lift/dgx-rel.json`); this title's
`GXBegin` keeps the vertex count in `r31` (`GXBegin_count_reg` in
`lift/dgx.json`). These options are part of the lifter; this repository
carries no kit patch.

## What the host implements (host/gc_host.cpp)

The GameCube SDK (OS/DVD/GX/AX/pad) is recompiled with the game, so the
gap list is hardware, the `0xC00` handler, and DSP microcode:

- **Guest RAM** at the lifter runtime's fixed window; DOL sections loaded,
  header bss cleared *before* section copy (this title's header bss
  overlaps its small-data section; the game's own `_start` runtime then
  handles symbol bss — see STATUS).
- **PI** cause/mask (32-bit, high half first), VI/SI/EXI/AI/DSP/DI/GP-token
  cause bits; external interrupts taken only at dispatch boundaries when
  MSR[EE] is set (vector `0x500`), decrementer at `0x900`.
- **VI**: register storage, beam position, field interrupts at 60 Hz
  guest time, XFB present to EoP.
- **GX**: CP/PE register model, PE token sync (flush + token increment),
  gather-pipe byte capture forwarded in order to the EoP session stream,
  RAM-FIFO (CP) bytes flushed at sync/present points.
- **SI**: COMCSR start-bit transfers (channel in bits 2–1, command in the
  SI buffer at `0xCC006480`): pad ID, pad report (channel 0 = renderer
  window input: keyboard and the first controller, both sticks and
  triggers; channels 1-3 answer while EoP reports a controller on that
  port, `error == 0` in its input callback), origin data;
  NOREP/COMERR for absent channels; polling via the `0x30` poll register
  (channel enables + interval) writing reports into per-channel slots and
  raising RDST.
- **EXI**: channels/devices, CSR TCINT/EXTINT, immediate and DMA byte
  transfers; **memory card slot A** over a raw card image (Hashi format:
  factory format on first use, read/write/erase/id/status commands,
  flushed after program/erase); **IPL device** RTC/SRAM/UART (SRAM
  defaults + flash ID via Hashi, OSReport UART to stderr).
- **DI/DVD**: command interface (`0xA8` read from the disc image,
  `0x12` inquiry, `0xE0` error, `0xE1/E2` DTK audio streaming state,
  `0xE4` config), completion interrupt after a modelled transfer delay.
  Physical and guest DMA addresses both accepted (`ram_ptr` alias).
- **DSP/ARAM/AI**: CPU↔DSP mailboxes, DSPCR (reset self-clear when the
  ROM hello is queued), ARAM DMA (16 MiB buffer, physical or guest
  addresses), AI DMA scheduling/sample counter, DTK stream decode
  (Hashi) pushed to EoP audio. DSP ROM/INIT mailboxes are served at
  mailbox level (upload parameters). The AX microcode's work is done by
  the host (`host/gc_ax.cpp`): each command list (the SDK's
  `__AXNextFrame` and MusyX's `salBuildCommandList`, studios chained by
  SETUP / DL_AND_VOL_MIX / UPLOAD_LRS, lists by MORE) is run when its
  address is mailed; voices are decoded from ARAM (DSP-ADPCM, PCM16,
  PCM8), resampled, enveloped, mixed with the per-millisecond PB updates,
  and the DSP-owned PB fields are written back so voices end and loop for
  the game. AX PBs in this SDK are 0xEC bytes. AI-DMA buffers go to EoP
  audio as they finish playing. Unknown commands/formats are loud stops.
- **SPR/time**: DEC one-shot timer, HID0/HID2/L2CR/BATs/SPRG backing
  store, PVR `0x00083214`, timebase and decrementer at CPU/12 (bus/4), idle-loop time
  skip to the next scheduled event.
- **Pacing and the overlay**: guest time is paced to wall time unless
  `--uncapped` or `--frames` is given (a `--seconds` limit still paces).
  The pacing origin moves when the guest falls more than 100 ms behind
  (startup, shader builds), so a stall is not run off at full speed later.
  Once a wall second the host hands EoP's performance overlay its numbers
  (`sagas_gx_graphics_metrics`, `sagas_gx_host_stats`,
  `sagas_gx_graphics_max_speed`): FPS = presented fields with new draws
  (game frames, not fields), speed = emulated / wall time, CPU = the share
  of the second not spent pacing, Max = speed / CPU share.
- **Vector stubs** (`0x500`/`0x900`/`0xC00`/…): a bounded runner executes
  only the SDK stub forms (SPRG save/restore, MSR moves, loads/stores,
  ori/andi, rotates, compares, branches, `mfcr`/`mcrfs`, sync/isync,
  `rfi`) in place and returns control to lifted code; anything else is a
  loud stop. **`sagas_sc_hle`** handles the `sc` PPCSync traps in place
  when RAM at `0xC00` holds the bare-`rfi` or the exact 7-word SDK
  handler; otherwise it returns 0 and the exception path stops loudly.

## Direct GX note

The textbook release path is typed GX records at the game's own GX call
sites with **zero FIFO bytes** and an EoP build with the FIFO decoder
compiled out (`NIMBUS_GX_NO_FIFO=ON`). That needs a per-game Direct GX
profile (the `dgx_game.py` word-for-word proof against a reference SDK
build) fed to the lifter as `gx_profile`. The recorded lift here used
the default chain (gather-pipe sites), and the local EoP build used for
testing has the FIFO decoder on. **Before any release claim:** produce
the profile, relift with it, rebuild EoP with `NIMBUS_GX_NO_FIFO=ON`,
and gate on zero FIFO bytes. Until then this port is a development
template, not a release candidate. See `docs/STATUS.md`.

## Saves

Slot A is a raw card image (`--save-dir`, default `<gameid>-A.raw`),
factory-formatted on first use with Hashi, persisted after program/
erase. A finished erase or page program raises EXIINT on EXI channel 0
when the game has enabled card interrupts (command `81 01`); without it the
SDK's block-map update stops after the erase and the card reads as
damaged. The game creates its save (`bayblade2002`, 7 blocks) and reads it
back on the next boot; continuing a saved player is not verified yet
(see STATUS).

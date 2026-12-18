# Status — 2026-12-17 (boot bring-up, Direct GX)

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

## Current stop

```
beyblade-gc: incomplete Direct GX draw at a command boundary (detail=0000002b pc=80022034 …)
```

A 4-vertex quad (`0x87 00 04`, 10 bytes per vertex) opened by `GXBegin`
at `0x80022030` is closed after 4 of its 40 vertex bytes. The game's next
vertex store writes the constant 0, and the lifter's Direct GX pass treats
a store block whose first value is a constant as the start of a new GX
command (0 = NOP). That ends the open draw. Fix in progress: blocks that
write while a draw is open must append to the draw.

## Not yet verified / not implemented

- First presented game frame, title, menus, gameplay, a fight.
- AX mixing (mailbox level only; DTK streaming decode goes to EoP audio).
- Memory-card save/reload round trip; pads beyond channel 0.
- Linux/Windows/Android packaging, launcher flow, netplay.

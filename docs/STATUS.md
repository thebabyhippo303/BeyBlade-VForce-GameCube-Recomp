# Status — 2026-12-17 (first boot session)

## Verified (observed in runs on this machine, EoP window session)

- Lift: 2,345 guest functions compiled to `19B532.so` (Kit 07 pinned,
  digests in `PROVENANCE.md`).
- Host boots the DOL entry, runs SDK `OSInit` (arena print
  `0x802b5c00 - 0x81700000`), EXI probe (IPL + card), SI login probe,
  DSP reset/ROM hello, and periodic VI interrupts. IPL UART prints the
  Dolphin SDK banners (EXI, SI, OS) to stderr.
- Interrupts: external (`0x500` stub runner) and PPCSync `sc` (in-place
  `sagas_sc_hle`) both work in practice — the game gets past them.
- EoP session opens (Vulkan), presents the renderer's own loading
  screen, and accepts stream writes. No game frame has been presented
  yet (see fault below), so the window still shows the EoP loading
  screen at the stop.
- Hashi `gc-dev` contract test builds and passes (`ctest`).

## Current fault (first loud stop after SDK init)

```
[mmiowr] … EXI/SI/DSP init …
[os] Arena : 0x802b5c00 - 0x81700000
beyblade-gc: write to unmapped address (detail=8180000a pc=8000897c … t=0.020 fields=1)
```

`pc=0x8000897c` is the block-zero loop in guest function `0x8000892c`
(an alloc-and-zero helper: allocate `arg*16` bytes from the system heap,
store ptr/size in a global descriptor, zero the block with 128-byte
blocks, CTR = arg>>3). Its destination cursor walks from `0x800b1a7a`
across all of RAM to `0x8180000a`. The loop count therefore comes from a
size argument that is not the small sizes (`128`) every direct caller in
the DOL passes — the value reaching `mtctr` is a pointer-sized number
(~`0x5aa000` implied by coverage). The allocator it calls
(`0x800491b0`, heap-indexed) reads the current-heap global at
`0x80036564` and the heap-array pointer from SDA; one of those holds a
pointer where an index/size is expected at this point in boot, i.e.
some earlier init diverged. Direct callers found statically all pass
`128`; the faulting call arrives without a normal return address in
`lr` (stale), so its caller is not yet identified.

Next step: identify that caller (break at the alloc helper with a
condition on the size argument, or trace stores to the heap globals at
`0x80036564` / SDA `-31536(r13)`), then find which earlier device answer
steered init into it. Candidates not yet fully verified: IPL SRAM field
layout, SI poll-mode slot layout, DSP INIT-task mail sequence.

## Not yet verified / not implemented

- First presented frame, title screen, attract mode, gameplay (blocked
  by the fault above). Menu/demo screenshots are not treated as proof
  anywhere in this project.
- GX via Direct GX typed records + `NIMBUS_GX_NO_FIFO=ON` EoP release
  build (see PORTING.md). Current runs use the session FIFO lane.
- AX mixing (mailbox-level only; DTK disc streaming decode *is* pushed
  to EoP audio via Hashi, but no AX voices are mixed).
- Memory-card save/load round-trip (empty-card first boot → save → reload).
- Pad input beyond channel 0 centred/no-buttons (window input callback
  is wired; not yet driven through menus because of the fault).
- Channels 1–3 pads, EXI slot B, DVD audio buffer config details,
  MI DMA, CP display-list execution beyond token-sync flushing.
- Performance figures: none claimed (uncapped boot only; no sustained
  fight exists yet to measure).

## How to reproduce the fault

```sh
scripts/build_all.sh /path/to/Beyblade.iso ~/eye-of-providence-public/build/renderer/base/native/sagas/libsagas_live_graphics.so
./build/beyblade-gc --core ../work/ppc/native/19B532.so --disc /path/to/Beyblade.iso \
  --eop ~/eye-of-providence-public/build/renderer/base/native/sagas/libsagas_live_graphics.so \
  --frames 300 --uncapped --status-every 100 --trace-di 20 --trace-si 20 --trace-dsp 20
# stops at fields=1 with the write above; --trace-exi/--trace-mmio show init traffic
```

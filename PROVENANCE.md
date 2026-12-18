# Provenance

Exact revisions used to produce the recorded lift/run, and what was
borrowed from where. Game inputs, generated code and saves are **not** in
this repository (see `.gitignore`); they live in the per-user work folder
(`../work/` next to this checkout, or `$BEY_WORK`).

## Game input (user-local, not committed)

- Title: Beyblade VForce: Super Tournament Battle (USA), GameCube `GBTE70`
- Disc file supplied by the owner at `~/Desktop/BeyBlade/` (a 7z archive
  misnamed `.zip`, containing one `.nkit.iso`, 248,737,792 bytes)
- Disc image SHA-256: `19b532fe72037fd3239d133e835d0216d5640ab33fe6a17cdf129862800cef12`
- Extracted `main.dol` SHA-256: `a064c55d3f1f043c2fbe4fbcb5661243bcc357cdbfa2134926469790d79794f0`
- DOL entry `0x80003140`; disc FST offset `0xd1900`, size `586`

## Lift (pinned Nimbus Lifter)

- Nimbus Lifter (Kit 07), commit `709d190520b044e1b854244da6dfda9199e1de8b`
  (pinned by `scripts/make_core.sh`):
  https://github.com/thebabyhippo303/Nimbus-Lifter/tree/709d190520b044e1b854244da6dfda9199e1de8b
  This commit added what the port needs to the lifter itself: the `images`
  option (several images in one native module), `rel_bss`,
  `GXBegin_count_reg` / `GXBegin_external` and vertex bytes joining an open
  draw. Earlier, this repository carried those as a patch to Kit 07
  (`adb48c0`); the generated source is the same, the digests below match
  the separate lifts made with the patch.
- Command: `nimbus-lift --profile lift/lift-profile.json --input <disc.iso>
  --out <work>/ppc --compile --jobs 4` (`scripts/make_core.sh`)
- Result (2026-12-18, this machine): status `compiled`, one module
  `native/GBTE70.so` SHA-256 `c9066406ed28428e3f5591e425fb051b2fe25fcba1815f4b2ce6810324171530`.
  - main `GBTE70` = `main.dol`: 2345 guest functions, SHA-256
    `a064c55d3f1f043c2fbe4fbcb5661243bcc357cdbfa2134926469790d79794f0`, source manifest `da5428944eb94d23eab9969c3c76d01982c2cad14048474d947d323e43b3a8f6`
  - `rel5_` GBTR05 = `menu.rel`: 533 guest functions,
    input SHA-256 `87cbad7b99885914c42998dc72d08e43457aebfd823c4e0aad006b7aa31aacf9`, source manifest `85c30c262d370a9d962b693d4081e38b89cc39d76cff8e0dba3d3d82c2d19264`
  - `rel4_` GBTR04 = `battle.rel`: 377 guest functions,
    input SHA-256 `a9b33d3f85039a4ec53e0dd11934a0ec00e60a4fe17f5d78e48ff3f4612dc12c`, source manifest `46a7d253c35f4c03fb004a9094de1d68df8701dda44a090a76c7cd52c4757217`
  `gameplay_verified: false` in `result.json`, as the lifter reports
  (gameplay is verified by playing, see `docs/STATUS.md`).
- The generated source tree and `.so` stay in the work folder. They are
  derived from the copyrighted game binary and are never committed here.

## Renderer (required, no fallback)

- Eye of Providence: https://github.com/thebabyhippo303/eye-of-providence
- Local build used for the recorded runs:
  `~/eye-of-providence-public/build/renderer/base/native/sagas/libsagas_live_graphics.so`
  (session build, `NIMBUS_GX_NO_FIFO=OFF` in that local build; see the
  Direct GX note in `docs/STATUS.md`).
- The host opens exactly one EoP GX window session
  (`sagas_gx_graphics_open` … `sagas_gx_stream_write`/`sagas_gx_stream_present`)
  and refuses to start without it. The "Nimbus" loading screen seen at
  startup is EoP's own session loading screen, not game or host code.

## Borrowed components (copied, with notices preserved)

- **Hashi `gc-dev`** (`third_party/hashi/components/gc-dev/`): DTK ADPCM
  decoder, memory-card format/checksum/flash-id, SRAM defaults. MIT,
  `third_party/hashi/LICENSE-MIT.txt`. Copied from the owner's local Hashi
  checkout (`~/hashi`, local HEAD `c06483abfe18f0b05ca2cd16762862ff0c3c20d3`;
  upstream https://github.com/thebabyhippo303/hashi-lib was at
  `7a2ee66aabcb1857e656ccbad5ac2f5701ded2de` when checked).
- **Hashi `gc-cheats`** (`third_party/hashi/components/gc-cheats/`): vendored
  for completeness (Action Replay `.ini` decrypt/apply); linked but not yet
  applied by the host. MIT, same notice file. Its test fixtures keep their
  own `.license` sidecars.

## Written for this port

- `host/gc_host.cpp`, `host/gc_disc.cpp`, `host/cpu_abi.h`: new GPLv3 host
  code written for this template. Hardware register facts and protocol
  semantics were taken from public documentation and from observing the
  game's register traffic (loud-stop logging first); the SDK vector-stub
  patterns and the PPCSync `sagas_sc_hle` in-place handling follow the
  TNRP textbook route. No emulator code is included or used at run time.
- `host/gc_ax.cpp`, `host/gc_ax.h`: the AX DSP microcode's frame work,
  written for this port (GPLv3) from the CPU side of the command lists: the
  public GameCube SDK reconstruction (doldecomp `dolsdk2004`: `AXCL.c`,
  `AXOut.c`, `AXVPB.c`, `AXAux.c`, `ax.h`) and the public MusyX runtime
  (AxioDL `musyx`, CC0: `hw_dspctrl.c`, `dspvoice.h`). The parameter-block
  size of this game's SDK (0xEC) was read from the sizes of `__AXPB` and
  `__AXVPB` in the disc's own `main.elf` symbols. No DSP or emulator code was
  used.
- `CMakeLists.txt`, `scripts/`, `tests/smoke.sh`, `launcher/`, `docs/`:
  new, GPLv3. `docs/screenshots/` are captures of this port running.

## Renderer release used by setup

- Eye of Providence 0.1.1 Linux release
  (https://github.com/thebabyhippo303/eye-of-providence/releases/tag/v0.1.1,
  tag commit `c34353e9d61a62b6a7b4380a5be9a3b370538563`), tarball
  `eye-of-providence-0.1.1-linux-x86_64.tar.gz` SHA-256
  `d703e2a9f65155673cbf46b8e974e9b148b6e47befb47478c235013dc402956d`
  (pinned in `scripts/build_eop.sh`; matches the release's `SHA256SUMS`).

## References consulted (not copied)

- `~/Desktop/TNRPREF/TNRP-Agent-References.md` and `c19b-architecture.html`
  (owner-supplied reference desk + C19B architecture diagram)
- *TNRP's Declassified Recomp Survival Guide* (`~/tnrp-guide-repo/`)
- Eye of Providence public headers/examples (`gx_session.h`, `gx_api.h`,
  `eop.h`, `gx_frame.h`, `examples/gx_session_host.c`)
- Nimbus Lifter Kit 07 public runtime/interface sources (module ABI,
  `nimbus-probe` entry pattern)
- Hashi public README/PROVENANCE (component catalogue)

The owner's private `~/nimbus` tree was used only as a read-only reference
for GameCube host register facts, per the owner's instruction; no code
from it is in this repository.

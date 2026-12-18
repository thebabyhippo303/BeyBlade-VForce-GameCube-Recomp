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

## Lift (pinned kit)

- Nimbus Lifter Kit 07, commit `adb48c039193a2c6a28f7df4abcf53e9278c8f44`
  (the pinned tree named in `TNRP-Agent-References.md`):
  https://github.com/thebabyhippo303/Nimbus-Lifter/tree/adb48c039193a2c6a28f7df4abcf53e9278c8f44
- Command: `nimbus-lift --target gc --input <disc.iso> --out <work>/ppc --compile --jobs 4`
- Result (2026-12-17, this machine): **2,345 guest functions**, status
  `compiled`, module `native/19B532.so` SHA-256
  `d4b485eb8908ad7928590958b074535d5dff52cef49fcebcc4fdd1270b07d57a`,
  source manifest SHA-256
  `38f6c3d6bb9a2ac318a4ee8ba70292e805afc79d94a29045ab13dc17bb4cbee7`.
  `gameplay_verified: false` in `result.json`, as the lifter reports.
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
- `CMakeLists.txt`, `scripts/`, `tests/smoke.sh`, `launcher/`, `docs/`:
  new, GPLv3.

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

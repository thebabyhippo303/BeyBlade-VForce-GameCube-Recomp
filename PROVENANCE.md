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
  decoder, memory-card format/checksum/flash-id, SRAM defaults. GPL-3.0,
  `third_party/hashi/LICENSE`. Copied from the owner's local Hashi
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

- Eye of Providence 0.1.4 Linux release, a GitHub pre-release published
  2026-12-18 19:04 CST
  (https://github.com/thebabyhippo303/eye-of-providence/releases/tag/v0.1.4,
  tag commit `c0dd6c3daf0f74c8ac731071de3ef3f93c670fcd`), tarball
  `eye-of-providence-0.1.4-linux-x86_64.tar.gz` SHA-256
  `6c8d4ec6a961226e4a9200025a48833f2ba327dd0a6d263cfaf241ea9ca844d8`
  (pinned in `scripts/build_eop.sh`). Changes since 0.1.2: 0.1.3 added
  `sagas_gx_efb_peek_z` (EoP `7607433`); 0.1.4 added `8d5b4ef` and
  `09f3cde` (TMEM preloads) and `b6b670d` (NaN light attenuation). None was
  made for this port. 69/69 EoP tests; trial scene pixel-identical to 0.1.3.
  Played through the launcher with this release on 2026-12-18 ~19:20 (see
  `docs/STATUS.md`).
- The recorded performance runs (README "Performance") used the 0.1.2
  release (tag commit `b158e0c2f6729cc81bab5a3f04c37758373eeddd`, tarball
  SHA-256 `26eaa5d04a08844ba283b559c06ed027b3712f5ea9129435bde898be8c1f9e92`)
  and have not been repeated on 0.1.4.
  Before 2026-12-18 ~04:00 the port used 0.1.1 (tag commit `c34353e`,
  SHA-256 `d703e2a9…956d`).

## Changes made to Eye of Providence for this port

Eye of Providence belongs to the same owner. This port does not carry a
patched copy: each change was made in the renderer's own repository,
tested there and released, and `scripts/build_eop.sh` pins that release.

- **0.1.2 — original-texture cache sized from memory** (EoP commit
  `0f2509e`, released in `v0.1.2`). In `renderer/base/graphics/aurora/lib/
  gfx/gxcore_draw.cpp` the cache of decoded original textures had a fixed
  limit of 64 MiB and 512 entries. This game's battle uses about 390 MiB in
  about 690 textures, so every picture evicted textures and decoded them
  again on the renderer's GPU thread (about 250 ms a picture: 5–6 game FPS
  at real speed in the battle intro and the stadium dips). The limit now
  follows available memory like the HD-pack budget: a quarter of what is
  available, at most an eighth of the system, 256–1024 MiB (Android
  128–512 MiB), 8192 entries; `GC_TEX_ORIG_MB` overrides it in development
  builds. EoP's 69 tests pass; its bundled trial scene renders
  pixel-identical to 0.1.1. Effect on this port: see README "Performance".

0.1.3 and 0.1.4 are later releases this port moved to; their changes are
listed under "Renderer release used by setup" and are not this port's.

## Code adapted from the Nimbus host (owner's permission)

On 2026-12-18 the owner allowed taking parts of the private Nimbus 2.4
host directly ("YOU CAN COPY THE FUCKING NIMBUS HOST DIRECTLY OKAY TAKE THE
BEST PARTS"). Adapted into `host/gc_host.cpp`, rewritten in this host's
C++ style, released here under GPL-3.0-only by the owner's leave:

- `hugetext` / `hugeram`: the core's code segment and guest RAM moved onto
  2 MiB pages (copy out, anonymous `MADV_HUGEPAGE` mapping, copy back
  nearest the dispatcher first, `MADV_COLLAPSE`, re-collapse on an
  idle-priority thread later).
- The idea and shape of the idle-loop skip (`--idle`) and of placing the CPU
  thread on its own P-core with the renderer's threads on the E-cores; the
  code for both is this host's own.
- The design of deterministic GPU sync (`det_sync`): the host counts the
  draw-done and token requests it publishes, waits for the renderer to
  execute them and raises them at the emulated point where they were
  published, so a replay of the same inputs is exact. Written for this host.

The VI display-interrupt half-line rule (an interrupt fires on the half-line
its HCT selects, past the half-line width = the second half) follows the
public description of the GameCube VI as implemented in Dolphin's
`VideoInterface.cpp`; no Dolphin code is used.

## References consulted (not copied)

- `~/Desktop/TNRPREF/TNRP-Agent-References.md` and `c19b-architecture.html`
  (owner-supplied reference desk + C19B architecture diagram)
- *TNRP's Declassified Recomp Survival Guide* (`~/tnrp-guide-repo/`)
- Eye of Providence public headers/examples (`gx_session.h`, `gx_api.h`,
  `eop.h`, `gx_frame.h`, `examples/gx_session_host.c`)
- Nimbus Lifter Kit 07 public runtime/interface sources (module ABI,
  `nimbus-probe` entry pattern)
- Hashi public README/PROVENANCE (component catalogue)

Until 2026-12-18 the owner's private `~/nimbus` tree was used only as a
read-only reference for GameCube host register facts, per the owner's
instruction. Since then the parts listed under "Code adapted from the
Nimbus host" are in this repository, by the owner's permission.

## Hashi

`third_party/hashi` holds Hashi components (`gc-dev`: memory card, DTK, SRAM;
`gc-cheats`). Upstream, https://github.com/thebabyhippo303/hashi-lib, is now
licensed GPL-3.0 (its `LICENSE` at `5759a7031c9cbeef36b8af0333ca1bca4ca06981`,
copied to `third_party/hashi/LICENSE`); its source files still carry the MIT SPDX
header they had, as the copies here do.

## v0.1.0 Multi-Platform Upgrade & Shared Kami-No-Shinden Host (Linux, Windows x64, Android arm64, Cross-Platform LAN)

- Pinned Nimbus Lifter bumped to `70c9e2c9b58d974e8929e955878f051981de7795`, compiled with `-O2 -fno-semantic-interposition` + `-Wl,-Bsymbolic-functions`.
- Eye of Providence pinned to `0.1.7` on Linux/Windows desktop and `0.1.8` on Android arm64.
- Migrated from in-tree `host/` + `third_party/` onto the shared GPL-3.0 GameCube host **Kami-No-Shinden** (`https://github.com/thebabyhippo303/Kami-No-Shinden`, commit `3a2ebd531e27daf981d5ef1a7b0c7675885658e2`, tree SHA-256 `fccb2d7b4e694622fd283c4b2b544975d952756a24358e4712e5bce0471112bb`, pinned and staged into binary packages by `scripts/kami.py`), which was extracted directly from this port's host with all ARM64 slice-timer (`-48.5%` cycles), shared multi-REL `memfd`, zero-alloc `host_gx_lift`, latched `SelectThread` VI half-line skip, and `KMGL` cross-platform UDP input-lockstep LAN improvements.
- Added portable Windows x64 multi-REL builders (`scripts/make_core.py`, `scripts/package_windows.sh`, `scripts/package_windows.ps1`, `launcher/launcher_tk.py`) and Android arm64 multi-image REL app & cross-compiler (`android/`), adapted from the GPL-3.0 SBK `v0.1.0` template (`9d565ee`).

## Finished programs, version 0.2.3

| System | File | SHA-256 |
| :--- | :--- | :--- |
| Linux x86-64 | `beyblade-vforce-super-tournament-battle-gbte70-linux-x86_64.run` | `3072e5ae318539d40649dc541c4bdd6ad0336e6d15b06b4bf2806a2019427316` |
| Windows x64 | `beyblade-vforce-super-tournament-battle-gbte70-windows-x86_64.exe` | `a34d3f692cecc3b37044053102401badaa1cc1989782b9c74d90cf62ba834de0` |
| Android arm64 | `beyblade-vforce-super-tournament-battle-gbte70-android-arm64.apk` | `3c79feb7e1cdd671d7f1415d045e0cb6c236a344ecc40e824c45a20621376c55` |

- **Host:** https://github.com/thebabyhippo303/Kami-No-Shinden (`5edcd97a8040bb4d02544514998df20b15785244`)
- **Renderer:** https://github.com/thebabyhippo303/eye-of-providence (`v0.1.21`)
- **Lifter:** https://github.com/thebabyhippo303/Nimbus-Lifter (`3afce85e80091062fe991789825548c9d95c1408`)
- **Bundled shader seed:** `initial_pipeline_cache.db` (31 verified Aurora pipelines precompiled at startup)

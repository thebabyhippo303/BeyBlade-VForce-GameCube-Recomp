# Provenance

## Game input (not in this repository)

- Beyblade VForce: Super Tournament Battle, GameCube `GBTE70`, SHA-256 of `main.dol`: `a064c55d3f1f043c2fbe4fbcb5661243bcc357cdbfa2134926469790d79794f0`

`build.py` checks the game ID and `main.dol` before it uses a disc.

## Finished programs, version 0.2.5

| System | File | SHA-256 |
| :--- | :--- | :--- |
| Linux x86-64 | `beyblade-vforce-super-tournament-battle-gbte70-linux-x86_64.run` | `340968b884ad95a324612408b261245ca7d83b38c3d41e780973d84a14b826a5` |
| Windows x64 | `beyblade-vforce-super-tournament-battle-gbte70-windows-x86_64.exe` | `495a82f858f5e96ed9750fdc95e5ccd01e51329af0aa46062ca3013e2d67089a` |
| Android arm64 | `beyblade-vforce-super-tournament-battle-gbte70-android-arm64.apk` | `e70842dfa23694fb566f4fad81dec0cd30df2f3185fd3cb8275c37d93956a3c1` |

These record how the programs were made. They don't say how far the game has been played.

## Parts fetched when building

| Part | Source | Revision |
| :--- | :--- | :--- |
| Host | https://github.com/thebabyhippo303/Kami-No-Shinden | `6d4b5437bf5b5f779dc0931b54af9e8170af176b` |
| Renderer | https://github.com/thebabyhippo303/eye-of-providence | `v0.1.26` |
| Lifter | https://github.com/thebabyhippo303/Nimbus-Lifter | `66c75eb4c045be1be1324e05ce33ac24fa9ce8c0` |
| SDL 3.4.10 | https://github.com/libsdl-org/SDL | `12b34280415ec8418c864408b93d008a20a6530687ee613d60bfbd20411f2785` (archive SHA-256) |

## Third-party files in this repository

| File | What it is | License |
| :--- | :--- | :--- |
| `launcher/src/stb_truetype.h` | Font drawing, by Sean Barrett | MIT or Unlicense |
| `launcher/src/tnrp_fonts.inc` | The Lato font, by Łukasz Dziedzic | OFL-1.1 |
| `launcher/import/src/launcher/vendor/zstd` | zstd, for compressed discs and the program's own package, by Meta Platforms, Inc. and affiliates | BSD-3-Clause |
| `launcher/import/src/launcher/vendor/lzma` | LZMA SDK, for 7z archives and compressed discs, by Igor Pavlov | LZMA-SDK-9.22 |
| `launcher/import/src/launcher/vendor/bzip2` | bzip2, for compressed discs, by Julian R Seward | bzip2-1.0.6 |
| `launcher/import/src/third_party/unrar` | UnRAR 7.3.2, opens RAR archives. It may not be used to make a RAR archiver, by Alexander Roshal | LicenseRef-UnRAR |

The icons are drawn by a program from the game's name and code. They contain no game art.

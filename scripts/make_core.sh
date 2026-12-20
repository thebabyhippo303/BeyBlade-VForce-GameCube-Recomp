#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Lift one of this port's games (GBTE70) with the Nimbus Lifter (pinned commit 70c9e2c) into
# one native core. The disc image and everything generated from it stay
# OUTSIDE this repository (see .gitignore): this script writes only to $WORK
# (default ../work next to this checkout).
#
#   scripts/make_core.sh /path/to/game.iso
#
# One lift, one module: main.dol (these games have no REL modules). The game is
# the disc's; its lift profile and Direct GX descriptor are in lift/<game id>/
# (the descriptor comes from the lifter's dgx_game.py), and the lift goes to
# $WORK/<game id>/ppc. A game with no profile yet is refused with that reason.
#
# The core is compiled at -O3 (BEY_OPT=O0..O3 overrides; the lifter's own
# default is O0, a debugging build).
#
# Inputs decided by tools, not by eye: the lifter reads the disc, finds the
# functions and refuses (non-zero exit) if any reached instruction is
# unsupported. Two runs of the same inputs produce byte-identical source
# (result.json records the digests).
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# The desktop linker adds a build ID to each image in its own staging tree.
exec python3 -IB "$REPO_ROOT/scripts/make_core.py" "${1:?usage: make_core.sh /path/to/game.iso}"

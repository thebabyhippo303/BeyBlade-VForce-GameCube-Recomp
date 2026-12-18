#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (c) 2026 The Beyblade GC Template contributors.
"""Refresh a patched kit copy's SHA256SUMS lines for the files a patch changes.

usage: refresh_kit_sums.py KIT_DIR PATCH
"""
import hashlib
import pathlib
import sys

kit, patch = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
changed = [line[6:].strip() for line in patch.read_text().splitlines() if line.startswith('+++ b/')]
sums = kit / 'SHA256SUMS'
lines = sums.read_text().splitlines()
for name in changed:
    digest = hashlib.sha256((kit / name).read_bytes()).hexdigest()
    for i, line in enumerate(lines):
        if line.endswith('  ' + name):
            lines[i] = digest + '  ' + name
            break
    else:
        sys.exit('refresh_kit_sums: ' + name + ' is not in SHA256SUMS')
sums.write_text('\n'.join(lines) + '\n')

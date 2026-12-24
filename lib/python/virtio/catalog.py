# SPDX-License-Identifier: Apache-2.0
"""Read the registered tests from a Virtio runner."""

import subprocess
import sys


def read_catalog(executable):
    """Return test IDs, descriptions and device metadata from the TSV catalog."""
    result = subprocess.run([executable, "--list-tsv"], capture_output=True, text=True)
    if result.returncode != 0:
        sys.exit(f"Failed to list tests: {result.stderr}")
    tests = []
    info = {}
    meta = {}
    for line in result.stdout.splitlines():
        fields = line.split("\t")
        if len(fields) < 4:
            continue
        tid, desc, ver, sec = fields[:4]
        tests.append(tid)
        info[tid] = (desc, ver, sec)
        if len(fields) >= 6:
            meta[tid] = {
                "device_id": int(fields[4], 16),
                "flags": int(fields[5]),
                "required_features": int(fields[6], 16) if len(fields) >= 7 else 0,
                "min_queues": int(fields[7]) if len(fields) >= 8 else 0,
            }
    return tests, info, meta

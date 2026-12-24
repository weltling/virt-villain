# SPDX-License-Identifier: Apache-2.0
"""Shared Virtio command line options and banner."""

from pathlib import Path
from virtio import output_directory

import subprocess
import sys

from rig import images

INIT_BINARY = str(output_directory(Path(__file__).resolve().parents[3]) / "init")


def add_disk_format(parser):
    parser.add_argument("-d", "--disk-type", choices=images.FORMATS,
                        default="raw", help="Disk image format (default: raw)")


def add_block_io(parser):
    parser.add_argument("--io-engine", choices=("default", "io_uring", "aio", "sync"),
                        default="default", help="Block IO engine (default: default)")
    parser.add_argument("--direct", action="store_true",
                        help="Open block backing files with O_DIRECT")


def print_banner(f=sys.stderr, init_binary=INIT_BINARY):
    """Emit the Virt Villain banner from the guest binary when available."""
    try:
        out = subprocess.check_output([init_binary, "--banner"],
                                      stderr=subprocess.DEVNULL)
        f.write(out.decode())
        f.flush()
    except (FileNotFoundError, OSError, subprocess.CalledProcessError):
        pass

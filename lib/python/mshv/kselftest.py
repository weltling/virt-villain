# SPDX-License-Identifier: Apache-2.0
"""Build the MSHV selftests that a kernel source tree carries."""

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[3]
SOURCE = "tools/testing/selftests/drivers/mshv"
PROGRAM = "mshv"
RECORD = "kselftest.json"


def build(target, source):
    """Build the selftests of source into target and record whether it has any."""
    source, output = Path(source).resolve(), target / "kselftest"
    selftests = source / SOURCE
    record = {"source": str(source), "binary": None}
    if output.exists():
        shutil.rmtree(output)
    output.mkdir(parents=True)
    if (selftests / "Makefile").is_file():
        headers, objects = output / "headers", output / "build"
        headers.mkdir()
        objects.mkdir()
        # Options of the Make that started this build do not concern the kernel.
        environment = {key: value for key, value in os.environ.items()
                       if key not in ("MAKEFLAGS", "MFLAGS", "MAKELEVEL", "MAKEOVERRIDES",
                                      "CFLAGS", "CPPFLAGS", "LDFLAGS", "TARGET")}
        subprocess.run(["make", "-s", "-C", str(source), f"O={headers}", "ARCH=x86", "headers"],
                       env=environment, check=True)
        subprocess.run(["make", "-C", str(selftests), "ARCH=x86", f"OUTPUT={objects}",
                        f"KHDR_INCLUDES=-isystem {headers / 'usr/include'}", "LDFLAGS=-static",
                        f"CC={os.environ.get('CC') or 'gcc'}"], env=environment, check=True)
        binary = output / PROGRAM
        shutil.copy2(objects / PROGRAM, binary)
        shutil.rmtree(headers)
        shutil.rmtree(objects)
        record["binary"] = str(binary)
        print(binary, flush=True)
    else:
        print(f"{source} has no MSHV selftests", flush=True)
    (output / RECORD).write_text(json.dumps(record, indent=2) + "\n")


def build_main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, help="Kernel source tree")
    args = parser.parse_args()
    if not args.source.strip() or not (Path(args.source) / "Makefile").is_file():
        parser.error("Set MSHV_SOURCE to the kernel source directory")
    from .build import create_build
    try:
        build(create_build(ROOT).context().target, args.source)
    except (OSError, RuntimeError, subprocess.SubprocessError) as error:
        parser.exit(2, f"Kernel selftest build failed: {error}\n")


if __name__ == "__main__":
    build_main()

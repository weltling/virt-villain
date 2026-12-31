# SPDX-License-Identifier: Apache-2.0
"""Build optional Linux images from releases, archives, local trees or Git."""

import argparse
from datetime import datetime, timezone
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.parse
import urllib.request
from rig import artifacts
from rig.artifacts import sha256


RELEASES_URL = "https://www.kernel.org/releases.json"
PROFILE = Path(__file__).resolve().parents[3] / "kernel/rig"
RELEASE_VERSION = r"[1-9][0-9]*\.[0-9]+(?:\.[0-9]+)?"


def config_values(text):
    values = {}
    for line in text.splitlines():
        if line.startswith("CONFIG_") and "=" in line:
            key, value = line.split("=", 1)
            values[key] = value
        elif line.startswith("# CONFIG_") and line.endswith(" is not set"):
            values[line.split()[1]] = "n"
        elif line.strip() and not line.startswith("#"):
            raise RuntimeError(f"Invalid configuration line: {line}")
    return values


def _layer(directory, arch):
    return [path for path in (directory / "common.config", directory / f"{arch}.config")
            if path.is_file()]


def fragments():
    """Return the names of the optional config chunks Rig provides."""
    return sorted(path.name for path in (PROFILE / "fragments").iterdir() if path.is_dir())


def profile(arch, suite=None):
    """Return the release manifest and config fragments of the profile.

    The Rig base profile provides what the appliance harness needs and a
    fallback release. A suite profile directory is layered on top. Its
    manifest.json entries override the base and its fragments list
    selects Rig chunks from kernel/fragments, applied in that order.
    The suite common.config and ARCH.config come last. Chunks and suite
    configs may add options and override chunk values but must not change
    base values.
    """
    manifest = json.loads((PROFILE / "manifest.json").read_text())
    base = _layer(PROFILE, arch)
    if suite is None:
        return manifest, base
    suite = Path(suite).resolve()
    if not suite.is_dir():
        raise RuntimeError(f"Kernel profile directory not found: {suite}")
    if (suite / "manifest.json").is_file():
        manifest.update(json.loads((suite / "manifest.json").read_text()))
    chunks = manifest.pop("fragments", [])
    if not isinstance(chunks, list) or not all(isinstance(name, str) for name in chunks):
        raise RuntimeError(f"{suite / 'manifest.json'} fragments must be a list of names")
    layers = []
    for name in chunks:
        if name not in fragments():
            raise RuntimeError(f"Unknown kernel fragment {name!r}. "
                               f"Available: {', '.join(fragments())}")
        layers += _layer(PROFILE / "fragments" / name, arch)
    layers += _layer(suite, arch)
    required = config_values(merge_configs(base))
    added = config_values(merge_configs(layers))
    changed = [f"{key}={added[key]}" for key in required
               if key in added and added[key] != required[key]]
    if changed:
        raise RuntimeError(f"{suite} changes options the appliance harness needs: "
                           f"{', '.join(changed)}. Use --config to replace the profile.")
    return manifest, base + layers


def merge_configs(paths):
    values = {}
    for path in paths:
        values.update(config_values(path.read_text()))
    return "".join(f"# {key} is not set\n" if value == "n"
                   else f"{key}={value}\n" for key, value in values.items())


def verify_config(requested, actual, *, allow_adjustments=False):
    values = config_values(actual)
    missing = [f"{key}={value} -> {values.get(key, 'n')}"
               for key, value in config_values(requested).items()
               if values.get(key, "n") != value]
    if missing:
        if allow_adjustments:
            print("warning: Kconfig adjusted base configuration options:\n  "
                  + "\n  ".join(missing), file=sys.stderr)
            return
        raise RuntimeError("Kernel configuration did not retain requested options: "
                           + ", ".join(missing))


def parallel_make(environment=None):
    """Return whether the environment requests parallel GNU Make jobs."""
    variables = os.environ if environment is None else environment
    flags = variables.get("MAKEFLAGS", "").split()
    return any(flag in ("-j", "--jobs")
               or flag.startswith(("-j", "--jobs=", "--jobserver-auth=",
                                   "--jobserver-fds="))
               for flag in flags)


def kernel_url(version):
    major = version.split(".", 1)[0]
    return f"https://cdn.kernel.org/pub/linux/kernel/v{major}.x/linux-{version}.tar.xz"


def latest_stable():
    with urllib.request.urlopen(RELEASES_URL, timeout=30) as response:
        data = json.load(response)
    releases = data.get("releases") if isinstance(data, dict) else None
    if not isinstance(releases, list):
        raise RuntimeError("Invalid kernel.org release metadata")
    stable = [entry for entry in releases
              if isinstance(entry, dict) and entry.get("moniker") == "stable"
              and not entry.get("iseol", False)
              and isinstance(entry.get("version"), str)
              and re.fullmatch(RELEASE_VERSION, entry["version"])]
    if not stable:
        raise RuntimeError("kernel.org did not report a stable release")
    release = max(stable, key=lambda entry: tuple(map(int, entry["version"].split("."))))
    released = release.get("released")
    epoch = released.get("timestamp") if isinstance(released, dict) else None
    if not isinstance(epoch, int) or epoch < 0:
        raise RuntimeError("Stable release has no valid release timestamp")
    return {"version": release["version"], "source_date_epoch": epoch}


def kernel_checksum(version):
    url = kernel_url(version).rsplit("/", 1)[0] + "/sha256sums.asc"
    filename = f"linux-{version}.tar.xz"
    with urllib.request.urlopen(url, timeout=30) as response:
        for line in response:
            match = re.fullmatch(r"([0-9a-fA-F]{64})\s+\*?" + re.escape(filename),
                                 line.decode("utf-8").strip())
            if match:
                return match[1].lower()
    raise RuntimeError(f"No SHA256 for {filename} in {url}")


def resolve_release(args, manifest):
    selection = ("pinned" if args.pinned else "version" if args.version else
                 "latest-stable" if args.latest_stable else manifest.get("default"))
    if selection == "latest-stable":
        if args.offline:
            raise RuntimeError("Latest stable resolution requires network access. "
                               "Use --pinned, --version with --sha256 or a local source.")
        release = latest_stable()
    elif selection == "pinned":
        release = {key: manifest[key] for key in
                   ("version", "sha256", "source_date_epoch")}
    elif selection == "version" and args.version:
        release = {"version": args.version, "source_date_epoch": 0}
        if args.version == manifest.get("version"):
            release.update(sha256=manifest["sha256"],
                           source_date_epoch=manifest["source_date_epoch"])
    else:
        raise RuntimeError(f"Unknown default source selection: {selection}")
    version = release["version"]
    if not isinstance(version, str) or not re.fullmatch(RELEASE_VERSION, version):
        raise RuntimeError(f"Invalid kernel release version: {version}")
    if args.sha256:
        release["sha256"] = args.sha256
    if "sha256" not in release:
        if args.offline:
            raise RuntimeError("Offline --version requires --sha256 or the bundled pin")
        release["sha256"] = kernel_checksum(version)
    release.update(url=kernel_url(version), selection=selection, checksum_verified=True)
    print(f"Resolved {selection}: Linux {version}", flush=True)
    return release


def download(url, destination):
    print(f"Fetching {url}", flush=True)
    artifacts.download(url, destination)


def verify_archive(archive, expected):
    digest = sha256(archive)
    if expected and digest != expected:
        raise RuntimeError(f"SHA256 mismatch for {archive}: {digest}, expected {expected}")
    return digest


def cached_download(cache, archive, url, expected=None, offline=False):
    with (cache / "download.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if not archive.exists():
            if offline:
                raise RuntimeError(f"Offline source archive is missing: {archive}. "
                                   "Preload it or use --archive.")
            archive.parent.mkdir(parents=True, exist_ok=True)
            partial = archive.with_name(archive.name + ".part")
            try:
                download(url, partial)
                verify_archive(partial, expected)
                partial.replace(archive)
            finally:
                partial.unlink(missing_ok=True)
    return archive


def archive_source(cache, archive, expected=None):
    digest = verify_archive(archive, expected)
    source = cache / "sources" / digest
    with (cache / "source.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if not source.exists():
            if not hasattr(tarfile, "data_filter"):
                raise RuntimeError("Safe archive extraction requires Python "
                                   "with tarfile.data_filter support")
            with tempfile.TemporaryDirectory(prefix="extract-", dir=cache) as work:
                extracted = Path(work) / "source"
                extracted.mkdir()
                with tarfile.open(archive, "r:*") as bundle:
                    bundle.extractall(extracted, filter="data")
                if not (extracted / "Makefile").is_file():
                    entries = list(extracted.iterdir())
                    if len(entries) != 1 or not entries[0].is_dir():
                        raise RuntimeError("Archive must contain a Linux source root "
                                           "or a single top level directory")
                    extracted = entries[0]
                if not (extracted / "Makefile").is_file():
                    raise RuntimeError("Source archive contains no Linux Makefile")
                source.parent.mkdir(parents=True, exist_ok=True)
                extracted.rename(source)
        if not (source / "Makefile").is_file():
            raise RuntimeError(f"Cached archive source contains no Linux Makefile: {source}")
    return source, digest


def checked_source(cache, release, offline=False):
    version = release["version"]
    archive = cache / f"linux-{version}.tar.xz"
    cached_download(cache, archive, kernel_url(version), release["sha256"], offline)
    source, _ = archive_source(cache, archive, release["sha256"])
    return source


def rebuildable_trees(root):
    """Return extracted archive sources and build trees below root.

    A build recreates both. A build tree is listed once its images were copied
    out or when it holds no boot image. Archives, Git caches, local checkouts
    and images are never listed.
    """
    trees = []
    for directory, subdirectories, files in os.walk(root):
        path = Path(directory)
        if ".git" in subdirectories or ".git" in files:
            subdirectories.clear()
        elif "source.lock" in files and "sources" in subdirectories:
            subdirectories.remove("sources")
            trees.extend(child for child in (path / "sources").iterdir() if child.is_dir())
        elif "inputs.json" in files and "build.lock" in files:
            subdirectories.clear()
            copied = path.parent / "images" / f"build-{path.name}.json"
            booted = any((path / "arch" / arch / "boot" / image).is_file()
                         for arch, image in (("x86", "bzImage"), ("arm64", "Image")))
            if copied.is_file() or not booted:
                trees.append(path)
    return sorted(trees)


def git_output(*args):
    return subprocess.check_output(["git", *map(str, args)], text=True).strip()


def git_source(cache, url, ref):
    identity = hashlib.sha256(url.encode()).hexdigest()
    repository = cache / "git" / identity
    repository.mkdir(parents=True, exist_ok=True)
    with (repository / "source.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        bare = repository / "repository.git"
        if not bare.exists():
            subprocess.run(["git", "init", "--bare", str(bare)], check=True)
        subprocess.run(["git", f"--git-dir={bare}", "fetch", "--depth=1",
                        "--no-tags", "--", url, ref], check=True)
        commit = git_output(f"--git-dir={bare}", "rev-parse", "FETCH_HEAD^{commit}")
        epoch = int(git_output(f"--git-dir={bare}", "show", "-s", "--format=%ct",
                               commit))
        subprocess.run(["git", f"--git-dir={bare}", "update-ref",
                        "refs/heads/source", commit], check=True)
        source = repository / commit
        if not source.exists():
            with tempfile.TemporaryDirectory(prefix="checkout-",
                                             dir=repository) as work:
                checkout = Path(work) / "source"
                subprocess.run(["git", "clone", "--no-checkout", "--branch",
                                "source", str(bare), str(checkout)], check=True)
                subprocess.run(["git", "-C", str(checkout), "checkout",
                                "--detach", commit], check=True)
                checkout.rename(source)
        if (git_output("-C", source, "rev-parse", "HEAD") != commit
                or git_output("-C", source, "status", "--porcelain")):
            raise RuntimeError(f"Cached Git source has local changes: {source}")
    return source, {"commit": commit, "source_date_epoch": epoch}


def options_digest(text):
    """Return a digest of the options in text that ignores comments and their order."""
    return hashlib.sha256(json.dumps(sorted(config_values(text).items())).encode()).hexdigest()


def previous_build(release, arch):
    """Return the metadata of the finished images in release, or None without usable images."""
    try:
        previous = json.loads((release / f"build-{arch}.json").read_text())
        images = {}
        for kind, image in previous["images"].items():
            # The output directory may have moved since the build.
            path = release / Path(image["path"]).name
            if sha256(path) != image["sha256"]:
                return None
            images[kind] = {"path": str(path), "sha256": image["sha256"]}
        if not images or not (release / f"config-{arch}").is_file():
            return None
    except (OSError, ValueError, KeyError, TypeError, AttributeError):
        return None
    return dict(previous, images=images)


def rebuild_reasons(previous, config, args, provenance, requested):
    """Return why the images of previous do not serve this request."""
    reasons = []
    content = [previous.get(key) for key in ("sha256", "commit")]
    if content != [provenance.get(key) for key in ("sha256", "commit")]:
        versions = previous.get("version"), provenance.get("version")
        reasons.append("Linux {1} instead of {0}".format(*versions)
                       if all(versions) and versions[0] != versions[1]
                       else "another kernel source")
    if previous.get("options_sha256") not in (None, options_digest(requested)) or (
            "options_sha256" not in previous and previous.get("requested_sha256")
            != hashlib.sha256(requested.encode()).hexdigest()):
        built = config_values(config)
        changed = [f"{key}={value}" for key, value in config_values(requested).items()
                   if built.get(key, "n") != value]
        shown = ", ".join(changed[:5]) + (", ..." if len(changed) > 5 else "")
        reasons.append(f"changed options {shown}".rstrip())
    if previous.get("cross_compile") != args.cross_compile:
        reasons.append("another cross compiler")
    if args.source_date_epoch not in (None, previous.get("source_date_epoch")):
        reasons.append("another source date")
    return reasons


def keep_build(release, args, provenance, requested, strict):
    """Report finished images that serve this request and return True, or return False."""
    if args.rebuild or not (provenance.get("sha256") or provenance.get("commit")):
        # The content of a local source tree can change without a trace.
        return False
    previous = previous_build(release, args.arch)
    if previous is None:
        return False
    config = (release / f"config-{args.arch}").read_text()
    reasons = rebuild_reasons(previous, config, args, provenance, requested)
    if reasons:
        print(f"Building again: {', '.join(reasons)}", flush=True)
        return False
    try:
        verify_config(strict, config)
    except RuntimeError:
        return False
    version = previous.get("version")
    print(f"{'Linux ' + version if version else 'The kernel'} is up to date", flush=True)
    for image in previous["images"].values():
        print(image["path"], flush=True)
    if args.result:
        write_result(args.result, previous, release, args.arch)
    return True


def write_result(destination, result, release, arch):
    """Store result at destination, which must not replace a kernel output."""
    destination = destination.resolve()
    reserved = {(release / name).resolve() for name in (
        f"config-{arch}", f"build-{arch}.json", f"SHA256SUMS-{arch}")}
    for image in result["images"].values():
        path = Path(image["path"])
        reserved.update((path.resolve(), path.with_suffix(".sha256").resolve()))
    if destination in reserved:
        raise RuntimeError(f"Result path collides with a kernel output: {destination}")
    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".kernel-result-",
                                     dir=destination.parent) as temporary:
        staged = Path(temporary) / "result.json"
        staged.write_text(json.dumps(result, indent=2) + "\n")
        staged.replace(destination)


def discard_build(output):
    """Remove the build tree in output. The caller holds build.lock."""
    for path in output.iterdir():
        if path.name == "build.lock":
            continue
        if path.is_dir() and not path.is_symlink():
            shutil.rmtree(path)
        else:
            path.unlink()


def build(args):
    manifest, fragments = profile(args.arch, args.profile_dir)
    configs = ([args.base_config, *(args.config or [])] if args.base_config else
               args.config or fragments)
    configs += args.extra_config or []
    requested = merge_configs(configs)
    strict = (merge_configs([*(args.config or []), *(args.extra_config or [])])
              if args.base_config else requested)
    if not config_values(requested):
        raise RuntimeError("No configuration options were supplied")
    cache = args.cache_dir.resolve()
    cache.mkdir(parents=True, exist_ok=True)
    if args.source:
        source = args.source.resolve()
        provenance = {"source": str(source), "source_date_epoch": 0}
    elif args.git_url:
        if args.offline:
            raise RuntimeError("Offline mode does not fetch Git sources. "
                               "Use --source with a prepared local checkout.")
        source, provenance = git_source(cache, args.git_url, args.ref)
        provenance.update(git_url=args.git_url, ref=args.ref)
    elif args.archive or args.url:
        if args.archive:
            archive = args.archive.resolve()
            provenance = {"archive": str(archive)}
        else:
            identity = hashlib.sha256(args.url.encode()).hexdigest()
            archive = cache / "downloads" / identity / "archive"
            cached_download(cache, archive, args.url, args.sha256, args.offline)
            provenance = {"url": args.url}
            if not args.sha256:
                print("warning: no expected SHA256 supplied for --url. "
                      "The computed digest records content but does not verify it.",
                      file=sys.stderr)
        source, digest = archive_source(cache, archive, args.sha256)
        provenance.update(sha256=digest, checksum_verified=bool(args.sha256),
                          source_date_epoch=0)
    else:
        provenance = resolve_release(args, manifest)
        release = (args.output.resolve() if args.output else
                   cache / f"{provenance['version']}-{manifest['revision']}") / "images"
        # Look before the download, which an existing image makes needless.
        if keep_build(release, args, provenance, requested, strict):
            return
        source = checked_source(cache, provenance, args.offline)
    if not (source / "Makefile").is_file():
        raise RuntimeError(f"Not a Linux source tree: {source}")
    root = (args.output.resolve() if args.output else
            cache / f"{provenance['version']}-{manifest['revision']}")
    if root == source or root in source.parents or source in root.parents:
        raise RuntimeError("Build output and kernel source must be separate trees")
    release = root / "images"
    if not provenance.get("selection") and keep_build(release, args, provenance, requested,
                                                      strict):
        return
    output = root / args.arch
    output.mkdir(parents=True, exist_ok=True)
    with (output / "build.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        identity = {"source": str(source), "arch": args.arch,
                    "cross_compile": args.cross_compile,
                    "requested_sha256": hashlib.sha256(requested.encode()).hexdigest()}
        identity_path = output / "inputs.json"
        if identity_path.exists():
            previous = json.loads(identity_path.read_text())
            # Kbuild handles changed options, but objects of another source or compiler
            # must not remain.
            if not isinstance(previous, dict) or any(
                    previous.get(key) != identity[key]
                    for key in ("source", "arch", "cross_compile")):
                discard_build(output)
        if args.base_config:
            identity["strict_sha256"] = hashlib.sha256(strict.encode()).hexdigest()
        identity_path.write_text(json.dumps(identity, indent=2) + "\n")
        fragment = output / "requested.config"
        fragment.write_text(requested)
        epoch = (args.source_date_epoch if args.source_date_epoch is not None
                 else provenance["source_date_epoch"])
        timestamp = datetime.fromtimestamp(epoch, timezone.utc).strftime(
            "%Y-%m-%d %H:%M:%S UTC")
        env = dict(os.environ, KCONFIG_ALLCONFIG=str(fragment),
                   KBUILD_BUILD_USER=args.build_user, KBUILD_BUILD_HOST="guest",
                   KBUILD_BUILD_VERSION="1", KBUILD_BUILD_TIMESTAMP=timestamp,
                   SOURCE_DATE_EPOCH=str(epoch), LC_ALL="C", TZ="UTC")
        arch = "x86" if args.arch == "x86_64" else "arm64"
        command = ["make", "-C", str(source), f"O={output}", f"ARCH={arch}"]
        if args.cross_compile:
            command.append(f"CROSS_COMPILE={args.cross_compile}")
        if "RUSTC" in env:
            command.append(f"RUSTC={env['RUSTC']}")
        subprocess.run(command + ["allnoconfig"], env=env, check=True, close_fds=False)
        actual = (output / ".config").read_text()
        verify_config(strict, actual)
        if args.base_config:
            verify_config(requested, actual, allow_adjustments=True)
        targets = ["vmlinux", "bzImage"] if arch == "x86" else ["Image"]
        jobs = args.jobs
        if jobs is None and not parallel_make(env):
            jobs = 4
        build_command = command + ([f"-j{jobs}"] if jobs is not None else []) + targets
        subprocess.run(build_command, env=env, check=True, close_fds=False)
        images = (
            {"vmlinux": output / "vmlinux",
             "bzImage": output / "arch/x86/boot/bzImage"}
            if arch == "x86" else
            {"Image": output / "arch/arm64/boot/Image"})
        release.mkdir(exist_ok=True)
        checksums = []
        artifacts = {}
        for kind, image in images.items():
            name = f"{kind}-{'arm64' if args.arch == 'aarch64' else args.arch}"
            destination = release / name
            partial = destination.with_suffix(".tmp")
            try:
                shutil.copyfile(image, partial)
                checksum = sha256(partial)
                partial.replace(destination)
            finally:
                partial.unlink(missing_ok=True)
            destination.with_suffix(".sha256").write_text(f"{checksum}  {name}\n")
            checksums.append(f"{checksum}  {name}\n")
            artifacts[kind] = {"path": str(destination), "sha256": checksum}
            print(destination, flush=True)
        config = release / f"config-{args.arch}"
        shutil.copyfile(output / ".config", config)
        checksums.append(f"{sha256(config)}  {config.name}\n")
        metadata = release / f"build-{args.arch}.json"
        result = dict(provenance, **identity, options_sha256=options_digest(requested),
                      source_date_epoch=epoch,
                      images=artifacts, boot_image="bzImage" if arch == "x86" else "Image")
        metadata.write_text(json.dumps(result, indent=2) + "\n")
        checksums.append(f"{sha256(metadata)}  {metadata.name}\n")
        (release / f"SHA256SUMS-{args.arch}").write_text("".join(checksums))
        if args.result:
            write_result(args.result, result, release, args.arch)


def parse_args(argv=None):
    parser = argparse.ArgumentParser(
        description=__doc__, allow_abbrev=False,
        epilog="Set RUSTC in the environment to select the Rust compiler. "
        "Finished images are kept when they fit the request.")
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--source", type=Path, help="Local Linux source tree")
    source.add_argument("--git-url", help="Git repository URL or local repository")
    source.add_argument("--archive", type=Path, help="Preloaded local source tarball")
    source.add_argument("--url", help="HTTP or HTTPS source tarball")
    source.add_argument("--latest-stable", action="store_true",
                        help="Resolve the current kernel.org stable release")
    source.add_argument("--pinned", action="store_true", help="Use the bundled release pin")
    source.add_argument("--version", help="Exact kernel.org release version")
    parser.add_argument("--ref", help="Explicit Git branch, tag or commit")
    parser.add_argument("--sha256", help="Expected archive SHA256")
    parser.add_argument("--rebuild", action="store_true",
                        help="Build even if the finished images fit, for example with "
                        "another toolchain")
    parser.add_argument("--offline", action="store_true",
                        help="Never resolve releases, fetch Git or download archives")
    parser.add_argument("--cache-dir", type=Path, required=True,
                        help="Writable source and download cache")
    parser.add_argument("--profile-dir", type=Path,
                        help="Suite profile with optional common.config, ARCH.config and "
                        "manifest.json, layered on the Rig base profile")
    parser.add_argument("--build-user", required=True,
                        help="Reproducible kernel build user recorded in the image")
    parser.add_argument("--config", type=Path, action="append",
                        help="Config file or fragment. Repeat in order. "
                        "Later files override earlier values")
    parser.add_argument("--extra-config", type=Path, action="append",
                        help="Fragment applied after the profile or --config. "
                        "Repeat in order")
    parser.add_argument("--base-config", type=Path,
                        help="Base config adapted by Kconfig with reported adjustments. "
                        "Explicit --config values remain strict and override the base")
    parser.add_argument("--output", type=Path,
                        help="Separate build directory, required with custom configs")
    parser.add_argument("--result", type=Path,
                        help="Atomically write produced image paths and build metadata as JSON")
    parser.add_argument("--arch", choices=("x86_64", "aarch64"),
                        default=platform.machine(), help="Target architecture, default: host")
    parser.add_argument("--jobs", type=int,
                        help="Set parallel build jobs, default: inherit Make or use 4")
    parser.add_argument("--cross-compile", default="", help="Cross compiler executable prefix")
    parser.add_argument("--source-date-epoch", type=int,
                        help="Reproducible build timestamp as Unix seconds")
    args = parser.parse_args(argv)
    if args.arch not in ("x86_64", "aarch64"):
        parser.error("specify a supported --arch")
    if args.jobs is not None and args.jobs < 1:
        parser.error("--jobs must be positive")
    if bool(args.git_url) != bool(args.ref):
        parser.error("--git-url and --ref must be supplied together")
    if args.ref and (args.ref.startswith("-") or re.search(r"\s", args.ref)):
        parser.error("--ref must be a branch, tag or commit without whitespace")
    custom = bool(args.source or args.git_url or args.archive or args.url)
    if not args.build_user.strip() or re.search(r"\s", args.build_user):
        parser.error("--build-user must be a nonempty name without whitespace")
    if custom and not (args.config or args.base_config):
        parser.error("custom sources require --config or --base-config")
    if (custom or args.config or args.base_config or args.extra_config) and not args.output:
        parser.error("custom builds require --output")
    if args.version and not re.fullmatch(RELEASE_VERSION, args.version):
        parser.error("--version must be a released kernel version such as 7.2.12")
    if args.url and urllib.parse.urlsplit(args.url).scheme not in ("http", "https"):
        parser.error("--url requires an HTTP or HTTPS URL")
    if args.sha256:
        if not (args.archive or args.url or args.version):
            parser.error("--sha256 requires --archive, --url or --version")
        if not re.fullmatch(r"[0-9a-fA-F]{64}", args.sha256):
            parser.error("--sha256 must contain exactly 64 hexadecimal digits")
        args.sha256 = args.sha256.lower()
    if args.source_date_epoch is not None and args.source_date_epoch < 0:
        parser.error("--source-date-epoch must not be negative")
    return args


def main(argv=None):
    args = parse_args(argv)
    flags = os.environ.get("MAKEFLAGS", "").split()
    short = flags[0] if flags and not flags[0].startswith("-") else ""
    if "n" in short or {"--dry-run", "--just-print", "--recon"} & set(flags):
        return
    try:
        build(args)
    except (OSError, RuntimeError, subprocess.CalledProcessError,
            ValueError, tarfile.TarError) as error:
        raise SystemExit(f"error: {error}") from error


if __name__ == "__main__":
    main()

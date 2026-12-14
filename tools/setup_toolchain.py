#!/usr/bin/env python3
"""Fetch the period compilers and the helpers that run them (`make setup`).

None of these are in the repository. Each is downloaded from the public
release it is published in and checked against a pinned SHA-256:

  tools/sn272/n64_sn272_0001/  SN Systems GCC 2.7.2 build 0001 (cc1n64.exe,
                               Feb 1997), as published by decomp.me
  tools/ido/                   IDO 7.1, statically recompiled for Linux
                               (decompals/ido-static-recomp), for the three
                               IDO-built audio objects
  tools/bin/wibo               decompals/wibo, the minimal Win32 loader that
                               runs cc1n64.exe (Wine works too; see
                               tools/sn272/cc1-sn0001)
  tools/bin/armips             only when no armips is on PATH: built from the
                               pinned source (needs git, cmake, a C++ compiler)

Anything already present and correct is left alone, so this is safe to
re-run. An existing tools/ido/ is kept whatever its hash (a local build or a
patched copy is fine); --force replaces it.

On NixOS the IDO binaries are given the Nix dynamic loader afterwards
(tools/patch_ido.sh, which needs patchelf; shell.nix has it).

Linux x86-64 only: wibo and the IDO release are built for it.
"""
import argparse
import hashlib
import io
import os
import platform
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

SN_URL = "https://github.com/decompme/compilers/releases/download/compilers/n64_sn272_0001.tar.gz"
SN_SHA256 = "17c57ccd5f2305fe5445c576d4cc2c1fea681dd78b29dd3d1f15c5ca0fdf2cea"
SN_DIR = os.path.join(ROOT, "tools", "sn272", "n64_sn272_0001")
# The identity of the compiler itself, the same in every copy of build 0001.
SN_CC1_SHA1 = "b9c5e21a4b7c7d67e136016052e906c22338acef"

IDO_URL = "https://github.com/decompals/ido-static-recomp/releases/download/v1.5/ido-7.1-recomp-linux.tar.gz"
IDO_SHA256 = "fae7b88645e8785c4e8658cebd91e6c046dd108250bc5506cbac9d258186933f"
IDO_DIR = os.path.join(ROOT, "tools", "ido")

WIBO_URL = "https://github.com/decompals/wibo/releases/download/1.2.0/wibo-x86_64"
WIBO_SHA256 = "13f86a2d618f0dbe67179d349625345eabf9b46450295cb4c904e49f6aff85af"
BIN_DIR = os.path.join(ROOT, "tools", "bin")
WIBO = os.path.join(BIN_DIR, "wibo")

ARMIPS_GIT = "https://github.com/Kingcom/armips.git"
# The master of 2026-08-01. The release, v0.11.0 (2019), no longer builds with
# CMake 4 or current GCC; this commit does, and assembles the microcode to the
# same bytes (make verify).
ARMIPS_COMMIT = "62adab4ef30da765f5cf22a451eb08a59c54dc8b"
ARMIPS = os.path.join(BIN_DIR, "armips")


def rel(path):
    return os.path.relpath(path, ROOT)


def file_hash(path, algo):
    h = hashlib.new(algo)
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def download(url, sha256):
    print(f"  downloading {url}")
    with urllib.request.urlopen(url, timeout=120) as r:
        data = r.read()
    got = hashlib.sha256(data).hexdigest()
    if got != sha256:
        sys.exit(f"setup: {url}\n  sha256 {got}\n  expected {sha256}\n"
                 "The release changed or the download is damaged; nothing was written.")
    return data


def extract_flat(data, dest):
    """Every regular file of a .tar.gz into dest, by its base name only, so
    no member can write outside dest."""
    os.makedirs(dest, exist_ok=True)
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:gz") as tar:
        for m in tar.getmembers():
            if not m.isfile():
                continue
            out = os.path.join(dest, os.path.basename(m.name))
            with tar.extractfile(m) as src, open(out, "wb") as dst:
                shutil.copyfileobj(src, dst)
            os.chmod(out, 0o755 if m.mode & 0o111 else 0o644)


def setup_sn(force):
    cc1 = os.path.join(SN_DIR, "cc1n64.exe")
    if not force and os.path.isfile(cc1) and file_hash(cc1, "sha1") == SN_CC1_SHA1:
        print(f"ok   {rel(SN_DIR)} (SN 2.7.2 build 0001)")
        return
    print(f"get  {rel(SN_DIR)} (SN 2.7.2 build 0001)")
    extract_flat(download(SN_URL, SN_SHA256), SN_DIR)
    if file_hash(cc1, "sha1") != SN_CC1_SHA1:
        sys.exit(f"setup: {rel(cc1)} is not build 0001 (sha1 {file_hash(cc1, 'sha1')})")


def setup_ido(force):
    if not force and os.path.isfile(os.path.join(IDO_DIR, "cc")):
        print(f"ok   {rel(IDO_DIR)} (IDO 7.1, kept as found)")
        return
    print(f"get  {rel(IDO_DIR)} (IDO 7.1 static recomp)")
    if force and os.path.isdir(IDO_DIR):
        shutil.rmtree(IDO_DIR)
    extract_flat(download(IDO_URL, IDO_SHA256), IDO_DIR)
    if os.path.exists("/etc/NIXOS"):
        print("  NixOS: pointing the IDO binaries at the Nix loader (tools/patch_ido.sh)")
        subprocess.run(["bash", os.path.join("tools", "patch_ido.sh")], cwd=ROOT, check=True)


def setup_wibo(force):
    if not force and os.path.isfile(WIBO) and file_hash(WIBO, "sha256") == WIBO_SHA256:
        print(f"ok   {rel(WIBO)}")
        return
    print(f"get  {rel(WIBO)}")
    data = download(WIBO_URL, WIBO_SHA256)
    os.makedirs(BIN_DIR, exist_ok=True)
    with open(WIBO, "wb") as f:
        f.write(data)
    os.chmod(WIBO, 0o755)


def setup_armips():
    found = shutil.which("armips")
    if found:
        print(f"ok   armips ({found})")
        return True
    if os.path.isfile(ARMIPS):
        print(f"ok   {rel(ARMIPS)}")
        return True
    missing = [t for t in ("git", "cmake", "c++") if not shutil.which(t)]
    if missing:
        print(f"MISSING armips: install it, or install {', '.join(missing)} and re-run "
              "to build it from source")
        return False
    print(f"build {rel(ARMIPS)} (armips {ARMIPS_COMMIT[:10]} from source)")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "armips")
        build = os.path.join(src, "build")
        git = ["git", "-C", src]
        steps = [
            ["git", "init", "--quiet", src],
            git + ["fetch", "--quiet", "--depth", "1", ARMIPS_GIT, ARMIPS_COMMIT],
            git + ["checkout", "--quiet", "FETCH_HEAD"],
            git + ["submodule", "--quiet", "update", "--init", "--depth", "1", "--recursive"],
            ["cmake", "-S", src, "-B", build, "-DCMAKE_BUILD_TYPE=Release"],
            ["cmake", "--build", build, "--parallel", str(os.cpu_count() or 1)],
        ]
        for cmd in steps:
            r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            if r.returncode != 0:
                print("\n".join(r.stdout.splitlines()[-40:]))
                sys.exit(f"setup: building armips failed at: {' '.join(cmd)}")
        os.makedirs(BIN_DIR, exist_ok=True)
        shutil.copy2(os.path.join(build, "armips"), ARMIPS)
    return True


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--force", action="store_true",
                    help="download again even what is already present (tools/ido/ included)")
    args = ap.parse_args()

    if sys.platform != "linux" or platform.machine() not in ("x86_64", "AMD64"):
        sys.exit(f"setup: Linux x86-64 only (this is {sys.platform} {platform.machine()}); "
                 "the wibo and IDO releases are built for it. On Windows use WSL2, "
                 "elsewhere the container in Dockerfile (README.md, \"Building\")")

    setup_sn(args.force)
    setup_ido(args.force)
    setup_wibo(args.force)
    ok = setup_armips()
    if not ok:
        sys.exit(1)
    print("toolchain ready")


if __name__ == "__main__":
    main()

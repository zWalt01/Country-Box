#!/usr/bin/env python3
# Country-Box: downloads what the Windows release is built from and carries, each pinned by SHA-256 (a changed or
# swapped file stops the build): llvm-mingw (the compiler the game is built with on the player's PC), SDL 3's
# mingw development package, ninja, and the MSYS2 UCRT64 packages (headers and libraries of opus, libvpx, zlib,
# OpenH264 and Vulkan). Nothing here is committed to the repository.
#
#   python launcher/fetch_windows_toolchain.py [--out DIR]
#       ->  DIR/llvm-mingw, DIR/SDL3, DIR/ninja/ninja.exe, DIR/msys2/ucrt64
#
# The MSYS2 packages are .tar.zst: before Python 3.14 this needs the `zstandard` module (pip install zstandard).
#
# To move to a newer version: change the URL and the hash here, nothing else (docs/RELEASING.md).
import argparse
import hashlib
import shutil
import sys
import tarfile
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

PINS = {
    'llvm-mingw': (
        'https://github.com/mstorsjo/llvm-mingw/releases/download/20261020/llvm-mingw-20261020-ucrt-x86_64.zip',
        'fd5462b7f5d93b2ff981fcd3f9c7e427e47f3203c64ea91c27bcc444eebd74cd'),
    'SDL3': (
        'https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-devel-3.4.18-mingw.tar.gz',
        '049b9dd711e3fb3f8d84feb998dfec54a75e17cf539c4a80ff4d058d839771cf'),
    'ninja': (
        'https://github.com/ninja-build/ninja/releases/download/v1.13.2/ninja-win.zip',
        '07fc8261b42b20e71d1720b39068c2e14ffcee6396b76fb7a795fb460b78dc65'),
}

# MSYS2 is a rolling distribution, so each package is named by its full version. packages.msys2.org shows the file
# name and SHA-256 of the current one. OpenH264's headers must stay on the version of the Cisco DLL that
# core/tools/openh264.py downloads.
MSYS2_URL = 'https://repo.msys2.org/mingw/ucrt64/mingw-w64-ucrt-x86_64-{}-any.pkg.tar.zst'
MSYS2_PINS = {
    'opus-1.6.1-2': 'bb114bcf26225f50f874497ebfd6b8224fff2a20bda3f8ee45cd07ce5f02657b',
    'libvpx-1.17.0-1': '8ff6919dbb88ea26ce28d22fd81d6f0d6e200cf56a4dd81ffc2d33124fe98024',
    'zlib-1.4-2': '172541cf5e2391a402f092104988699b0163129d22be1d6b4b201bfb84af6fcf',
    'openh264-2.7.0-1': 'e73f2c6dc5afdb69d98da8ca89d494f606e5f5b01768071132dab8f02950cfae',
    'vulkan-headers-1~1.4.363.0-1': 'be602b2657cace531316e78b1eda4087e8f7f84ebb877f08fba198a2db06406a',
    'vulkan-loader-1~1.4.363.0-1': '065076fe13d39ab97eea4740596426d5ae741b5044e48e1c9495d04835c92dbe',
}


def download(url: str, dest: Path, sha256: str) -> None:
    h = hashlib.sha256()
    with urllib.request.urlopen(url) as r, open(dest, 'wb') as f:
        while chunk := r.read(1 << 20):
            h.update(chunk)
            f.write(chunk)
    if h.hexdigest() != sha256:
        dest.unlink()
        sys.exit(f'{url}\n  sha256 {h.hexdigest()}\n  expected {sha256}')


def extract(archive: Path, into: Path) -> Path:
    """Extracts into `into` and returns the single top-level folder the archive holds (or `into`)."""
    if into.exists():
        shutil.rmtree(into)
    into.mkdir(parents=True)
    if archive.suffix == '.zip':
        with zipfile.ZipFile(archive) as z:
            z.extractall(into)
    else:
        with tarfile.open(archive) as t:
            t.extractall(into, filter='data')
    tops = list(into.iterdir())
    return tops[0] if len(tops) == 1 and tops[0].is_dir() else into


def fetch(url: str, dl: Path, sha256: str) -> Path:
    """The pinned file in `dl`, downloaded unless a good copy is already there."""
    archive = dl / url.rsplit('/', 1)[1]
    if not archive.is_file() or hashlib.sha256(archive.read_bytes()).hexdigest() != sha256:
        print(f'downloading {archive.name}')
        download(url, archive, sha256)
    return archive


def open_zstd(archive: Path):
    try:
        from compression import zstd   # Python 3.14+
        return zstd.open(archive, 'rb')
    except ImportError:
        pass
    try:
        import zstandard
    except ImportError:
        sys.exit('fetch_windows_toolchain: the MSYS2 packages need the zstandard module (pip install zstandard)')
    return zstandard.ZstdDecompressor().stream_reader(open(archive, 'rb'), closefd=True)


def main() -> None:
    ap = argparse.ArgumentParser(description='Download the pinned toolchain and libraries the Windows release is made from.')
    ap.add_argument('--out', type=Path, default=ROOT / 'build' / 'windows-toolchain')
    a = ap.parse_args()
    out = a.out.resolve()
    dl = out / 'downloads'
    dl.mkdir(parents=True, exist_ok=True)
    for name, (url, sha) in PINS.items():
        archive = fetch(url, dl, sha)
        top = extract(archive, out / ('_' + name))
        final = out / name
        if final.exists():
            shutil.rmtree(final)
        if name == 'ninja':
            final.mkdir()
            shutil.copy2(top / 'ninja.exe', final / 'ninja.exe')
        else:
            shutil.move(str(top), str(final))
        shutil.rmtree(out / ('_' + name), ignore_errors=True)
        print(f'{name}: {final}')

    # all the packages unpack into one tree (their files are under ucrt64/), as pacman would lay them out
    msys2 = out / 'msys2'
    if msys2.exists():
        shutil.rmtree(msys2)
    for name, sha in MSYS2_PINS.items():
        archive = fetch(MSYS2_URL.format(name), dl, sha)
        with open_zstd(archive) as z, tarfile.open(fileobj=z, mode='r|') as t:
            t.extractall(msys2, filter='data')
    print(f'msys2: {msys2 / "ucrt64"}')


if __name__ == '__main__':
    main()

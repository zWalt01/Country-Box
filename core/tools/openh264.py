#!/usr/bin/env python3
# Country-Box (Windows): gets Cisco's OpenH264 binary onto the player's PC during Prepare. No release carries it:
# Cisco's patent licence asks for a separate download to the end user's device (openh264-BINARY_LICENSE.txt).
#
#   python openh264.py DIR     ->  DIR/openh264.dll (checked by SHA-256) and DIR/BINARY_LICENSE.txt
#
# A good DIR/openh264.dll is kept. A file the player downloaded by hand into DIR is used instead of the network.
# Cisco publishes the binary at that one address only (its GitHub releases carry none), and its licence does not allow
# a mirror, so the fallbacks are a second HTTPS client and the player's own download.
import bz2
import hashlib
import os
import shutil
import subprocess
import sys
import urllib.request
from pathlib import Path

NAME = 'openh264-2.7.0-win64.dll'
URLS = [f'https://ciscobinary.openh264.org/{NAME}.bz2']   # https only; the hash below is checked on top of it
SHA256 = '0ef5e7f3b38753b15c13afa0418d4d7805fa228e6adfd3e425bbf758cff1c288'   # of the decompressed DLL
# Windows' own curl.exe (Windows 10 and later), not one found on PATH or in the current folder. It checks certificates
# with Windows, which Python does not always manage: "CERTIFICATE_VERIFY_FAILED: unable to get local issuer
# certificate" is Python not finding a certificate Windows would fetch by itself.
CURL = Path(os.environ.get('SystemRoot', r'C:\Windows')) / 'System32' / 'curl.exe'


def good(data: bytes) -> bool:
    return hashlib.sha256(data).hexdigest() == SHA256


def unpack(data: bytes) -> bytes:
    return bz2.decompress(data) if data[:3] == b'BZh' else data


def download(url: str, folder: Path) -> bytes:
    """The file at url: with Python, and when that fails with curl.exe. Raises RuntimeError with the reasons."""
    try:
        with urllib.request.urlopen(url, timeout=30) as r:
            return r.read()
    except Exception as e:   # no network, DNS, TLS, HTTP or a truncated file
        first = str(e)
    if not CURL.is_file():
        raise RuntimeError(first)
    print('openh264: the download failed, trying curl.exe', flush=True)
    tmp = folder / 'openh264.download'
    try:
        subprocess.run([str(CURL), '--fail', '--silent', '--show-error', '--location', '--max-time', '120',
                        '--proto', '=https', '--proto-redir', '=https',   # https only, redirects included
                        '--ssl-no-revoke',   # Windows' certificate revocation lookup is blocked on some networks
                        '--output', str(tmp), url],
                       check=True, capture_output=True, text=True, timeout=150,
                       creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
        return tmp.read_bytes()
    except subprocess.CalledProcessError as e:
        second = (e.stderr or '').strip() or f'exit code {e.returncode}'
    except (OSError, subprocess.TimeoutExpired) as e:
        second = str(e)
    finally:
        tmp.unlink(missing_ok=True)
    raise RuntimeError(f'{first} (curl.exe: {second})')


def find(folder: Path):
    """The DLL's bytes from the folder or from Cisco, and where they came from."""
    for name in ('openh264.dll', NAME, NAME + '.bz2'):
        p = folder / name
        if p.is_file():
            try:
                data = unpack(p.read_bytes())
            except (OSError, ValueError):
                data = b''
            if good(data):
                return data, p.name
            print(f'openh264: {p.name} is damaged or is not {NAME}; ignored', flush=True)
    error = ''
    for url in URLS:
        print(f'downloading {url} (OpenH264 Video Codec provided by Cisco Systems, Inc.)', flush=True)
        try:
            data = unpack(download(url, folder))
        except Exception as e:   # a failed download or a truncated file: both end the same way
            error = str(e)
            continue
        if good(data):
            return data, url
        error = 'the downloaded file failed the SHA-256 check'
    sys.exit(f'openh264: {error}')


def main() -> None:
    folder = Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(Path(__file__).with_name('openh264-BINARY_LICENSE.txt'), folder / 'BINARY_LICENSE.txt')
    data, source = find(folder)
    if source != 'openh264.dll':
        tmp = folder / 'openh264.dll.tmp'
        tmp.write_bytes(data)
        os.replace(tmp, folder / 'openh264.dll')
    print(f'openh264: ready (from {source})', flush=True)


if __name__ == '__main__':
    main()

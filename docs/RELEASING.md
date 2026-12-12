# Making a release

Releases are built and published by GitHub Actions; nothing is built on a maintainer's machine.

1. Bump `VERSION` and add a `## <version> — <date>` section to `CHANGELOG.md` (its text becomes the release notes).
2. Merge to the default branch.
3. **Actions → Release → Run workflow.** Tick *draft* to look at the release before it goes public.

The workflow checks the version first (format, changelog section, tag not taken) and stops within seconds if
something is wrong. Then it builds Linux and Windows in parallel and publishes tag `v<version>` with:

| Asset | What it is |
| --- | --- |
| `Country-Box-linux-x86_64.AppImage` | the Linux package (built in Ubuntu 22.04, runs on glibc 2.35 and newer) |
| `Country-Box-linux-x86_64.tar.gz` | the same tree, for those who don't use AppImages; the launcher's updater uses it |
| `Country-Box-<version>-Windows-x86_64.zip` | the Windows package: extract it anywhere and run `country-box-launcher.exe`. Nothing to install: the compiler (llvm-mingw), Python and the libraries that build the games are inside |
| `SHA256SUMS` | what the launcher's updater verifies its download against |

The Linux names carry no version on purpose: the updater of installed copies and `recomplauncher.json` look for exactly
`Country-Box-linux-x86_64.AppImage` / `.tar.gz`. Don't rename them.

The shader translator (the slow part of a build) is cached and rebuilt only when its sources change, so most releases
take a few minutes.

Before the Windows package is uploaded, `launcher/check_windows_package.py` unpacks the zip and checks it the way a
player's PC would: every DLL each program needs is in the package or in Windows, the compiler, linker, ninja and Python
run, and a small program is built and linked with the game's own link line. A package that would not start or could not
build a game fails the release instead of being published.

The Windows package never carries OpenH264: Cisco's patent licence asks that its binary be downloaded separately to
the player's PC, which Prepare does (`core/tools/openh264.py`, where the version and SHA-256 are pinned).

What the Windows package is made from is pinned by version and SHA-256 in `launcher/fetch_windows_toolchain.py`:
llvm-mingw, SDL 3, ninja, and the MSYS2 packages for opus, libvpx, zlib, OpenH264 and Vulkan. To update one, change its
version (or URL) and hash there. For the MSYS2 packages, https://packages.msys2.org shows both. Keep the OpenH264
package on the version of the Cisco DLL in `core/tools/openh264.py`, and the two Vulkan packages on the same version.

If a version's release is wrong, delete the release and its tag, then run the workflow again.

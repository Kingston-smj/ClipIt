# Debian test package

## What this package supports

ClipIt is a Linux desktop app. The `.deb` installs the binary, launcher,
desktop entry, GNOME autostart entry, icon, and Shell extension. It uses the
system's shared Qt libraries instead of shipping another Qt runtime. The
launcher sets `QT_QPA_PLATFORM=wayland` only in a Wayland session and then
replaces itself with ClipIt, so it adds no resident process.

The GNOME extension currently declares **GNOME Shell 50** only. On GNOME 50
Wayland it is needed for complete background history and one-click paste.
Other GNOME versions are not yet validated, even when the `.deb` itself
installs. Other desktops use ClipIt's Qt clipboard watcher and need their
own testing, especially on Wayland.

A `.deb` built on one distribution does not automatically run on all Debian or
Ubuntu releases. Check `Depends` with `dpkg-deb --field FILE.deb Depends`.
The local Ubuntu 26.04 build requires Qt 6.10 and should not be used as the
general tester download. The manual GitHub Actions workflow builds on Ubuntu
24.04 for amd64 and arm64, which provides an older library baseline;
compatibility with each tester system must still be checked and reported.

The Debian package is named `clipit-qt`, with `/usr/bin/clipit-qt` and
`clipit-qt-launch`, and `clipit-qt-setup`, because Ubuntu already ships a different package named
`clipit`. This avoids replacing that package or its files. The window still
appears as ClipIt.

## Build a package

On a Debian-based build machine, install CMake, the `g++` C++20 compiler,
Qt 6 development packages, and `dpkg-dev`:

```bash
sudo apt update
sudo apt install cmake g++ qt6-base-dev qt6-wayland dpkg-dev
```

Then build, test, and package ClipIt:

```bash
cmake -S . -B build/deb -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build/deb -j2
QT_QPA_PLATFORM=offscreen ctest --test-dir build/deb --output-on-failure
umask 022
cpack --config build/deb/CPackConfig.cmake -G DEB -B build/deb/artifacts
dpkg-deb --field build/deb/artifacts/*.deb
dpkg-deb --contents build/deb/artifacts/*.deb
cd build/deb/artifacts
sha256sum ./*.deb > SHA256SUMS
```

`-j2` keeps build-time memory use modest. The package does not bundle a Qt
runtime. `dpkg-shlibdeps` detects linked-library dependencies, and the
package explicitly depends on `qt6-wayland` because Qt loads that plugin
dynamically.

For the wider test build, push these packaging files to GitHub, open **Actions
→ Build Debian test package → Run workflow**, then download the run's
`clipit-qt-deb-ubuntu-24.04-amd64` or
`clipit-qt-deb-ubuntu-24.04-arm64` artifact. GitHub wraps workflow artifacts in
a ZIP; extract the `.deb` and `SHA256SUMS` before uploading them to a GitHub
Release. Inspect the workflow log's `Depends` and SHA-256 output first. The
workflow only creates an artifact; it never publishes a release.

## Publish for testers

In the repository's **Releases** section, create a draft release/tag for the
exact commit used to build the package. Attach the `.deb` and its SHA-256
checksum, mark the release as a pre-release, and include the tester steps
below. GitHub's **Packages** section is not a Debian package repository.

## Tester steps

1. Download the `.deb` for your architecture, extract it alongside
   `SHA256SUMS`, and install it with APT, which resolves its declared
   dependencies:

   ```bash
   sudo apt install ./clipit-qt_0.1.0_$(dpkg --print-architecture).deb
   ```

2. In that same directory, run the one-time setup command as your normal user:

   ```bash
   clipit-qt-setup
   ```

   It prints system details, checks the package against `SHA256SUMS` when
   available, starts ClipIt, and on GNOME assigns **Super+V** if no existing
   binding claims it. On GNOME Shell 50 Wayland it also enables the included
   extension once the Shell has discovered it. If setup asks you to log out and
   back in, do so and run `clipit-qt-setup` again. GNOME starts ClipIt at login.
   On other desktops, follow its prompt to bind **Super+V** to
   `clipit-qt-launch --trigger` and configure startup if needed.

3. Copy text and an image, press Super+V, and select an entry. On GNOME 50
   Wayland, check that selecting an entry pastes into the previously focused
   application. Pin an item, restart ClipIt, and check that the pin remains.

If a previous development copy is running, close it before testing the
installed package; two ClipIt processes can compete for the same socket and
GNOME D-Bus name. The app log is at `~/.local/state/clipit/clipit.log` (or
`$XDG_STATE_HOME/clipit/clipit.log` when that variable is set). Report the
system details, package filename, steps to reproduce, and relevant log lines.

To remove the package, run `sudo apt remove clipit-qt`. Explicitly pinned data
under `~/.local/share/clipit/pinned` remains in the user's account.

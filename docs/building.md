# Building and running alternum

This guide takes you from a fresh download to a running viewer. Follow the section for your system.

| System | Status |
|---|---|
| Windows 10/11 (MSYS2 CLANG64) | tested |
| Linux | not tested yet |
| macOS | not tested yet |

## Windows

### 1. Install MSYS2

alternum uses [MSYS2](https://www.msys2.org/) for its compiler and Qt. You don't need Visual Studio.

1. Download the installer from [msys2.org](https://www.msys2.org/) and install MSYS2 to the default folder, `C:\msys64`.
2. From the Start menu, open **MSYS2 CLANG64**. Run every `pacman` command below in this shell.

### 2. Install the compiler, Qt and the build tools

`pacman` is MSYS2's package manager. `-S` installs packages, and `--needed` skips any that are already installed.

```bash
pacman -S --needed mingw-w64-clang-x86_64-clang mingw-w64-clang-x86_64-cmake mingw-w64-clang-x86_64-ninja mingw-w64-clang-x86_64-qt6-base mingw-w64-clang-x86_64-qt6-svg mingw-w64-clang-x86_64-qt6-imageformats
```

`qt6-imageformats` adds WebP, TIFF and other formats; without it the viewer opens only PNG, JPEG, GIF, BMP and a few more.

Answer `Y` when pacman asks `Proceed with installation?`.

Optional extras:

```bash
# Qt Creator, to build, run and debug from an IDE
pacman -S --needed mingw-w64-clang-x86_64-qt-creator
```

You also need [Python](https://www.python.org/downloads/) 3.9 or newer on Windows to use `scripts/tasks.py`. To check, run `python --version` in PowerShell.

### 3. Get the code

Either clone it with [Git](https://git-scm.com/downloads):

```powershell
git clone https://github.com/kutaycoskuner/alternum.git
cd alternum
```

or download the ZIP from the GitHub page (**Code > Download ZIP**), unpack it and open PowerShell in that folder.

### 4. Create your build settings

This copies the settings template. Git ignores the copy, so you can change it freely:

```powershell
Copy-Item CMakeUserPresets.json.example CMakeUserPresets.json
```

If MSYS2 is not installed in `C:\msys64`, open `CMakeUserPresets.json` and set `MSYS2_ENV` to your `clang64` folder, using `/` in the path.

### 5. Build and test

Run these in PowerShell, in the `alternum` folder.

This configures the project, builds it and runs the tests:

```powershell
python scripts/tasks.py --test
```

It should end with `100% tests passed, 0 tests failed`.

### 6. Run

This builds the viewer if needed and starts it:

```powershell
python scripts/tasks.py --run
```

The window opens, and PowerShell waits until you close it. For the release build, add `--preset dev-release` to both commands.

### Make a standalone version

The exe in `build/` only starts where it finds the MSYS2 DLLs. This makes a copy that runs anywhere, for example from Explorer or as your default image viewer. It needs Qt's deployment tool, from the `qt6-tools` package:

```bash
pacman -S --needed mingw-w64-clang-x86_64-qt6-tools
```

Then, in PowerShell in the `alternum` folder:

```powershell
python scripts/tasks.py --deploy
```

It builds the release version, then fills `dist/alternum-<version>-win-x64-portable/` with the exe, Qt's DLLs and plugins, and the other DLLs from MSYS2, and zips that folder. It lists every DLL it copies and ends with an `=== DEPLOYED ===` block naming the folder and the zip. Each run replaces the folder.

To use it as your default viewer, copy the folder somewhere it can stay, such as `%LOCALAPPDATA%\Programs\alternum`, so a rebuild doesn't replace it. Then, in Windows **Settings > Apps > Default apps**, search for each file type (`.jpg`, `.png`, `.gif`, ...) and choose `alternum.exe` with **Choose an app on your PC**. The installer below does this setup for you.

### Make an installer

The installer is a single `alternum-<version>-win-x64-setup.exe` that people can download and run, like any other Windows program.

- **Inno Setup**: a free tool that turns a folder into a setup program, from one script (`packaging/windows/alternum.iss`).
    - why: the zip from `--deploy` has to be unpacked by hand, and Windows doesn't know about it. A setup installs it properly and can be uninstalled.

| | Zip (`--deploy`) | Setup (`--installer`) |
|---|---|---|
| Installs to | wherever you unpack it | `%LOCALAPPDATA%\Programs\Alternum` (no admin); "all users" goes to Program Files |
| Start menu, desktop shortcut | no | yes; desktop optional |
| "Open with" and Settings > Default apps | only after choosing the exe by hand | listed for .jpg, .jpeg, .png, .gif, .webp, .bmp, .tif, .tiff, .svg, .ico |
| Uninstall | delete the folder | Settings > Apps, removes files and registry entries |

The setup never makes Alternum the default viewer by itself; Windows leaves that choice to the user. The setup isn't signed, so Windows SmartScreen shows "Windows protected your PC" until you click **More info > Run anyway**.

1. **Install Inno Setup (once)**, in PowerShell:
   ```powershell
   winget install JRSoftware.InnoSetup
   ```
   `winget` is Windows' own package manager. It ends with `Successfully installed`.

2. **Make the installer**, in PowerShell in the `alternum` folder:
   ```powershell
   python scripts/tasks.py --installer
   ```
   It runs `--deploy` first (folder and zip as above), then Inno Setup. It ends with an `=== INSTALLER ===` block naming `dist\alternum-<version>-win-x64-setup.exe`. If Inno Setup isn't found, it stops before building and names the install command.

To change which file types it registers, edit the `Exts` list in `packaging/windows/alternum.iss`.

### Qt Creator (optional)

This uses the Qt Creator from step 2's optional packages. Qt Creator doesn't need `CMakeUserPresets.json`.

1. **Start Qt Creator** in the **MSYS2 CLANG64** shell, so it finds Clang and Qt:
   ```bash
   cd /c/path/to/alternum      # C:\ is written /c/ in MSYS2
   qtcreator &
   ```
   The first start can take a while. Start it only once.

2. **Set up the kit (once).** A kit is Qt Creator's combination of compiler, debugger and Qt version. Qt Creator detects many MSYS2 kits, but most of them show a red icon and can't be used. Fix the working one:
   1. Open **Edit > Preferences > Kits**.
   2. Select **Clang 22 (MSYS2 CLANG64)** under **Manual**. The version number follows your Clang version.
   3. Set **Qt version** to **Qt 6.x.x (shared) MinGW-w64 CLANG64 (MSYS2)**.
   4. Click **Change...** next to **CMake Configuration**, add this line at the end and click **OK**:
      ```
      -DCMAKE_PREFIX_PATH:PATH=%{Qt:QT_INSTALL_PREFIX}
      ```
   5. Click **Apply**. The kit should show no red or yellow icon.

3. **Open the project.** Choose **File > Open File or Project**, select `CMakeLists.txt`, tick the **Clang 22 (MSYS2 CLANG64)** kit and click **Configure Project**. Skip the `alternum: ...` preset entries, because Qt Creator marks them as broken.

4. **Build and run.** Press `Ctrl+R`. The viewer window opens.

5. **Run the tests.** Choose **Tools > Tests > Run All Tests**.

If you changed the kit after opening the project, open **Projects > Build**, then the **Initial Configuration** tab, and click **Re-configure with Initial Parameters**.

## Linux (not tested yet)

The viewer needs Qt 6.5 or newer. Ubuntu 24.04 ships Qt 6.4, so use Ubuntu 25.04 or newer, or a current Fedora.

1. Install the compiler, Qt and the build tools.

   Ubuntu / Debian:
   ```bash
   sudo apt install g++ cmake ninja-build qt6-base-dev qt6-svg-dev qt6-image-formats-plugins python3
   ```
   Fedora:
   ```bash
   sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtsvg-devel qt6-qtimageformats python3
   ```

2. Get the code:
   ```bash
   git clone https://github.com/kutaycoskuner/alternum.git
   cd alternum
   ```

3. Build, test and run. On Linux, CMake finds Qt by itself, so use the `debug` preset and skip `CMakeUserPresets.json`:
   ```bash
   python3 scripts/tasks.py --test --preset debug
   python3 scripts/tasks.py --run --preset debug
   ```

### Linux AppImage

- **AppImage**: one file that holds the app and its Qt libraries; it runs on most distributions without installing anything.
    - why: distributions ship different Qt versions (Ubuntu 24.04 has 6.4, too old), so a package that brings its own Qt runs everywhere.
- **linuxdeploy** with its Qt plugin: copies the app, Qt and the libraries they need into an AppImage.

The [release workflow](#packages-for-all-systems-release-workflow) builds it on Ubuntu 22.04, so it also runs on older distributions. To build it yourself:

```bash
# 1. Get linuxdeploy and its Qt plugin (once), into a folder on PATH
mkdir -p ~/.local/bin && cd ~/.local/bin
curl -fsSLO https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
curl -fsSLO https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage
chmod +x linuxdeploy*.AppImage
cd -

# 2. Build the AppImage (in the alternum folder)
python3 scripts/tasks.py --installer --preset release
```

It ends with `=== DEPLOYED ===` and `dist/alternum-<version>-linux-x64.AppImage`. Start it with `chmod +x` and `./alternum-...AppImage`. Without FUSE on your system, set `APPIMAGE_EXTRACT_AND_RUN=1` first.

## macOS (not tested yet)

1. Install the [Xcode command line tools](https://developer.apple.com/xcode/resources/) with `xcode-select --install`, and [Homebrew](https://brew.sh/).
2. Install Qt and the build tools:
   ```bash
   brew install qt cmake ninja python
   ```
3. Get the code:
   ```bash
   git clone https://github.com/kutaycoskuner/alternum.git
   cd alternum
   ```
4. Build, test and run:
   ```bash
   python3 scripts/tasks.py --test --preset debug
   python3 scripts/tasks.py --run --preset debug
   ```

### macOS dmg

- **`.dmg`**: a disk image; opening it shows Alternum next to an Applications folder to drag it onto, the usual way to install a Mac app.
- **macdeployqt**: comes with Qt; copies Qt's frameworks and plugins into `Alternum.app`, so it runs without Homebrew.
- **Ad-hoc signature** (`codesign --sign -`): free and needs no Apple account; Apple Silicon Macs refuse to start code without any signature.
    - why not a real one: it needs an Apple Developer account ($99 a year) plus Apple's notarization. Without it, macOS asks once before the first start (see below).

```bash
python3 scripts/tasks.py --installer --preset release
```

It ends with `=== INSTALLER ===` and `dist/alternum-<version>-macos-universal.dmg`; `--deploy` alone gives `dist/alternum-<version>-macos-universal/Alternum.app` and a zip of it. The bundle icon is made from `resources/icons/app.png` during the build, with the Mac's `sips` and `iconutil`; Finder lists Alternum in **Open With** for the image types in `packaging/macos/Info.plist.in`.

#### Opening it on a Mac (for testers)

1. Open the `.dmg` and drag **Alternum** onto **Applications**.
2. Start Alternum from Applications. macOS says it can't check the app for malicious software; click **Done** (or **OK**).
3. Open **System Settings > Privacy & Security**, scroll down to the message about Alternum and click **Open Anyway**, then confirm with your password.
4. From then on, it starts normally. To open images with it: right-click an image in Finder > **Open With > Alternum**.

## Packages for all systems (release workflow)

`.github/workflows/release.yml` builds the Windows setup and zip, the macOS dmg and the Linux AppImage on GitHub's machines, one per system, because a package can only be built on its own system.

- **To test a build:** on GitHub, open **Actions > release > Run workflow**. When the run is green, its page lists the files under **Artifacts** (`alternum-windows`, `alternum-macos`, `alternum-linux`); each downloads as a zip holding the package.
- **To publish a version:** push a tag that starts with `v` and matches the version in `CMakeLists.txt`:
  ```bash
  git tag v0.17.0
  git push origin v0.17.0
  ```
  The same three jobs run, then a GitHub Release with all files is created for the tag. Help > About > Check for updates finds it there.
    - a first job stops the run when the tag doesn't match `VERSION` (e.g. `v0.18.2` on an older commit that still says 0.16.1), so no release gets files with the wrong version; tag the merged `main` after `git pull`
    - if the release already exists (made by hand on GitHub, or by an earlier run of the tag), the run replaces its files and keeps its title and notes; files with other names stay, so delete wrong ones on the release page

The repository is private, so only people with access can download artifacts and releases; to let someone test, download the file and send it yourself. macOS machines use the free Actions minutes ten times as fast, so a full run costs about 100 minutes of the monthly allowance.

## Version and release

Every place that shows or carries the version. `hand` places change on every version bump; `derived` places read `VERSION` from `CMakeLists.txt` during the build and only need checking (see the `version-bump` skill).

| Place | What is there | Set by |
|---|---|---|
| `CMakeLists.txt` | `project(... VERSION x.y.z)`: the main source | hand |
| `CMakeLists.txt` | `ALTERNUM_UPDATED`: the date shown as "last update" in About | hand, with every bump |
| `README.md` | the `Version-x.y.z` badge | hand |
| `_documentation/log.md` | the entry `[x.y.z]` (local notes, not in git) | hand |
| git tag | `vx.y.z` on the commit that holds the version; `release.yml` stops when they differ | hand |
| Help > About, `alternum --version` | `ALTERNUM_VERSION`, passed by `src/CMakeLists.txt` | derived |
| `alternum.exe` file properties | VERSIONINFO in `src/alternum.rc.in` | derived |
| macOS bundle | `Info.plist` from `packaging/macos/Info.plist.in` | derived |
| package and setup names, Windows setup version | `scripts/tasks.py` reads the build's `CMakeCache.txt`; passes it to `alternum.iss` | derived |

To check a bump, search for the old version; nothing outside the log should be left:

```powershell
git grep -n "0.18.2"
```

## Troubleshooting

### `Could not find a package configuration file provided by "Qt6"`
CMake can't find Qt.

- **Windows:** check that `MSYS2_ENV` in `CMakeUserPresets.json` points to your `clang64` folder, and that `qt6-base` and `qt6-svg` are installed.
- **Linux and macOS:** tell CMake where Qt is, then build again. On macOS:
  ```bash
  export CMAKE_PREFIX_PATH="$(brew --prefix qt)"
  ```
  On Linux, set it to the folder that contains `lib/cmake/Qt6`.

After changing these settings, delete the `build` folder so CMake starts fresh.

### `error: no preset 'dev-debug'`
`CMakeUserPresets.json` is missing. On Windows, do step 4. On Linux and macOS, add `--preset debug` instead.

### `alternum.exe` doesn't start when double-clicked (Windows)
The program needs Qt and runtime DLLs from MSYS2. Start it with `python scripts/tasks.py --run`, or from the MSYS2 CLANG64 shell. To get a copy that starts anywhere, see [Make a standalone version](#make-a-standalone-version) or [Make an installer](#make-an-installer).

### More output from the tests
```powershell
ctest --preset dev-debug --verbose
```
On Linux and macOS, use `--preset debug`.

## Changes
- 2026-12-16 — Version and release: every place that shows the version, set by hand or derived from `CMakeLists.txt`
- 2026-12-16 — release workflow: checks that the tag matches `VERSION`, and updates the files of a release that already exists instead of failing
- 2026-12-16 — package names end in a short platform tag: `win-x64` (setup, `-portable.zip`), `macos-universal`, `linux-x64`
- 2026-12-16 — Linux AppImage and macOS dmg (`--installer` on each system), steps for opening the unsigned Mac app, and the release workflow that builds all packages
- 2026-12-16 — Windows installer (`--installer`, Inno Setup); troubleshooting points to the standalone version and installer instead of "doesn't exist yet"
- 2026-12-15 — `qt6-imageformats` moved from the optional extras into the install commands, so WebP files open
- 2026-12-15 — standalone version (`--deploy`) and how to make it the default image viewer
- 2026-12-15 — `qt6-svg` added to the install commands, because the icons need it
- 2026-12-15 — Qt Creator steps rewritten after testing: the Clang 22 kit with Qt 6.11.2 and `CMAKE_PREFIX_PATH`, instead of the presets that Qt Creator marks as broken
- 2026-12-15 — first version: Windows (MSYS2 CLANG64, tested), Linux and macOS (not tested), troubleshooting

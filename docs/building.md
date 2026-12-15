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

It builds the release version, then fills `dist/alternum-<version>-windows-x64/` with the exe, Qt's DLLs and plugins, and the other DLLs from MSYS2, and zips that folder. It lists every DLL it copies and ends with an `=== DEPLOYED ===` block naming the folder and the zip. Each run replaces the folder.

To use it as your default viewer, copy the folder somewhere it can stay, such as `%LOCALAPPDATA%\Programs\alternum`, so a rebuild doesn't replace it. Then, in Windows **Settings > Apps > Default apps**, search for each file type (`.jpg`, `.png`, `.gif`, ...) and choose `alternum.exe` with **Choose an app on your PC**.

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
The program needs Qt and runtime DLLs from MSYS2. Start it with `python scripts/tasks.py --run`, or from the MSYS2 CLANG64 shell. A standalone version for sharing doesn't exist yet.

### More output from the tests
```powershell
ctest --preset dev-debug --verbose
```
On Linux and macOS, use `--preset debug`.

## Changes
- 2026-12-15 — `qt6-imageformats` moved from the optional extras into the install commands, so WebP files open
- 2026-12-15 — standalone version (`--deploy`) and how to make it the default image viewer
- 2026-12-15 — `qt6-svg` added to the install commands, because the icons need it
- 2026-12-15 — Qt Creator steps rewritten after testing: the Clang 22 kit with Qt 6.11.2 and `CMAKE_PREFIX_PATH`, instead of the presets that Qt Creator marks as broken
- 2026-12-15 — first version: Windows (MSYS2 CLANG64, tested), Linux and macOS (not tested), troubleshooting

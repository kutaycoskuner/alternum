<h1 align="center">
    Alternum
</h1>

<p align="center">
    <img alt="alternum's icon: an octopus inside a diamond frame" src="resources/icons/app.png" width="128" />
    <br>

</p>

<p align="center">
    A fast, minimal image viewer for Windows in C++20 and Qt 6: browse a folder, zoom, rotate and play animated GIFs in a frameless dark window.
</p>

<p align="right">
    <img alt="Version" src="https://img.shields.io/badge/Version-0.19.0-06b4ba" />
    <a href="https://github.com/kutaycoskuner/alternum/actions/workflows/build.yml"><img alt="Build" src="https://github.com/kutaycoskuner/alternum/actions/workflows/build.yml/badge.svg" /></a>
    <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-243746" />
    <img alt="Qt 6" src="https://img.shields.io/badge/Qt-6.5%2B-41cd52" />
    <img alt="Last Update" src="https://img.shields.io/github/last-commit/kutaycoskuner/alternum" />
</p>


------------------------------------------------------------------------------------------

## Features

- open an image from the menu, by drag and drop, or as a command-line argument
- PNG, JPEG, WebP, GIF, BMP, TIFF and the other formats Qt reads
- browse the other images in the same folder, in the order Explorer shows them
- zoom with the mouse wheel, pan by dragging, fit to window, actual size
- rotate the view in 90-degree steps (the file changes only if you save edits)
- play animated GIF and WebP files
- search the folder's images by name (`Ctrl+K`); search by similar image is planned
- copy the image or its file path
- rename the file in place (`F2`)
- draw freehand, straight lines and rectangles, write text, in 5 colours and 7 thicknesses; crop, undo; saving always asks: as a copy (`<name>-edited`) or over the original
- hold `Ctrl+/` to see every shortcut; the empty window shows the list too, below a faded octopus
- frameless dark window in the style of VS Code; the top row shows name, resolution and file size
- Help > About: version, last update, Qt, compiler and system in a table; links to the source, releases, docs, bug reports and feature requests; checks GitHub for a newer release (only when you click)

| Shortcut | Action |
|---|---|
| `Ctrl+O` | Open an image |
| `←` / `→` | Previous / next image in the folder |
| `Ctrl++` / `Ctrl+-` | Zoom in / out |
| `Ctrl+0` | Fit to window |
| `Ctrl+1` | Actual size |
| `Ctrl+[` / `Ctrl+]` | Rotate left / right (Turkish Q: `Ctrl+Ğ` / `Ctrl+Ü`) |
| `Space` | Pause or resume an animation |
| `Ctrl+C` | Copy the image as shown, with drawings and crop (the current frame of an animation) |
| `Ctrl+Shift+C` | Copy the file path |
| `Ctrl+K` | Search the folder's images by name |
| `F2` | Rename the file |
| `P` / `L` / `U` | Pen / straight line / rectangle tool |
| `Shift` (hold) | With the pen or line: one straight line from its start, in 15° steps |
| Click, `Ctrl`+click | With the pen or line: connect two points at any angle; more `Ctrl`+clicks continue from the last point |
| `T` | Text tool: click and type, or drag to set the size; `Enter` or a click elsewhere places it, `Shift+Enter` starts a new line |
| `[` / `]` | Thinner / thicker lines, smaller / larger text (Turkish Q: `Ğ` / `Ü`); also buttons on the toolbar |
| `1` - `5` | Drawing colour: red, yellow, green, teal, white |
| `C` | Crop tool: drag a frame, `Enter` or ✓ crops |
| `Esc` | Cancel the crop frame or text, then leave the tool |
| `Ctrl+Z` | Undo a drawing, text or crop |
| `Ctrl+S` | Save the edits: as a copy or over the original |
| `Ctrl+/` (hold) | Show all shortcuts (Turkish Q: `Ctrl+.` or `Ctrl+Shift+7`) |
| `F1` | About alternum |
| `Ctrl+Q` | Exit |

`[`, `]` and `/` stand for the keys at their place on a US keyboard: the two right of `P`, and the one left of the right `Shift`. The menus and the `Ctrl+/` list show which keys those are in your keyboard layout (on Linux and macOS: Turkish Q and US only).

Previous / next arrows also appear when the mouse is near the left or right edge of the image.

------------------------------------------------------------------------------------------

## Installation

### Prerequisites
- **Windows 10/11**
- **MSYS2**: [Install MSYS2](https://www.msys2.org/), which provides Clang, CMake, Ninja and Qt in its CLANG64 environment; no Visual Studio needed
- **Python 3.9+**: [Install Python](https://www.python.org/downloads/), for `scripts/tasks.py`
- **Git**: [Install Git](https://git-scm.com/downloads)

Linux and macOS: see [docs/building.md](docs/building.md#linux-not-tested-yet).

### Installation

```bash
# 1. Install the compiler, Qt and the build tools
#   in the MSYS2 CLANG64 shell:
pacman -S --needed mingw-w64-clang-x86_64-clang mingw-w64-clang-x86_64-cmake mingw-w64-clang-x86_64-ninja mingw-w64-clang-x86_64-qt6-base mingw-w64-clang-x86_64-qt6-svg mingw-w64-clang-x86_64-qt6-imageformats mingw-w64-clang-x86_64-qt6-tools

# 2. Clone the repository
#   in PowerShell, from here on:
git clone https://github.com/kutaycoskuner/alternum.git
cd alternum

# 3. Create your build settings (once; git ignores the copy)
#   if MSYS2 is not in C:\msys64, set MSYS2_ENV in the copy to your clang64 folder
Copy-Item CMakeUserPresets.json.example CMakeUserPresets.json

# 4. Build and run the tests, then start the viewer
python scripts/tasks.py --test
python scripts/tasks.py --run
```

------------------------------------------------------------------------------------------

## Usage

### Scripts

`scripts/tasks.py` runs every developer task through the CMake presets. Without a task it only prints its help.

```bash
python scripts/tasks.py                          # show the help, do nothing else
python scripts/tasks.py --configure              # let CMake find Qt and the compiler
python scripts/tasks.py --build                  # compile; configures first if needed
python scripts/tasks.py --test                   # build, then run the unit tests
python scripts/tasks.py --run                    # build, then start the viewer
python scripts/tasks.py --deploy                 # release build + all DLLs in dist/, zipped
python scripts/tasks.py --installer              # the same, plus a setup.exe (needs Inno Setup)
python scripts/tasks.py --run --preset dev-release   # any task with another preset
```

| Preset | Used for |
|---|---|
| `dev-debug` | default; debug build with your MSYS2 Qt (`CMakeUserPresets.json`) |
| `dev-release` | release build with your MSYS2 Qt; the default for `--deploy` |
| `debug` / `release` | when CMake finds Qt by itself (Linux, macOS) |

Builds go to `build/<preset>/`, the standalone version and the installer to `dist/`. The macOS dmg and Linux AppImage are built by the release workflow on GitHub (Actions > release > Run workflow): [docs/building.md](docs/building.md#packages-for-all-systems-release-workflow).

`scripts/make_icons.py` makes the app icons from the drawing `resources/icons/icon.png`. Run it after changing the drawing; it needs [ImageMagick 7](https://imagemagick.org):

```bash
python scripts/make_icons.py          # show the help, do nothing else
python scripts/make_icons.py --run    # write app.png, app-small.png, app-light.png and app.ico
```

### Use it as your default image viewer

The installer does steps 2 and 3 for you: run `dist\alternum-<version>-win-x64-setup.exe` from `python scripts/tasks.py --installer` ([how](docs/building.md#make-an-installer)), then pick Alternum in Default apps. Without it:

```bash
# 1. Make the standalone version (in PowerShell, in the project folder)
python scripts/tasks.py --deploy

# 2. Copy dist\alternum-<version>-win-x64-portable\ to a folder it can stay in,
#    e.g. %LOCALAPPDATA%\Programs\alternum

# 3. Windows Settings > Apps > Default apps: for .jpg, .png, .gif ...
#    choose alternum.exe with "Choose an app on your PC"
```

### Qt Creator

Start Qt Creator from the MSYS2 CLANG64 shell (`qtcreator &`) and open `CMakeLists.txt`. The kit needs a one-time setup: [docs/building.md](docs/building.md#qt-creator-optional).

------------------------------------------------------------------------------------------

## Folders

```bash
alternum/
├── .github/
│   ├── workflows/build.yml         # CI: builds and tests on Windows (MSYS2) on every push
│   ├── workflows/release.yml       # packages for Windows, macOS, Linux; a Release on v* tags
│   └── ISSUE_TEMPLATE/             # bug report and feature request forms (linked from Help > About)
├── CMakeLists.txt                  # project, version, Qt components
├── CMakePresets.json               # shared build presets (debug, release)
├── CMakeUserPresets.json.example   # template for your own Qt path (copy is gitignored)
├── docs/                           # guides, see Documentation below
├── packaging/
│   ├── windows/alternum.iss        # Inno Setup script for the Windows installer
│   ├── macos/Info.plist.in         # macOS bundle: name, version, image types for Open With
│   └── linux/alternum.desktop      # Linux menu entry and image types, for the AppImage
├── resources/
│   ├── icons/
│   │   ├── icon.png                # the app icon drawing, source of the four files below
│   │   ├── app.png, app.ico        # generated: black art on a white rim with shadow (window, .exe)
│   │   ├── app-small.png           # generated: the head only, for 16-32 px (taskbar)
│   │   ├── app-light.png           # generated: white art for the dark UI (title bar, About)
│   │   └── *.svg                   # window buttons, arrows and tools
│   └── styles/dark.qss             # every colour of the dark theme
├── scripts/
│   ├── tasks.py                    # configure, build, test, run, deploy, installer
│   └── make_icons.py               # app icons from icon.png
├── src/
│   ├── main.cpp                    # starts the app, opens a file given on the command line
│   ├── alternum.rc.in              # Windows: .exe icon and name ("Alternum" in Open with)
│   ├── core/                       # no UI code: image loading, folder listing, name search, release check
│   └── ui/                         # window, title bar, image view, search, About dialog, theme
└── tests/                          # Qt Test unit tests and their test files (tests/data/)
```

------------------------------------------------------------------------------------------

## Documentation

- Building
    - [docs/building.md](docs/building.md): from a fresh download to a running viewer, on every system
        - [Windows](docs/building.md#windows)
        - [Make a standalone version](docs/building.md#make-a-standalone-version)
        - [Make an installer](docs/building.md#make-an-installer)
        - [Linux AppImage](docs/building.md#linux-appimage)
        - [macOS dmg](docs/building.md#macos-dmg) and [opening it on a Mac](docs/building.md#opening-it-on-a-mac-for-testers)
        - [Packages for all systems (release workflow)](docs/building.md#packages-for-all-systems-release-workflow)
        - [Qt Creator](docs/building.md#qt-creator-optional)
        - [Linux](docs/building.md#linux-not-tested-yet)
        - [macOS](docs/building.md#macos-not-tested-yet)
        - [Troubleshooting](docs/building.md#troubleshooting)

------------------------------------------------------------------------------------------

## License

See [LICENSE](LICENSE).

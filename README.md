# alternum

An image viewer written in C++20 with Qt 6 Widgets.

## Features

- open an image from the menu, by drag and drop, or as a command-line argument
- zoom with the mouse wheel, pan by dragging
- fit to window, actual size

| Shortcut | Action |
|---|---|
| `Ctrl+O` | Open an image |
| `Ctrl++` / `Ctrl+-` | Zoom in / out |
| `Ctrl+0` | Fit to window |
| `Ctrl+1` | Actual size |
| `Ctrl+Q` | Exit |

## Quick start (Windows)

You need [MSYS2](https://www.msys2.org/) with Clang, CMake, Ninja and Qt 6 in its CLANG64 environment, plus Python 3.9 or newer. [docs/building.md](docs/building.md) explains how to install them, and how to build on Linux and macOS.

Run these in PowerShell, in the project folder:

```powershell
Copy-Item CMakeUserPresets.json.example CMakeUserPresets.json   # your build settings, once
python scripts/tasks.py --test                                   # build and run the tests
python scripts/tasks.py --run                                    # build and start the viewer
```

Without a task, `scripts/tasks.py` prints its help.

## Project layout

| Path | Contents |
|---|---|
| `src/core/` | image loading, without UI code |
| `src/ui/` | main window and image view |
| `tests/` | unit tests (Qt Test) |
| `scripts/` | Python developer tasks |

## License

See [LICENSE](LICENSE).

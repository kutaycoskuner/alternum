# -----------------------------------------------------------------------------------------
#   author          : Kutay Coskuner
#   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
#   last update     : 2026-12-16
#   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
#                     Check outputs before relying on them.
# -----------------------------------------------------------------------------------------
"""
tasks.py -- runs the project's developer tasks: configure, build, run, test, deploy, installer.

A thin layer over CMake presets, so the paths and build settings stay in CMakePresets.json
and CMakeUserPresets.json. Qt Creator users don't need it.

--deploy builds the release preset (dev-release unless --preset says otherwise) and makes a
standalone copy in dist/ that runs without the build tools; --installer does that, then
packs it the way the system expects. Each OS has its own tools:

File names end in a short platform tag (PLATFORM_TAGS below), e.g. alternum-<v>-win-x64-setup.exe.

  Windows  deploy: dist/alternum-<v>-win-x64-portable/ + .zip
             windeployqt6 copies Qt's DLLs and plugins; the other DLLs the files import
             (libc++, zlib ...) are found with llvm-objdump in the compiler's bin folder
           installer: dist/alternum-<v>-win-x64-setup.exe, Inno Setup compiling
             packaging/windows/alternum.iss
  macOS    deploy: dist/alternum-<v>-macos-universal/Alternum.app + .zip
             macdeployqt copies Qt's frameworks into the bundle; codesign gives it the
             free ad-hoc signature Apple Silicon needs to start it at all
           installer: dist/alternum-<v>-macos-universal.dmg, with an Applications link
  Linux    deploy and installer: dist/alternum-<v>-linux-x64.AppImage, one file that
             runs on most distributions; linuxdeploy and its Qt plugin pack it, with
             packaging/linux/alternum.desktop as the menu entry

Version, homepage and the Qt / compiler folders come from the build's CMakeCache.txt, so
they are set only in CMakeLists.txt and no path is fixed here.

Requires: Python 3.9+ (standard library only), CMake 3.21+ and Ninja on PATH.
  Windows: windeployqt6 (MSYS2 package mingw-w64-clang-x86_64-qt6-tools) and llvm-objdump
    (comes with Clang); --installer: Inno Setup 6.3+ (winget install JRSoftware.InnoSetup)
  macOS: macdeployqt (comes with Qt), codesign, ditto and hdiutil (come with macOS)
  Linux: linuxdeploy and linuxdeploy-plugin-qt on PATH (see docs/building.md)

Inputs -> outputs: build/<preset>/ -> dist/ (see above); every run replaces its output.

Run: python scripts/tasks.py --build
"""

import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PRESET_FILES = ("CMakePresets.json", "CMakeUserPresets.json")
DEFAULT_PRESET = "dev-debug"
DEFAULT_DEPLOY_PRESET = "dev-release"
DIST_DIR = ROOT / "dist"
APP_NAME = "alternum"
APP_TITLE = "Alternum"  # the name people see: macOS bundle, Linux menu, Windows setup
PACKAGING = ROOT / "packaging"
APP_ICON = ROOT / "resources" / "icons" / "app.png"
# The platform part of every package name. macOS builds hold Apple Silicon and Intel code
# (CMAKE_OSX_ARCHITECTURES in release.yml), hence "universal".
PLATFORM_TAGS = {"win32": "win-x64", "darwin": "macos-universal", "linux": "linux-x64"}

# Windows
WINDEPLOYQT_NAMES = ("windeployqt6.exe", "windeployqt-qt6.exe", "windeployqt.exe")
OBJDUMP_NAMES = ("llvm-objdump.exe", "objdump.exe")
# Leave out what an image viewer never uses: translations, the D3D shader compiler, and the
# software OpenGL fallback (~20 MB).
WINDEPLOYQT_FLAGS = ["--release", "--no-translations", "--no-system-d3d-compiler", "--no-opengl-sw"]
INSTALLER_SCRIPT = PACKAGING / "windows" / "alternum.iss"
ISCC_NAME = "ISCC.exe"
# Where the Inno Setup installer and winget put it (all users / current user); any version.
ISCC_PATTERNS = (
    (os.environ.get("ProgramFiles(x86)"), "Inno Setup*"),
    (os.environ.get("ProgramFiles"), "Inno Setup*"),
    (os.environ.get("LOCALAPPDATA"), "Programs/Inno Setup*"),
)
ISCC_INSTALL_HINT = "winget install JRSoftware.InnoSetup"

# Linux
DESKTOP_FILE = PACKAGING / "linux" / "alternum.desktop"
LINUXDEPLOY_NAMES = ("linuxdeploy", "linuxdeploy-x86_64.AppImage")
LINUXDEPLOY_QT_NAMES = ("linuxdeploy-plugin-qt", "linuxdeploy-plugin-qt-x86_64.AppImage")
LINUXDEPLOY_HINT = "see docs/building.md#linux-appimage"

EXAMPLES = """\
examples:
  python scripts/tasks.py --build                        build with your own Qt path
  python scripts/tasks.py --test                         build, then run the tests
  python scripts/tasks.py --run --preset dev-release     build and start the release version
  python scripts/tasks.py --deploy                       standalone copy in dist/
  python scripts/tasks.py --installer                    the same, plus setup.exe / .dmg / .AppImage
  python scripts/tasks.py --installer --preset release   when CMake finds Qt by itself (CI)
"""


class DeployError(Exception):
    """A --deploy or --installer step that can't go on; the message says what is missing."""


def build_parser() -> argparse.ArgumentParser:
    """Defines the CLI."""
    parser = argparse.ArgumentParser(
        prog="python scripts/tasks.py",
        description="Developer tasks for alternum. Without a task, only this help is shown.",
        epilog=EXAMPLES,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    tasks = parser.add_argument_group("tasks (choose one)").add_mutually_exclusive_group()
    for name, text in (
        ("configure", "let CMake find Qt and the compiler, and generate the build files"),
        ("build", "compile; configures first if needed"),
        ("run", "build, then start the viewer"),
        ("test", "build, then run the tests"),
        ("deploy", "build the release version and make a standalone copy in dist/"),
        ("installer", "--deploy, then a setup.exe (Windows), .dmg (macOS) or .AppImage (Linux)"),
    ):
        tasks.add_argument(f"--{name}", dest="task", action="store_const", const=name, help=text)
    parser.add_argument("--preset",
                        help=f"CMake preset to use (default: {DEFAULT_PRESET}, "
                             f"for --deploy and --installer {DEFAULT_DEPLOY_PRESET})")
    return parser


def available_presets() -> list[str]:
    """Returns the visible configure presets of both preset files."""
    names = []
    for filename in PRESET_FILES:
        path = ROOT / filename
        if path.exists():
            presets = json.loads(path.read_text(encoding="utf-8")).get("configurePresets", [])
            names += [p["name"] for p in presets if not p.get("hidden")]
    return names


def task_commands(task: str, preset: str) -> list[list[str]]:
    """Returns the CMake commands a task consists of, in order."""
    configure = ["cmake", "--preset", preset]
    build = ["cmake", "--build", "--preset", preset]
    if task == "configure":
        return [configure]
    # build.ninja is only written by a successful configure, unlike CMakeCache.txt
    prepare = [] if (ROOT / "build" / preset / "build.ninja").exists() else [configure]
    return prepare + {
        "build": [build],
        "deploy": [build],
        "installer": [build],
        "run": [build + ["--target", "run"]],
        "test": [build, ["ctest", "--preset", preset]],
    }[task]


def run_commands(commands: list[list[str]]) -> int:
    """Runs the commands in the project root; stops at the first failure and returns its code."""
    for command in commands:
        print(f"> {' '.join(command)}", flush=True)
        try:
            code = subprocess.run(command, cwd=ROOT).returncode
        except FileNotFoundError:
            print(f"error: `{command[0]}` was not found on PATH", file=sys.stderr)
            return 1
        if code != 0:
            print(f"error: exit code {code}", file=sys.stderr)
            return code
    return 0


# ----------------------------------------------------------------------------------------
#   shared packaging helpers
# ----------------------------------------------------------------------------------------

def read_cmake_cache(build_dir: Path) -> dict[str, str]:
    """Returns the KEY -> value entries of build_dir/CMakeCache.txt."""
    path = build_dir / "CMakeCache.txt"
    if not path.exists():
        raise DeployError(f"{path} is missing; the build step should have created it")
    entries = {}
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        if line and not line.startswith(("#", "//")) and "=" in line:
            key_type, value = line.split("=", 1)
            entries[key_type.split(":", 1)[0]] = value
    return entries


def project_version(preset: str) -> str:
    """The version from CMakeLists.txt, as the build of `preset` saw it."""
    return read_cmake_cache(ROOT / "build" / preset).get("CMAKE_PROJECT_VERSION", "0.0.0")


def package_name(preset: str, suffix: str = "") -> str:
    """alternum-<version>-<platform tag><suffix>, e.g. alternum-<version>-win-x64-setup."""
    platform = "linux" if sys.platform.startswith("linux") else sys.platform
    return f"{APP_NAME}-{project_version(preset)}-{PLATFORM_TAGS[platform]}{suffix}"


def qt_bin_dir(cache: dict[str, str]) -> Path:
    """Qt's bin folder: Qt6_DIR is <qt>/lib/cmake/Qt6, the tools are in <qt>/bin."""
    qt6_dir = cache.get("Qt6_DIR")
    if not qt6_dir:
        raise DeployError("Qt6_DIR is not in CMakeCache.txt; did the configure step find Qt?")
    return Path(qt6_dir).resolve().parents[2] / "bin"


def find_tool(folder: Path, names: tuple[str, ...], package_hint: str) -> Path:
    """Returns the first of `names` that exists in `folder`, else the first on PATH."""
    for name in names:
        if (folder / name).exists():
            return folder / name
    for name in names:
        if found := shutil.which(name):
            return Path(found)
    raise DeployError(f"none of {', '.join(names)} in {folder} or on PATH; {package_hint}")


def find_built(build_dir: Path, filename: str) -> Path:
    """Returns the built app; qt_standard_project_setup may put it in the build root."""
    for candidate in (build_dir / filename, build_dir / "src" / filename):
        if candidate.exists():
            return candidate
    raise DeployError(f"{filename} not found in {build_dir}; did the build succeed?")


def fresh_dir(path: Path) -> Path:
    """Empties `path` (a dist/ output of an earlier run) and returns it."""
    if path.is_dir() and not path.is_symlink():
        shutil.rmtree(path)
    elif path.exists():
        path.unlink()
    path.mkdir(parents=True)
    return path


def run_checked(command: list[str], what: str, **kwargs) -> None:
    """Runs a packaging tool and raises DeployError if it fails."""
    print(f"> {' '.join(command)}", flush=True)
    if subprocess.run(command, **kwargs).returncode != 0:
        raise DeployError(f"{what} failed; see its output above")


def report(title: str, lines: dict[str, object]) -> None:
    """Prints the closing block of a packaging step."""
    print(f"\n=== {title} ===")
    for key, value in lines.items():
        print(f"{key:<7}: {value}")


def size_mb(path: Path) -> str:
    """The size of a file, or of every file in a folder, in MB."""
    files = [p for p in path.rglob("*") if p.is_file()] if path.is_dir() else [path]
    return f"{sum(p.stat().st_size for p in files) / 1e6:.0f} MB"


# ----------------------------------------------------------------------------------------
#   Windows
# ----------------------------------------------------------------------------------------

def dll_imports(objdump: Path, binary: Path) -> list[str]:
    """Returns the DLL names `binary` imports, from its PE import table."""
    output = subprocess.run([str(objdump), "-p", str(binary)], capture_output=True, text=True,
                            check=True).stdout
    return [line.split("DLL Name:", 1)[1].strip() for line in output.splitlines()
            if "DLL Name:" in line]


def copy_runtime_dlls(target: Path, bin_dir: Path, objdump: Path) -> list[str]:
    """
    Copies every DLL the files in `target` need from `bin_dir` into `target`, recursively.

    DLLs that are not in bin_dir (KERNEL32.dll, USER32.dll ...) are part of Windows and
    are left out on purpose.

    Returns:
        The names of the copied DLLs.
    """
    binaries = [p for p in target.rglob("*") if p.suffix.lower() in (".exe", ".dll")]
    known = {p.name.lower() for p in target.glob("*.dll")}
    copied = []
    while binaries:
        for name in dll_imports(objdump, binaries.pop()):
            if name.lower() in known:
                continue
            known.add(name.lower())
            source = bin_dir / name
            if source.exists():
                destination = target / source.name
                shutil.copy2(source, destination)
                copied.append(source.name)
                binaries.append(destination)
    return sorted(copied, key=str.lower)


def deploy_windows(preset: str) -> Path:
    """Packs the built app into dist/<name>/ and zips it; returns the folder."""
    build_dir = ROOT / "build" / preset
    cache = read_cmake_cache(build_dir)
    bin_dir = Path(cache["CMAKE_CXX_COMPILER"]).parent
    windeployqt = find_tool(bin_dir, WINDEPLOYQT_NAMES,
                            "install mingw-w64-clang-x86_64-qt6-tools")
    objdump = find_tool(bin_dir, OBJDUMP_NAMES, "install mingw-w64-clang-x86_64-llvm")

    name = package_name(preset, "-portable")
    target = fresh_dir(DIST_DIR / name)
    print(f"\n[deploy] {target}")
    shutil.copy2(find_built(build_dir, f"{APP_NAME}.exe"), target)

    # windeployqt is a Qt program itself: it needs the Qt DLLs on PATH to start.
    env = dict(os.environ, PATH=f"{bin_dir}{os.pathsep}{os.environ.get('PATH', '')}")
    run_checked([str(windeployqt), *WINDEPLOYQT_FLAGS, str(target / f"{APP_NAME}.exe")],
                "windeployqt", env=env)

    copied = copy_runtime_dlls(target, bin_dir, objdump)
    print(f"[deploy] {len(copied)} more DLLs from {bin_dir}:")
    for dll in copied:
        print(f"           {dll}")

    archive = Path(shutil.make_archive(str(DIST_DIR / name), "zip", DIST_DIR, name))
    report("DEPLOYED", {"folder": f"{target}  ({size_mb(target)})",
                        "zip": f"{archive}  ({size_mb(archive)})",
                        "test": f"double-click {target / (APP_NAME + '.exe')}"})
    return target


def find_iscc() -> Path:
    """Returns Inno Setup's compiler: from PATH, else the newest in its usual folders."""
    on_path = shutil.which(ISCC_NAME)
    if on_path:
        return Path(on_path)
    found = [path for base, pattern in ISCC_PATTERNS if base
             for path in Path(base).glob(f"{pattern}/{ISCC_NAME}")]
    if found:
        return sorted(found)[-1]
    raise DeployError(f"{ISCC_NAME} (Inno Setup) not found on PATH or in its usual folders; "
                      f"install it with: {ISCC_INSTALL_HINT}")


def installer_windows(preset: str, folder: Path) -> Path:
    """Compiles the Inno Setup script over the deployed `folder`; returns the setup's path."""
    iscc = find_iscc()
    cache = read_cmake_cache(ROOT / "build" / preset)
    setup = DIST_DIR / f"{package_name(preset, '-setup')}.exe"
    defines = {
        "AppVersion": project_version(preset),
        "AppUrl": cache.get("CMAKE_PROJECT_HOMEPAGE_URL", ""),
        "DeployDir": str(folder),
        "OutputDir": str(DIST_DIR),
        "OutputName": setup.stem,
    }
    print(f"\n[installer] {INSTALLER_SCRIPT.relative_to(ROOT)}")
    # /Q: only errors and the result, not every compressed file
    run_checked([str(iscc), "/Q", *(f"/D{key}={value}" for key, value in defines.items()),
                 str(INSTALLER_SCRIPT)], "Inno Setup")
    if not setup.exists():
        raise DeployError(f"{setup} was not written; see Inno Setup's output above")
    report("INSTALLER", {"setup": f"{setup}  ({size_mb(setup)})",
                         "test": "run it; Alternum should appear in the Start menu and in "
                                 "'Open with'"})
    return setup


# ----------------------------------------------------------------------------------------
#   macOS
# ----------------------------------------------------------------------------------------

def deploy_macos(preset: str) -> Path:
    """Copies the bundle to dist/<name>/Alternum.app with Qt inside, signs and zips it."""
    build_dir = ROOT / "build" / preset
    macdeployqt = find_tool(qt_bin_dir(read_cmake_cache(build_dir)), ("macdeployqt",),
                            "it comes with Qt")
    name = package_name(preset)
    target = fresh_dir(DIST_DIR / name)
    app = target / f"{APP_TITLE}.app"
    print(f"\n[deploy] {app}")
    # symlinks=True: Qt's frameworks are full of version links that must stay links
    shutil.copytree(find_built(build_dir, f"{APP_NAME}.app"), app, symlinks=True)
    run_checked([str(macdeployqt), str(app), "-always-overwrite"], "macdeployqt")
    # macdeployqt rewrites the binaries, which breaks the linker's signature; Apple Silicon
    # refuses unsigned code, so sign again ad hoc ("-": no certificate, no Apple account).
    run_checked(["codesign", "--force", "--deep", "--sign", "-", str(app)], "codesign")

    # ditto keeps the framework links and the signature; a plain zip would copy them apart.
    archive = DIST_DIR / f"{name}.zip"
    run_checked(["ditto", "-c", "-k", "--keepParent", str(app), str(archive)], "ditto")
    report("DEPLOYED", {"app": f"{app}  ({size_mb(app)})",
                        "zip": f"{archive}  ({size_mb(archive)})",
                        "test": f"open {app}"})
    return target


def installer_macos(preset: str, folder: Path) -> Path:
    """Packs `folder` (Alternum.app) into a .dmg with a link to drag it onto Applications."""
    dmg = DIST_DIR / f"{package_name(preset)}.dmg"
    print(f"\n[installer] {dmg}")
    applications = folder / "Applications"
    if not applications.exists():
        applications.symlink_to("/Applications")
    if dmg.exists():
        dmg.unlink()
    run_checked(["hdiutil", "create", "-volname", APP_TITLE, "-srcfolder", str(folder),
                 "-format", "UDZO", "-ov", str(dmg)], "hdiutil")
    report("INSTALLER", {"dmg": f"{dmg}  ({size_mb(dmg)})",
                         "test": "open it and drag Alternum onto Applications"})
    return dmg


# ----------------------------------------------------------------------------------------
#   Linux
# ----------------------------------------------------------------------------------------

def find_linuxdeploy() -> tuple[Path, Path]:
    """Returns linuxdeploy and its Qt plugin from PATH."""
    tools = []
    for names in (LINUXDEPLOY_NAMES, LINUXDEPLOY_QT_NAMES):
        found = next((shutil.which(name) for name in names if shutil.which(name)), None)
        if not found:
            raise DeployError(f"none of {', '.join(names)} on PATH; {LINUXDEPLOY_HINT}")
        tools.append(Path(found))
    return tools[0], tools[1]


def deploy_linux(preset: str) -> Path:
    """Packs the built app with Qt into one AppImage file in dist/; returns its path."""
    linuxdeploy, _plugin = find_linuxdeploy()
    build_dir = ROOT / "build" / preset
    qmake = find_tool(qt_bin_dir(read_cmake_cache(build_dir)), ("qmake6", "qmake"),
                      "it comes with Qt")
    name = package_name(preset)
    appimage = DIST_DIR / f"{name}.AppImage"
    work = fresh_dir(DIST_DIR / f"{name}-work")
    print(f"\n[deploy] {appimage}")
    # linuxdeploy wants the icon named like the desktop file's Icon= entry
    icon = work / f"{APP_NAME}.png"
    shutil.copy2(APP_ICON, icon)
    if appimage.exists():
        appimage.unlink()
    env = dict(os.environ,
               QMAKE=str(qmake),                  # which Qt the plugin copies
               OUTPUT=appimage.name,              # the AppImage's file name
               LDAI_OUTPUT=appimage.name,         # the same for newer linuxdeploy versions
               APPIMAGE_EXTRACT_AND_RUN="1")      # no FUSE needed to run linuxdeploy itself
    run_checked([str(linuxdeploy), "--appdir", str(work / "AppDir"),
                 "--executable", str(find_built(build_dir, APP_NAME)),
                 "--desktop-file", str(DESKTOP_FILE), "--icon-file", str(icon),
                 "--plugin", "qt", "--output", "appimage"], "linuxdeploy",
                cwd=DIST_DIR, env=env)
    if not appimage.exists():
        raise DeployError(f"{appimage} was not written; see linuxdeploy's output above")
    report("DEPLOYED", {"file": f"{appimage}  ({size_mb(appimage)})",
                        "test": f"chmod +x {appimage.name} && ./{appimage.name}"})
    return appimage


# ----------------------------------------------------------------------------------------
#   per OS
# ----------------------------------------------------------------------------------------

def check_tools(task: str) -> None:
    """Fails before the long build when a packaging tool is missing."""
    if sys.platform == "win32" and task == "installer":
        find_iscc()
    elif sys.platform.startswith("linux"):
        find_linuxdeploy()


def deploy(preset: str) -> Path:
    """Makes the standalone copy for this OS; returns what installer() packs."""
    if sys.platform == "win32":
        return deploy_windows(preset)
    if sys.platform == "darwin":
        return deploy_macos(preset)
    return deploy_linux(preset)


def installer(preset: str, deployed: Path) -> Path:
    """Packs the standalone copy the way this OS installs apps; returns the file."""
    if sys.platform == "win32":
        return installer_windows(preset, deployed)
    if sys.platform == "darwin":
        return installer_macos(preset, deployed)
    print("\n[installer] an AppImage needs no installer; it is the file above")
    return deployed


def main() -> int:
    # 1. without a task: explain and stop
    parser = build_parser()
    args = parser.parse_args()
    if args.task is None:
        parser.print_help()
        if len(sys.argv) > 1:
            print(f"\nNo task given. Try: python scripts/tasks.py --build {' '.join(sys.argv[1:])}")
            return 2
        return 0

    # 2. check the preset
    packaging = args.task in ("deploy", "installer")
    preset = args.preset or (DEFAULT_DEPLOY_PRESET if packaging else DEFAULT_PRESET)
    presets = available_presets()
    if preset not in presets:
        print(f"error: no preset `{preset}` (available: {', '.join(presets)})\n"
              "For the dev-* presets, copy CMakeUserPresets.json.example to CMakeUserPresets.json "
              "and set your Qt path in it.", file=sys.stderr)
        return 2

    # 3. run the task; packaging tools are checked first, so a missing one fails fast
    try:
        if packaging:
            check_tools(args.task)
        code = run_commands(task_commands(args.task, preset))
        if code != 0 or not packaging:
            return code
        deployed = deploy(preset)
        if args.task == "installer":
            installer(preset, deployed)
    except (DeployError, subprocess.CalledProcessError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

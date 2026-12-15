# -----------------------------------------------------------------------------------------
#   author          : Kutay Coskuner
#   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
#   last update     : 2026-12-15
#   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
#                     Check outputs before relying on them.
# -----------------------------------------------------------------------------------------
"""
tasks.py -- runs the project's developer tasks: configure, build, run, test, deploy.

A thin layer over CMake presets, so the paths and build settings stay in CMakePresets.json
and CMakeUserPresets.json. Qt Creator users don't need it.

--deploy (Windows) makes a standalone copy that runs without MSYS2:
  1. builds the release preset (dev-release unless --preset says otherwise)
  2. copies alternum.exe to dist/alternum-<version>-windows-x64/
  3. runs Qt's windeployqt6 there: Qt DLLs and plugins (image formats, icons, TLS)
  4. copies every other DLL the files import from the compiler's bin folder (libc++, zlib,
     libpng ...), found by reading each file's import table with llvm-objdump
  5. zips the folder next to it
The compiler's bin folder is read from the build's CMakeCache.txt, so no path is fixed here.

Requires: Python 3.9+ (standard library only), CMake 3.21+ and Ninja on PATH.
--deploy also needs windeployqt6 (MSYS2 package mingw-w64-clang-x86_64-qt6-tools) and
llvm-objdump (comes with Clang) in the compiler's bin folder.

Inputs -> outputs: build/<preset>/ -> dist/alternum-<version>-windows-x64/ and its .zip;
the folder is replaced on every --deploy.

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
WINDEPLOYQT_NAMES = ("windeployqt6.exe", "windeployqt-qt6.exe", "windeployqt.exe")
OBJDUMP_NAMES = ("llvm-objdump.exe", "objdump.exe")
# Leave out what an image viewer never uses: translations, the D3D shader compiler, and the
# software OpenGL fallback (~20 MB).
WINDEPLOYQT_FLAGS = ["--release", "--no-translations", "--no-system-d3d-compiler", "--no-opengl-sw"]

EXAMPLES = """\
examples:
  python scripts/tasks.py --build                        build with your own Qt path
  python scripts/tasks.py --test                         build, then run the tests
  python scripts/tasks.py --run --preset dev-release     build and start the release version
  python scripts/tasks.py --deploy                       standalone release folder and zip in dist/
"""


class DeployError(Exception):
    """A --deploy step that can't go on; the message says what is missing."""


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
        ("deploy", "Windows: build the release version and pack it with all DLLs into dist/"),
    ):
        tasks.add_argument(f"--{name}", dest="task", action="store_const", const=name, help=text)
    parser.add_argument("--preset",
                        help=f"CMake preset to use (default: {DEFAULT_PRESET}, "
                             f"for --deploy {DEFAULT_DEPLOY_PRESET})")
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
#   deploy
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


def find_tool(folder: Path, names: tuple[str, ...], package_hint: str) -> Path:
    """Returns the first of `names` that exists in `folder`."""
    for name in names:
        if (folder / name).exists():
            return folder / name
    raise DeployError(f"none of {', '.join(names)} in {folder}; install {package_hint}")


def find_built_exe(build_dir: Path) -> Path:
    """Returns the built app; qt_standard_project_setup may put it in the build root."""
    for candidate in (build_dir / f"{APP_NAME}.exe", build_dir / "src" / f"{APP_NAME}.exe"):
        if candidate.exists():
            return candidate
    raise DeployError(f"{APP_NAME}.exe not found in {build_dir}; did the build succeed?")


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


def deploy(preset: str) -> Path:
    """Packs the built app of `preset` into dist/; returns the zip's path."""
    if sys.platform != "win32":
        raise DeployError("--deploy makes a Windows folder; on Linux and macOS, use the "
                          "system's packages or Qt's own deployment tools")
    build_dir = ROOT / "build" / preset
    cache = read_cmake_cache(build_dir)
    version = cache.get("CMAKE_PROJECT_VERSION", "0.0.0")
    bin_dir = Path(cache["CMAKE_CXX_COMPILER"]).parent
    windeployqt = find_tool(bin_dir, WINDEPLOYQT_NAMES, "mingw-w64-clang-x86_64-qt6-tools")
    objdump = find_tool(bin_dir, OBJDUMP_NAMES, "mingw-w64-clang-x86_64-llvm")

    name = f"{APP_NAME}-{version}-windows-x64"
    target = DIST_DIR / name
    print(f"\n[deploy] {target}")
    if target.exists():
        shutil.rmtree(target)
    target.mkdir(parents=True)
    shutil.copy2(find_built_exe(build_dir), target)

    # windeployqt is a Qt program itself: it needs the Qt DLLs on PATH to start.
    env = dict(os.environ, PATH=f"{bin_dir}{os.pathsep}{os.environ.get('PATH', '')}")
    command = [str(windeployqt), *WINDEPLOYQT_FLAGS, str(target / f"{APP_NAME}.exe")]
    print(f"> {' '.join(command)}", flush=True)
    if subprocess.run(command, env=env).returncode != 0:
        raise DeployError("windeployqt failed; see its output above")

    copied = copy_runtime_dlls(target, bin_dir, objdump)
    print(f"[deploy] {len(copied)} more DLLs from {bin_dir}:")
    for dll in copied:
        print(f"           {dll}")

    archive = Path(shutil.make_archive(str(DIST_DIR / name), "zip", DIST_DIR, name))
    files = [p for p in target.rglob("*") if p.is_file()]
    size_mb = sum(p.stat().st_size for p in files) / 1e6
    print(f"\n=== DEPLOYED ===\n"
          f"folder : {target}  ({len(files)} files, {size_mb:.0f} MB)\n"
          f"zip    : {archive}  ({archive.stat().st_size / 1e6:.0f} MB)\n"
          f"test   : double-click {target / (APP_NAME + '.exe')}")
    return archive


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
    preset = args.preset or (DEFAULT_DEPLOY_PRESET if args.task == "deploy" else DEFAULT_PRESET)
    presets = available_presets()
    if preset not in presets:
        print(f"error: no preset `{preset}` (available: {', '.join(presets)})\n"
              "For the dev-* presets, copy CMakeUserPresets.json.example to CMakeUserPresets.json "
              "and set your Qt path in it.", file=sys.stderr)
        return 2

    # 3. run the task
    code = run_commands(task_commands(args.task, preset))
    if code != 0 or args.task != "deploy":
        return code
    try:
        deploy(preset)
    except (DeployError, subprocess.CalledProcessError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

# -----------------------------------------------------------------------------------------
#   author          : Kutay Coskuner
#   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
#   last update     : 2026-12-14
#   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
#                     Check outputs before relying on them.
# -----------------------------------------------------------------------------------------
"""
tasks.py -- runs the project's developer tasks: configure, build, run, test.

A thin layer over CMake presets, so the paths and build settings stay in CMakePresets.json
and CMakeUserPresets.json. Qt Creator users don't need it.

Requires: Python 3.9+ (standard library only), CMake 3.21+ and Ninja on PATH.

Run: python scripts/tasks.py --build
"""

import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PRESET_FILES = ("CMakePresets.json", "CMakeUserPresets.json")
DEFAULT_PRESET = "dev-debug"

EXAMPLES = """\
examples:
  python scripts/tasks.py --build                        build with your own Qt path
  python scripts/tasks.py --test                         build, then run the tests
  python scripts/tasks.py --run --preset dev-release     build and start the release version
"""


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
    ):
        tasks.add_argument(f"--{name}", dest="task", action="store_const", const=name, help=text)
    parser.add_argument("--preset", default=DEFAULT_PRESET,
                        help="CMake preset to use (default: %(default)s)")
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
    """Returns the commands a task consists of, in order."""
    configure = ["cmake", "--preset", preset]
    build = ["cmake", "--build", "--preset", preset]
    if task == "configure":
        return [configure]
    # build.ninja is only written by a successful configure, unlike CMakeCache.txt
    prepare = [] if (ROOT / "build" / preset / "build.ninja").exists() else [configure]
    return prepare + {
        "build": [build],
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
    presets = available_presets()
    if args.preset not in presets:
        print(f"error: no preset `{args.preset}` (available: {', '.join(presets)})\n"
              "For the dev-* presets, copy CMakeUserPresets.json.example to CMakeUserPresets.json "
              "and set your Qt path in it.", file=sys.stderr)
        return 2

    # 3. run the task
    return run_commands(task_commands(args.task, args.preset))


if __name__ == "__main__":
    sys.exit(main())

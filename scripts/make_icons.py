# -----------------------------------------------------------------------------------------
#   author          : Kutay Coskuner
#   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
#   last update     : 2026-12-15
#   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
#                     Check outputs before relying on them.
# -----------------------------------------------------------------------------------------
"""
make_icons.py -- makes every app icon file from one drawing (resources/icons/icon.png).

The drawing is black line art on a transparent background, which would vanish on dark
backgrounds, so it gets a white backing: the filled diamond frame plus the drawing's closed
shapes, with a rim. Arms outside the diamond get only that rim, not the space they curl
around. It becomes these files:
  app.png        "sticker": the black art on a white silhouette of its own shape, with a
                 white rim and a soft shadow, filling the square; readable on dark and
                 light backgrounds. Window icon from 48 px up.
  app-small.png  32 px sticker of the head and upper tentacles only: the whole drawing is
                 a grey speck at 16-32 px. Taskbar and window icon at small sizes.
  app-light.png  white art with a faint dark glow, for the app's own dark UI (title bar,
                 About dialog).
  app.ico        16-32 px from the small sticker, 48-256 px from the large one, for Windows
                 (src/alternum.rc.in puts it in the .exe).

The outputs are generated: change the drawing or this script, never the outputs by hand.

Requires: Python 3.9+, ImageMagick 7 (`magick`) on PATH.

Inputs -> outputs: resources/icons/icon.png -> resources/icons/app.png, app-small.png,
app-light.png, app.ico (overwritten).

Run: python scripts/make_icons.py --run
"""

import argparse
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ICONS = ROOT / "resources" / "icons"
SOURCE = ICONS / "icon.png"

CANVAS = 1024           # px, working size
ART_SIZE = 860          # px, the drawing inside the canvas; the rest is room for the rim
RIM = 8                 # px, white rim around the large sticker
GAP_CLOSE = 2           # px, closes tiny gaps in outlines, so a tentacle's body counts as enclosed
SHADOW_OPACITY = 0.45
SHADOW_BLUR = 4         # px
SHADOW_OFFSET = 3       # px down
SMALL_CROP = (560, 70)  # px on the canvas: size of the square around the head, top offset
SMALL_RIM = 6           # px, white rim around the small sticker
SMALL_MAX = 32          # px, .ico sizes up to this use the small sticker
GLOW_GROW = 6           # px, dark glow around the white art
GLOW_BLUR = 6
GLOW_OPACITY = 0.6
STICKER_PNG_SIZE = 256
SMALL_PNG_SIZE = 32
LIGHT_PNG_SIZE = 128
ICO_SIZES = (16, 24, 32, 48, 64, 128, 256)


def magick(*args) -> None:
    """Runs ImageMagick; stops with its error output on failure."""
    subprocess.run(["magick", *map(str, args)], check=True)


def diamond_shape(art: Path, out: Path) -> None:
    """
    Draws the diamond frame, filled: the rhombus through the midpoints of the bounding box
    of the drawing's ink. The frame spans the whole drawing; only tentacles poke out of it.
    """
    box = subprocess.run(["magick", str(art), "-alpha", "extract", "-threshold", "50%",
                          "-format", "%@", "info:"],
                         capture_output=True, text=True, check=True).stdout  # WxH+X+Y
    size, x, y = box.split("+")
    w, h = (int(v) for v in size.split("x"))
    x, y = int(x), int(y)
    cx, cy = x + w // 2, y + h // 2
    magick("-size", f"{CANVAS}x{CANVAS}", "xc:black", "-fill", "white",
           "-draw", f"polygon {cx},{y} {x + w},{cy} {cx},{y + h} {x},{cy}", out)


def make_sticker(art: Path, diamond: Path, out: Path, work: Path, rim: int, shadow: bool,
                 crop: tuple[int, int] | None = None) -> None:
    """
    Puts the art on a white backing and crops it to a filled square.

    The backing is the filled diamond plus every closed shape of the drawing (tentacle
    bodies, the head), grown by the rim. Space a curled tentacle only half encloses
    outside the diamond stays transparent, so arms there get an outline, not a white patch.
    crop: (size, top) of a square around the head, cut before the final trim.
    """
    mask, layers = work / "mask.png", work / "layers.png"
    # closed shapes: grow a little so outlines close, flood the outside from a corner,
    # everything else white, the outside black, shrink back; then add the diamond and grow
    magick(art, "-alpha", "extract", "-threshold", "10%",
           "-morphology", "Dilate", f"Disk:{GAP_CLOSE}",
           "-fill", "red", "-draw", "color 0,0 floodfill",
           "-fill", "white", "+opaque", "red", "-fill", "black", "-opaque", "red",
           "-morphology", "Erode", f"Disk:{GAP_CLOSE}",
           diamond, "-compose", "Lighten", "-composite",
           "-morphology", "Dilate", f"Disk:{rim}", mask)
    magick("(", mask, "-background", "white", "-alpha", "shape", ")",
           art, "-compose", "Over", "-composite", layers)
    if shadow:
        magick("(", mask, "-background", "black", "-alpha", "shape", "-channel", "A",
               "-evaluate", "multiply", SHADOW_OPACITY, "+channel", "-blur", f"0x{SHADOW_BLUR}", ")",
               "-geometry", f"+0+{SHADOW_OFFSET}", "(", layers, ")", "+swap",
               "-compose", "DstOver", "-composite", layers)
    if crop:
        size, top = crop
        magick(layers, "-gravity", "north", "-crop", f"{size}x{size}+0+{top}", "+repage", layers)
    # trim to the content, then a transparent square around it: no padding is wasted
    magick(layers, "-trim", "+repage", "-background", "none", "-gravity", "center",
           "-extent", "%[fx:max(w,h)]x%[fx:max(w,h)]", out)


def make_icons(source: Path, work: Path) -> list[Path]:
    """Writes the four icon files into ICONS; returns their paths."""
    art, diamond = work / "art.png", work / "diamond.png"
    sticker, small = work / "sticker.png", work / "small.png"
    white, glow = work / "white.png", work / "glow.png"

    # 1. the drawing, trimmed and centred on a square canvas, and its diamond frame
    magick(f"{source}[0]", "-trim", "+repage", "-resize", f"{ART_SIZE}x{ART_SIZE}",
           "-background", "none", "-gravity", "center", "-extent", f"{CANVAS}x{CANVAS}", art)
    diamond_shape(art, diamond)

    # 2. large sticker: the whole drawing, with a soft shadow (48 px and up)
    make_sticker(art, diamond, sticker, work, RIM, shadow=True)

    # 3. small sticker: only the head and upper tentacles, which stay recognisable at
    #    16-32 px where the whole drawing turns into a grey speck
    make_sticker(art, diamond, small, work, SMALL_RIM, shadow=False, crop=SMALL_CROP)

    # 4. light: the art in white over a soft dark glow
    magick(art, "-channel", "RGB", "-negate", "+channel", white)
    magick(art, "-alpha", "extract", "-morphology", "Dilate", f"Disk:{GLOW_GROW}",
           "-blur", f"0x{GLOW_BLUR}",
           "(", "+clone", "-fill", "black", "-colorize", "100", ")", "+swap", "-alpha", "off",
           "-compose", "CopyOpacity", "-composite",
           "-channel", "A", "-evaluate", "multiply", GLOW_OPACITY, "+channel", glow)

    outputs = [ICONS / "app.png", ICONS / "app-small.png", ICONS / "app-light.png",
               ICONS / "app.ico"]
    magick(sticker, "-resize", f"{STICKER_PNG_SIZE}x{STICKER_PNG_SIZE}", outputs[0])
    magick(small, "-resize", f"{SMALL_PNG_SIZE}x{SMALL_PNG_SIZE}", outputs[1])
    magick(glow, white, "-composite", "-trim", "+repage", "-background", "none",
           "-gravity", "center", "-extent", "%[fx:max(w,h)]x%[fx:max(w,h)]",
           "-resize", f"{LIGHT_PNG_SIZE}x{LIGHT_PNG_SIZE}", outputs[2])
    # one resize per size, each from the sticker meant for it: sharper than letting the
    # .ico writer scale one image
    frames = []
    for px in ICO_SIZES:
        frame = work / f"ico{px}.png"
        magick(small if px <= SMALL_MAX else sticker, "-resize", f"{px}x{px}", frame)
        frames.append(frame)
    magick(*frames, outputs[3])
    return outputs


def main() -> int:
    parser = argparse.ArgumentParser(
        prog="python scripts/make_icons.py",
        description="Makes app.png, app-small.png, app-light.png and app.ico from the icon drawing. "
                    "Without --run, only this help is shown.",
        epilog="example:\n  python scripts/make_icons.py --run",
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument("--run", action="store_true", help="make the icon files (overwrites them)")
    parser.add_argument("--source", type=Path, default=SOURCE,
                        help="the drawing (default: resources/icons/icon.png)")
    args = parser.parse_args()
    if not args.run:
        parser.print_help()
        return 0 if len(sys.argv) == 1 else 2

    if shutil.which("magick") is None:
        print("error: ImageMagick 7 (`magick`) is not on PATH; install it from "
              "https://imagemagick.org", file=sys.stderr)
        return 1
    if not args.source.exists():
        print(f"error: {args.source} does not exist", file=sys.stderr)
        return 1

    with tempfile.TemporaryDirectory() as work:
        try:
            outputs = make_icons(args.source, Path(work))
        except subprocess.CalledProcessError as error:
            print(f"error: ImageMagick failed: {error}", file=sys.stderr)
            return 1
    print(f"made from {args.source}:")
    for path in outputs:
        print(f"  {path.relative_to(ROOT)}  ({path.stat().st_size / 1024:.0f} KB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())

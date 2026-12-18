// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// theme.h -- the app's look: stylesheet and the paths of the bundled icons.
//
// The files live in resources/ and are compiled into the app (qt_add_resources in
// src/CMakeLists.txt), so ":/..." paths work without any files next to the .exe.

#pragma once

#include <array>
#include <cstdint>

class QApplication;
class QColor;
class QIcon;

namespace theme {

// Made by scripts/make_icons.py from resources/icons/icon.png.
inline constexpr char kAppIcon[] = ":/icons/app.png";             // window, taskbar: any background
inline constexpr char kAppIconSmall[] = ":/icons/app-small.png";  // the same at 16-32 px: head only
inline constexpr char kAppIconLight[] = ":/icons/app-light.png";  // inside the app's dark UI
inline constexpr char kMinimizeIcon[] = ":/icons/minimize.svg";
inline constexpr char kMaximizeIcon[] = ":/icons/maximize.svg";
inline constexpr char kRestoreIcon[] = ":/icons/restore.svg";
inline constexpr char kCloseIcon[] = ":/icons/close.svg";
inline constexpr char kChevronLeftIcon[] = ":/icons/chevron-left.svg";
inline constexpr char kChevronRightIcon[] = ":/icons/chevron-right.svg";
inline constexpr char kPenIcon[] = ":/icons/pen.svg";
inline constexpr char kLineIcon[] = ":/icons/line.svg";
inline constexpr char kTextIcon[] = ":/icons/text.svg";
inline constexpr char kRectangleIcon[] = ":/icons/rectangle.svg";
inline constexpr char kCropIcon[] = ":/icons/crop.svg";
inline constexpr char kThinnerIcon[] = ":/icons/thinner.svg";
inline constexpr char kThickerIcon[] = ":/icons/thicker.svg";
inline constexpr char kUndoIcon[] = ":/icons/undo.svg";
inline constexpr char kCheckIcon[] = ":/icons/check.svg";

// Colours for drawing on images (keys 1-5). They end up in saved files, so they live
// here as data, not in the stylesheet.
struct MarkColor
{
    const char *name;
    std::uint32_t argb;
};
inline constexpr std::array<MarkColor, 5> kMarkColors{{
    {"Red", 0xffe5484d},
    {"Yellow", 0xfff5c542},
    {"Green", 0xff46c46e},
    {"Teal", 0xff06b4ba},
    {"White", 0xffebf4f1},
}};

/// Applies the dark stylesheet and the app icon to the whole application.
void apply(QApplication &app);

/// A small filled square in `color`, for colour buttons and menu entries.
QIcon colorSwatch(const QColor &color);

/// A dot that grows with `step` (0 to `steps` - 1), for the thickness button.
QIcon sizeDot(int step, int steps);

}  // namespace theme

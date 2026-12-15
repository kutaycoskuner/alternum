// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// theme.h -- the app's look: stylesheet and the paths of the bundled icons.
//
// The files live in resources/ and are compiled into the app (qt_add_resources in
// src/CMakeLists.txt), so ":/..." paths work without any files next to the .exe.

#pragma once

class QApplication;

namespace theme {

inline constexpr char kAppIcon[] = ":/icons/app.svg";
inline constexpr char kMinimizeIcon[] = ":/icons/minimize.svg";
inline constexpr char kMaximizeIcon[] = ":/icons/maximize.svg";
inline constexpr char kRestoreIcon[] = ":/icons/restore.svg";
inline constexpr char kCloseIcon[] = ":/icons/close.svg";
inline constexpr char kChevronLeftIcon[] = ":/icons/chevron-left.svg";
inline constexpr char kChevronRightIcon[] = ":/icons/chevron-right.svg";

/// Applies the dark stylesheet and the app icon to the whole application.
void apply(QApplication &app);

}  // namespace theme

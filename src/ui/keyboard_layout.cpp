// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// keyboard_layout.cpp -- implementation of keyboard_layout.h.

#include "ui/keyboard_layout.h"

#include <QChar>
#include <QGuiApplication>
#include <QInputMethod>
#include <QLocale>

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#ifdef Q_OS_WIN
namespace {
// Scan codes name a position on the keyboard, whatever the layout.
constexpr UINT kLeftScanCode = 0x1A;
constexpr UINT kRightScanCode = 0x1B;
constexpr UINT kSlashScanCode = 0x35;
constexpr UINT kDeadKey = 0x80000000;  // set when the key only adds an accent

Qt::Key keyAt(UINT scanCode, Qt::Key fallback)
{
    const HKL layout = GetKeyboardLayout(0);  // of this thread: the active one
    const UINT virtualKey = MapVirtualKeyExW(scanCode, MAPVK_VSC_TO_VK, layout);
    const UINT character = MapVirtualKeyExW(virtualKey, MAPVK_VK_TO_CHAR, layout);
    if (character == 0 || (character & kDeadKey))
        return fallback;
    // Qt names a letter key by its capital letter.
    return Qt::Key(QChar(char16_t(character & 0xFFFF)).toUpper().unicode());
}
}  // namespace
#endif

LayoutKeys layoutKeys()
{
    LayoutKeys keys;
#ifdef Q_OS_WIN
    keys.left = keyAt(kLeftScanCode, keys.left);
    keys.right = keyAt(kRightScanCode, keys.right);
    keys.slash = keyAt(kSlashScanCode, keys.slash);
#else
    constexpr int kGBreve = 0x011E;  // not in Qt::Key; Qt uses the character's number
    if (QGuiApplication::inputMethod()->locale().language() == QLocale::Turkish)
        keys = {Qt::Key(kGBreve), Qt::Key_Udiaeresis, Qt::Key_Period};
#endif
    return keys;
}

// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// keyboard_layout.h -- what the active keyboard layout has where a US keyboard has [ ] and /:
// on Turkish Q the letters G-breve and U-umlaut, and the full stop. Shortcuts bound to these
// keys keep their place on the keyboard, and menus show what is printed there.
//
// Windows knows this for every layout. macOS and Linux have no common way to ask, so there
// only Turkish Q is recognised, by input language; everything else counts as US.

#pragma once

#include <Qt>

struct LayoutKeys
{
    Qt::Key left = Qt::Key_BracketLeft;    // right of P
    Qt::Key right = Qt::Key_BracketRight;  // the one after it
    Qt::Key slash = Qt::Key_Slash;         // left of the right Shift
};

/// The keys at these positions now; ask again when QInputMethod::localeChanged is emitted.
/// A key that only adds an accent to the next letter can't be a shortcut: it stays as on US.
LayoutKeys layoutKeys();

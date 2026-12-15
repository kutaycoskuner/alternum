// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// file_rename.h -- checks a new file name and renames a file (F2 in the viewer); no UI
// code, so it can be tested on its own. Names follow Windows' rules on every system, so a
// file named on Linux can still be copied to Windows.

#pragma once

#include <QString>

struct RenameResult
{
    QString newPath;  // the file's path after the rename (unchanged name: the old path)
    QString error;    // why it failed, for the user; empty on success

    bool ok() const { return error.isEmpty(); }
};

/// Why `name` can't be a file name, or an empty string if it can.
QString fileNameError(const QString &name);

/// Renames the file at `path` to `newName` in the same folder. Never overwrites another
/// file; a change of upper / lower case only works on case-insensitive systems too.
RenameResult renameFile(const QString &path, const QString &newName);

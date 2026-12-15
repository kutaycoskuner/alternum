// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// file_rename.cpp -- implementation of file_rename.h.

#include "core/file_rename.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStringList>

namespace {
constexpr int kMaxNameLength = 255;  // NTFS and most Linux file systems
const QString kForbiddenCharacters = QStringLiteral("\\/:*?\"<>|");
// Device names Windows reserves, with or without an extension ("con.txt" too).
const QStringList kReservedNames = {
    "CON", "PRN", "AUX", "NUL",
    "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
    "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"};
// Step between the two renames of a case-only change.
const QString kTemporarySuffix = QStringLiteral(".alternum-rename");

QString tr(const char *text)
{
    return QCoreApplication::translate("FileRename", text);
}

/// Whether the folder holds an entry named exactly `name` (case-sensitive), so a case-only
/// rename can tell the file itself from a different file on a case-sensitive system.
bool hasExactEntry(const QDir &folder, const QString &name)
{
    const QDir::Filters all = QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot;
    return folder.entryList(all).contains(name, Qt::CaseSensitive);
}
}  // namespace

QString fileNameError(const QString &name)
{
    if (name.trimmed().isEmpty())
        return tr("The name is empty.");
    for (const QChar c : name) {
        if (kForbiddenCharacters.contains(c) || c.unicode() < 32)
            return tr("A file name can't contain any of these characters: \\ / : * ? \" < > |");
    }
    if (name.endsWith('.') || name.endsWith(' '))
        return tr("A file name can't end with a dot or a space.");
    if (name.size() > kMaxNameLength)
        return tr("The name is longer than %1 characters.").arg(kMaxNameLength);
    const QString base = name.section('.', 0, 0).trimmed();
    if (kReservedNames.contains(base, Qt::CaseInsensitive))
        return tr("\"%1\" is reserved by Windows.").arg(base);
    return {};
}

RenameResult renameFile(const QString &path, const QString &newName)
{
    const QFileInfo info(path);
    if (!info.exists())
        return {path, tr("The file no longer exists.")};
    if (const QString error = fileNameError(newName); !error.isEmpty())
        return {path, error};
    if (newName == info.fileName())
        return {path, {}};

    const QDir folder = info.dir();
    const QString target = folder.filePath(newName);
    const bool caseOnly = newName.compare(info.fileName(), Qt::CaseInsensitive) == 0;
    const bool taken = caseOnly ? hasExactEntry(folder, newName) : QFileInfo::exists(target);
    if (taken)
        return {path, tr("\"%1\" already exists in this folder.").arg(newName)};

    QFile file(path);
    if (!caseOnly) {
        if (!file.rename(target))
            return {path, tr("The file could not be renamed: %1").arg(file.errorString())};
        return {target, {}};
    }
    // Case-insensitive systems see the target as the file itself and refuse a direct
    // rename, so go through a temporary name.
    const QString step = path + kTemporarySuffix;
    if (!file.rename(step))
        return {path, tr("The file could not be renamed: %1").arg(file.errorString())};
    if (!file.rename(target)) {
        const QString reason = file.errorString();
        file.rename(path);  // back to the old name
        return {path, tr("The file could not be renamed: %1").arg(reason)};
    }
    return {target, {}};
}

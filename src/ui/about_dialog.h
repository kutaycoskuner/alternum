// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// about_dialog.h -- Help > About: app icon and name, a table of details (version, last
// update, Qt, compiler, system, license), links to the GitHub pages (source, releases,
// docs, bug report and feature request forms with the version filled in), Copy details,
// and a check for updates with a link to the release page when a newer version exists.
//
// Requires: ALTERNUM_VERSION, ALTERNUM_UPDATED and ALTERNUM_REPOSITORY, set by
// src/CMakeLists.txt from the top-level CMakeLists.txt.

#pragma once

#include <QDialog>

class QLabel;
class QPushButton;
class UpdateChecker;
struct UpdateResult;

class AboutDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AboutDialog(QWidget *parent = nullptr);

    /// Starts the update check, as the dialog's own button does.
    void checkForUpdates();

private:
    void showResult(const UpdateResult &result);

    UpdateChecker *m_checker = nullptr;  // owned by the dialog
    QLabel *m_status = nullptr;
    QPushButton *m_check = nullptr;
    QPushButton *m_download = nullptr;
    QString m_downloadUrl;
    QString m_details;  // the table as text, for Copy details
};

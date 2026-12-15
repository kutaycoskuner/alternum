// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// about_dialog.h -- Help > About: app icon, name, version, Qt version, and a check for
// updates with a link to the release page when a newer version exists.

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
};

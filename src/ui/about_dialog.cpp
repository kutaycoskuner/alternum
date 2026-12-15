// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// about_dialog.cpp -- implementation of about_dialog.h.

#include "ui/about_dialog.h"

#include "ui/theme.h"
#include "ui/update_checker.h"

#include <QDesktopServices>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

namespace {
constexpr QSize kIconSize{64, 64};
constexpr int kMinimumWidth = 360;
}  // namespace

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
    , m_checker(new UpdateChecker(this))
    , m_status(new QLabel(this))
    , m_check(new QPushButton(tr("Check for updates"), this))
    , m_download(new QPushButton(tr("Download"), this))
{
    setWindowTitle(tr("About alternum"));
    setMinimumWidth(kMinimumWidth);

    auto *icon = new QLabel(this);
    icon->setPixmap(QIcon(theme::kAppIconLight).pixmap(kIconSize, devicePixelRatioF()));
    icon->setAlignment(Qt::AlignCenter);

    auto *name = new QLabel(tr("alternum"), this);
    name->setObjectName("AboutName");
    name->setAlignment(Qt::AlignCenter);

    auto *details = new QLabel(tr("Version %1\nQt %2")
                                   .arg(UpdateChecker::currentVersion(), qVersion()),
                               this);
    details->setObjectName("AboutDetails");
    details->setAlignment(Qt::AlignCenter);

    m_status->setObjectName("UpdateStatus");
    m_status->setAlignment(Qt::AlignCenter);
    m_status->setWordWrap(true);
    m_status->hide();

    m_download->setObjectName("DownloadButton");
    m_download->hide();
    auto *close = new QPushButton(tr("Close"), this);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(m_check);
    buttons->addWidget(m_download);
    buttons->addWidget(close);
    buttons->addStretch();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(10);
    layout->addWidget(icon);
    layout->addWidget(name);
    layout->addWidget(details);
    layout->addWidget(m_status);
    layout->addSpacing(6);
    layout->addLayout(buttons);

    connect(m_check, &QPushButton::clicked, this, &AboutDialog::checkForUpdates);
    connect(m_download, &QPushButton::clicked, this,
            [this] { QDesktopServices::openUrl(QUrl(m_downloadUrl)); });
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_checker, &UpdateChecker::finished, this, &AboutDialog::showResult);
}

void AboutDialog::checkForUpdates()
{
    m_check->setEnabled(false);
    m_download->hide();
    m_status->setText(tr("Checking for updates..."));
    m_status->show();
    m_checker->check();
}

void AboutDialog::showResult(const UpdateResult &result)
{
    m_check->setEnabled(true);
    switch (result.status) {
    case UpdateResult::Status::UpToDate:
        m_status->setText(tr("You have the latest version."));
        break;
    case UpdateResult::Status::UpdateAvailable:
        m_status->setText(tr("Version %1 is available.").arg(result.latestVersion));
        m_downloadUrl = result.url;
        m_download->setVisible(!m_downloadUrl.isEmpty());
        break;
    case UpdateResult::Status::NoReleases:
        m_status->setText(tr("No releases have been published yet."));
        break;
    case UpdateResult::Status::Failed:
        m_status->setText(tr("Could not check for updates: %1").arg(result.message));
        break;
    }
}

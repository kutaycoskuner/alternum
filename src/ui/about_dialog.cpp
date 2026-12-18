// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// about_dialog.cpp -- implementation of about_dialog.h.

#include "ui/about_dialog.h"

#include "ui/theme.h"
#include "ui/update_checker.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QStringList>
#include <QSysInfo>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {
constexpr QSize kIconSize{56, 56};
constexpr int kMinimumWidth = 420;
constexpr char kRepositoryUrl[] = "https://github.com/" ALTERNUM_REPOSITORY;
constexpr char kLicense[] = "MIT";
constexpr char kLinkSeparator[] = "  ·  ";

/// The compiler this build was made with, e.g. "Clang 22.1.8".
QString compilerName()
{
#if defined(__clang__)
    return QString("Clang %1.%2.%3").arg(__clang_major__).arg(__clang_minor__).arg(__clang_patchlevel__);
#elif defined(__GNUC__)
    return QString("GCC %1.%2.%3").arg(__GNUC__).arg(__GNUC_MINOR__).arg(__GNUC_PATCHLEVEL__);
#elif defined(_MSC_VER)
    return QString("MSVC %1").arg(_MSC_VER);
#else
    return QStringLiteral("unknown");
#endif
}

/// The running Qt; also the one built against, when they differ.
QString qtVersion()
{
    const QString running = qVersion();
    if (running == QLatin1String(QT_VERSION_STR))
        return running;
    return QObject::tr("%1 (built with %2)").arg(running, QT_VERSION_STR);
}

QString systemName()
{
    return QString("%1, %2").arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture());
}

/// A page of the repository on GitHub; `path` starts with "/" or is empty.
QUrl repositoryUrl(const QString &path, const QList<std::pair<QString, QString>> &query = {})
{
    QUrl url(QString(kRepositoryUrl) + path);
    if (!query.isEmpty()) {
        QUrlQuery items;
        for (const auto &[key, value] : query)
            items.addQueryItem(key, value);
        url.setQuery(items);
    }
    return url;
}

QString linkHtml(const QUrl &url, const QString &text)
{
    return QString("<a href=\"%1\">%2</a>")
        .arg(url.toString(QUrl::FullyEncoded).toHtmlEscaped(), text.toHtmlEscaped());
}

/// Enlarges an open dialog when its content needs more room; Qt doesn't do that by itself,
/// it squeezes the content instead.
void growToFit(QDialog *dialog)
{
    if (!dialog->isVisible())
        return;  // sized when it opens
    QLayout *layout = dialog->layout();
    layout->activate();
    const QSize wanted = layout->totalSizeHint();
    const int width = std::max(dialog->width(), wanted.width());
    // The status text wraps, so the height depends on the width.
    const int height = layout->hasHeightForWidth() ? layout->totalHeightForWidth(width)
                                                   : wanted.height();
    dialog->resize(width, std::max(dialog->height(), height));
}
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

    // ---- header: icon, name, one line on what it is
    auto *icon = new QLabel(this);
    icon->setPixmap(QIcon(theme::kAppIconLight).pixmap(kIconSize, devicePixelRatioF()));
    auto *name = new QLabel(tr("alternum"), this);
    name->setObjectName("AboutName");
    auto *tagline = new QLabel(tr("A fast, minimal image viewer"), this);
    tagline->setObjectName("AboutTagline");
    auto *titles = new QVBoxLayout;
    titles->setSpacing(2);
    titles->addStretch();
    titles->addWidget(name);
    titles->addWidget(tagline);
    titles->addStretch();
    auto *header = new QHBoxLayout;
    header->setSpacing(14);
    header->addWidget(icon);
    header->addLayout(titles, 1);

    // ---- details: one row per fact; the same list feeds "Copy details"
    const QString version = UpdateChecker::currentVersion();
    const QString environment = tr("Qt %1, %2, %3").arg(qtVersion(), compilerName(), systemName());
    const QList<std::pair<QString, QString>> rows = {
        {tr("Version"), version},
        {tr("Last update"), QStringLiteral(ALTERNUM_UPDATED)},
        {tr("Qt"), qtVersion()},
        {tr("Compiler"), compilerName()},
        {tr("System"), systemName()},
        {tr("License"), kLicense},
    };
    auto *table = new QGridLayout;
    table->setHorizontalSpacing(18);
    table->setVerticalSpacing(6);
    QStringList details{tr("alternum %1").arg(version)};
    for (int row = 0; row < rows.size(); ++row) {
        auto *key = new QLabel(rows[row].first, this);
        key->setObjectName("AboutKey");
        auto *value = new QLabel(rows[row].second, this);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        table->addWidget(key, row, 0, Qt::AlignLeft | Qt::AlignTop);
        table->addWidget(value, row, 1);
        details << QString("%1: %2").arg(rows[row].first, rows[row].second);
    }
    table->setColumnStretch(1, 1);
    m_details = details.join('\n');

    // ---- links: GitHub pages; a bug report opens the form with version and system filled in
    const QList<std::pair<QString, QUrl>> links = {
        {tr("Source code"), repositoryUrl({})},
        {tr("Releases"), repositoryUrl("/releases")},
        {tr("Documentation"), repositoryUrl("/blob/main/docs/building.md")},
        {tr("Report a bug"), repositoryUrl("/issues/new", {{"template", "bug_report.yml"},
                                                           {"version", version},
                                                           {"environment", environment}})},
        {tr("Request a feature"), repositoryUrl("/issues/new", {{"template", "feature_request.yml"},
                                                                {"version", version}})},
    };
    QStringList linkParts;
    for (const auto &[text, url] : links)
        linkParts << linkHtml(url, text);
    // two lines: where things are, then where to write to
    auto *linkLabel = new QLabel(linkParts.mid(0, 3).join(kLinkSeparator) + "<br>"
                                     + linkParts.mid(3).join(kLinkSeparator),
                                 this);
    linkLabel->setObjectName("AboutLinks");
    linkLabel->setTextFormat(Qt::RichText);
    linkLabel->setOpenExternalLinks(true);

    m_status->setObjectName("UpdateStatus");
    m_status->setWordWrap(true);
    m_status->hide();

    // ---- buttons
    auto *copy = new QPushButton(tr("Copy details"), this);
    m_download->setObjectName("DownloadButton");
    m_download->hide();
    auto *close = new QPushButton(tr("Close"), this);
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(copy);
    buttons->addStretch();
    buttons->addWidget(m_check);
    buttons->addWidget(m_download);
    buttons->addWidget(close);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 22, 24, 20);
    layout->setSpacing(16);
    layout->addLayout(header);
    layout->addLayout(table);
    layout->addWidget(linkLabel);
    layout->addWidget(m_status);
    layout->addLayout(buttons);

    connect(copy, &QPushButton::clicked, this,
            [this] { QGuiApplication::clipboard()->setText(m_details); });
    connect(m_check, &QPushButton::clicked, this, &AboutDialog::checkForUpdates);
    connect(m_download, &QPushButton::clicked, this,
            [this] { QDesktopServices::openUrl(QUrl(m_downloadUrl)); });
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_checker, &UpdateChecker::finished, this, &AboutDialog::showResult);
    close->setDefault(true);
}

void AboutDialog::checkForUpdates()
{
    m_check->setEnabled(false);
    m_check->show();
    m_download->hide();
    m_status->setText(tr("Checking for updates..."));
    m_status->show();
    growToFit(this);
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
        // Download takes the place of the check, so the button row never gets wider.
        m_download->setVisible(!m_downloadUrl.isEmpty());
        m_check->setVisible(m_downloadUrl.isEmpty());
        break;
    case UpdateResult::Status::NoReleases:
        m_status->setText(tr("No releases have been published yet."));
        break;
    case UpdateResult::Status::Failed:
        m_status->setText(tr("Could not check for updates: %1").arg(result.message));
        break;
    }
    growToFit(this);
}

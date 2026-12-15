// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// search_popup.cpp -- implementation of search_popup.h.

#include "ui/search_popup.h"

#include "core/name_search.h"

#include <QApplication>
#include <QButtonGroup>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

namespace {
constexpr int kMaxVisibleRows = 10;  // more results scroll
constexpr int kPathRole = Qt::UserRole;
}  // namespace

SearchPopup::SearchPopup(QWidget *parent)
    : QFrame(parent)
    , m_query(new QLineEdit(this))
    , m_results(new QListWidget(this))
{
    setObjectName("SearchPopup");
    hide();

    auto *byName = new QToolButton(this);
    byName->setText(tr("Name"));
    byName->setCheckable(true);
    byName->setChecked(true);
    auto *bySimilarity = new QToolButton(this);
    bySimilarity->setText(tr("Similar images"));
    bySimilarity->setCheckable(true);
    bySimilarity->setEnabled(false);
    bySimilarity->setToolTip(tr("Coming later"));
    auto *modes = new QButtonGroup(this);
    modes->addButton(byName);
    modes->addButton(bySimilarity);
    for (QToolButton *button : {byName, bySimilarity})
        button->setFocusPolicy(Qt::NoFocus);

    m_query->setPlaceholderText(tr("Search images in this folder by name"));
    m_query->setClearButtonEnabled(true);
    m_query->installEventFilter(this);

    m_results->setFocusPolicy(Qt::NoFocus);  // typing stays in the field
    m_results->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_results->setUniformItemSizes(true);

    auto *tabs = new QHBoxLayout;
    tabs->setSpacing(4);
    tabs->addWidget(byName);
    tabs->addWidget(bySimilarity);
    tabs->addStretch();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 6, 8, 8);
    layout->setSpacing(6);
    layout->addLayout(tabs);
    layout->addWidget(m_query);
    layout->addWidget(m_results);

    connect(m_query, &QLineEdit::textChanged, this, &SearchPopup::updateResults);
    connect(m_results, &QListWidget::itemClicked, this, &SearchPopup::choose);
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget *, QWidget *now) {
        if (isVisible() && (!now || !isAncestorOf(now)))
            hide();
    });
}

void SearchPopup::open(const QStringList &images)
{
    m_images = images;
    m_query->clear();
    updateResults();
    show();
    raise();
    m_query->setFocus();
}

bool SearchPopup::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_query && event->type() == QEvent::KeyPress) {
        switch (static_cast<QKeyEvent *>(event)->key()) {
        case Qt::Key_Down:
            moveSelection(+1);
            return true;
        case Qt::Key_Up:
            moveSelection(-1);
            return true;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            choose(m_results->currentItem());
            return true;
        case Qt::Key_Escape:
            hide();
            return true;
        default:
            break;
        }
    }
    return QFrame::eventFilter(watched, event);
}

void SearchPopup::updateResults()
{
    m_results->clear();
    for (const QString &path : searchByName(m_images, m_query->text())) {
        auto *item = new QListWidgetItem(QFileInfo(path).fileName(), m_results);
        item->setData(kPathRole, path);
        item->setToolTip(path);
    }
    if (m_results->count() == 0) {
        // A row without a path: shown, but neither selectable nor openable.
        auto *empty = new QListWidgetItem(tr("No images match"), m_results);
        empty->setFlags(Qt::NoItemFlags);
    } else {
        m_results->setCurrentRow(0);
    }

    const int rows = std::min(m_results->count(), kMaxVisibleRows);
    m_results->setFixedHeight(rows * m_results->sizeHintForRow(0) + 2 * m_results->frameWidth());
    adjustSize();
}

void SearchPopup::moveSelection(int step)
{
    const int count = m_results->count();
    if (count == 0 || !(m_results->item(0)->flags() & Qt::ItemIsEnabled))
        return;
    m_results->setCurrentRow(std::clamp(m_results->currentRow() + step, 0, count - 1));
}

void SearchPopup::choose(QListWidgetItem *item)
{
    if (!item)
        return;
    const QString path = item->data(kPathRole).toString();
    if (path.isEmpty())
        return;
    hide();
    emit imageChosen(path);
}

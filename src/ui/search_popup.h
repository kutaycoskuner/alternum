// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// search_popup.h -- the Ctrl+K search: a field and a result list that drop down below the
// title bar, like VS Code's quick open. Mode tabs "Name" (works now) and "Similar images"
// (shown disabled until that search exists).
//
// Keys while typing: Up / Down move through the results, Enter opens, Esc closes. The popup
// also closes when the focus moves elsewhere.

#pragma once

#include <QFrame>
#include <QStringList>

class QLineEdit;
class QListWidget;
class QListWidgetItem;

class SearchPopup : public QFrame
{
    Q_OBJECT

public:
    explicit SearchPopup(QWidget *parent);

    /// Shows the popup with an empty query over `images` and puts the cursor in the field.
    void open(const QStringList &images);

signals:
    void imageChosen(const QString &path);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void updateResults();
    void moveSelection(int step);
    void choose(QListWidgetItem *item);

    QStringList m_images;
    QLineEdit *m_query = nullptr;
    QListWidget *m_results = nullptr;
};

// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// test_image_edit.cpp -- tests of core/image_edit.h: crop rectangles, drawn pixels, undo,
// rotation of the result, and names for edited copies (in a temporary folder).

#include "core/image_edit.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class TestImageEdit : public QObject
{
    Q_OBJECT

private slots:
    void cropRectIsClampedAndNormalized();
    void cropRectRejectsTinySelections();
    void markWidthGrowsWithTheImage();
    void rectangleIsDrawnOnItsEdge();
    void lineIsDrawnAlongItsPoints();
    void undoRemovesTheLastMark();
    void cropKeepsMarksAndCanBeUndone();
    void cropOfTheWholeImageDoesNothing();
    void resultIsRotated();
    void revertDropsEverything();
    void copyPathSkipsTakenNames();

private:
    static QImage white(int width, int height);
    static Mark mark(Mark::Kind kind, QList<QPointF> points);
};

QImage TestImageEdit::white(int width, int height)
{
    QImage image(width, height, QImage::Format_RGB32);
    image.fill(Qt::white);
    return image;
}

Mark TestImageEdit::mark(Mark::Kind kind, QList<QPointF> points)
{
    return {kind, std::move(points), QColor(Qt::red), 2};
}

void TestImageEdit::cropRectIsClampedAndNormalized()
{
    // dragged from bottom right to beyond the top left corner
    QCOMPARE(cropRect(QRectF(QPointF(30, 20), QPointF(-5, -5)), QSize(100, 50)),
             QRect(0, 0, 30, 20));
    QCOMPARE(cropRect(QRectF(80, 40, 50, 50), QSize(100, 50)), QRect(80, 40, 20, 10));
}

void TestImageEdit::cropRectRejectsTinySelections()
{
    QVERIFY(cropRect(QRectF(10, 10, 1, 30), QSize(100, 100)).isEmpty());
    QVERIFY(cropRect(QRectF(200, 200, 30, 30), QSize(100, 100)).isEmpty());  // outside
}

void TestImageEdit::markWidthGrowsWithTheImage()
{
    QCOMPARE(markWidth(QSize(100, 50)), 2.0);  // the minimum
    QCOMPARE(markWidth(QSize(3000, 2000)), 10.0);
}

void TestImageEdit::rectangleIsDrawnOnItsEdge()
{
    const QImage out = drawMarks(white(40, 40), {mark(Mark::Kind::Rectangle, {{10, 10}, {30, 30}})});
    QCOMPARE(QColor(out.pixel(20, 10)), QColor(Qt::red));  // top edge
    QCOMPARE(QColor(out.pixel(30, 20)), QColor(Qt::red));  // right edge
    QCOMPARE(QColor(out.pixel(20, 20)), QColor(Qt::white));  // inside stays empty
}

void TestImageEdit::lineIsDrawnAlongItsPoints()
{
    const QImage out = drawMarks(white(40, 40), {mark(Mark::Kind::Line, {{5, 20}, {35, 20}})});
    QCOMPARE(QColor(out.pixel(20, 20)), QColor(Qt::red));
    QCOMPARE(QColor(out.pixel(20, 30)), QColor(Qt::white));
}

void TestImageEdit::undoRemovesTheLastMark()
{
    ImageEdits edits;
    edits.reset(white(40, 40));
    QVERIFY(!edits.isModified());
    edits.addMark(mark(Mark::Kind::Line, {{5, 5}, {30, 30}}));
    QVERIFY(edits.isModified());
    QVERIFY(edits.undo());
    QVERIFY(!edits.isModified());
    QVERIFY(!edits.undo());  // nothing left
}

void TestImageEdit::cropKeepsMarksAndCanBeUndone()
{
    ImageEdits edits;
    edits.reset(white(40, 40));
    edits.addMark(mark(Mark::Kind::Line, {{0, 15}, {40, 15}}));
    QVERIFY(edits.crop(QRect(10, 10, 20, 10)));
    QCOMPARE(edits.image().size(), QSize(20, 10));
    QVERIFY(edits.marks().isEmpty());                          // drawn into the image ...
    QCOMPARE(QColor(edits.image().pixel(5, 5)), QColor(Qt::red));  // ... at y 15 - 10
    QVERIFY(edits.undo());
    QCOMPARE(edits.image().size(), QSize(40, 40));
    QCOMPARE(edits.marks().size(), 1);                         // the line is separate again
}

void TestImageEdit::cropOfTheWholeImageDoesNothing()
{
    ImageEdits edits;
    edits.reset(white(40, 40));
    QVERIFY(!edits.crop(QRect(0, 0, 40, 40)));
    QVERIFY(!edits.isModified());
}

void TestImageEdit::resultIsRotated()
{
    ImageEdits edits;
    edits.reset(white(40, 20));
    QCOMPARE(edits.result(90).size(), QSize(20, 40));
    QCOMPARE(edits.result(180).size(), QSize(40, 20));
}

void TestImageEdit::revertDropsEverything()
{
    ImageEdits edits;
    edits.reset(white(40, 40));
    edits.addMark(mark(Mark::Kind::Line, {{5, 5}}));
    edits.crop(QRect(0, 0, 10, 10));
    edits.revert();
    QVERIFY(!edits.isModified());
    QVERIFY(!edits.canUndo());
    QCOMPARE(edits.image().size(), QSize(40, 40));
}

void TestImageEdit::copyPathSkipsTakenNames()
{
    QTemporaryDir dir;
    const QString original = dir.filePath("photo.jpg");
    QCOMPARE(editedCopyPath(original, "jpg"), dir.filePath("photo-edited.jpg"));
    QFile taken(dir.filePath("photo-edited.jpg"));
    QVERIFY(taken.open(QIODevice::WriteOnly));
    taken.close();
    QCOMPARE(editedCopyPath(original, "jpg"), dir.filePath("photo-edited-2.jpg"));
    QCOMPARE(editedCopyPath(original, "png"), dir.filePath("photo-edited.png"));
}

QTEST_GUILESS_MAIN(TestImageEdit)
#include "test_image_edit.moc"

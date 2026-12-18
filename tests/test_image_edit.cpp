// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// test_image_edit.cpp -- tests of core/image_edit.h: crop rectangles, drawn pixels, texts,
// straight lines, undo, rotation of the result, and names for edited copies (in a temporary
// folder). Needs QTEST_MAIN, not the guiless one: texts load fonts.

#include "core/image_edit.h"

#include <QFile>
#include <QFontDatabase>
#include <QTemporaryDir>
#include <QTest>

class TestImageEdit : public QObject
{
    Q_OBJECT

private slots:
    void cropRectIsClampedAndNormalized();
    void cropRectRejectsTinySelections();
    void markWidthGrowsWithTheImage();
    void sizeStepsScaleWidthAndText();
    void rectangleIsDrawnOnItsEdge();
    void lineIsDrawnAlongItsPoints();
    void snapFindsTheClosestDirection();
    void textSizeGrowsWithTheImage();
    void textIsFilledBelowItsCorner();
    void textFollowsLinesAndAngle();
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

void TestImageEdit::sizeStepsScaleWidthAndText()
{
    const QSize size(3000, 2000);
    QCOMPARE(kSizeSteps.at(kNormalSizeStep), 1.0);
    QCOMPARE(markWidth(size, kNormalSizeStep), markWidth(size));
    for (int step = 1; step < int(kSizeSteps.size()); ++step) {
        QVERIFY(markWidth(size, step) > markWidth(size, step - 1));
        QVERIFY(defaultTextSize(size, step) > defaultTextSize(size, step - 1));
    }
    QCOMPARE(markWidth(size, int(kSizeSteps.size()) - 1), 80.0);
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

void TestImageEdit::snapFindsTheClosestDirection()
{
    const QPointF from(10, 10);
    QCOMPARE(snapToAngle(from, {30, 12}), QPointF(30, 10));  // horizontal
    QCOMPARE(snapToAngle(from, {2, 11}), QPointF(2, 10));    // horizontal, to the left
    QCOMPARE(snapToAngle(from, {12, 40}), QPointF(10, 40));  // vertical
    QCOMPARE(snapToAngle(from, {30, 28}), QPointF(29, 29));  // 45 degrees
    // 28 degrees becomes 30, 13 becomes 15 (tan 30 = 0.5774, tan 15 = 0.2679)
    const QPointF thirty = snapToAngle(from, {110, 63}) - from;
    QVERIFY(qAbs(thirty.y() / thirty.x() - 0.5774) < 0.001);
    const QPointF fifteen = snapToAngle(from, {110, 33}) - from;
    QVERIFY(qAbs(fifteen.y() / fifteen.x() - 0.2679) < 0.001);
    QCOMPARE(snapToAngle(from, from), from);
}

void TestImageEdit::textSizeGrowsWithTheImage()
{
    QCOMPARE(defaultTextSize(QSize(100, 50)), 16.0);  // the minimum
    QCOMPARE(defaultTextSize(QSize(3000, 4000)), 100.0);
}

void TestImageEdit::textIsFilledBelowItsCorner()
{
    if (QFontDatabase::families().isEmpty())
        QSKIP("no fonts on this system");
    Mark text = mark(Mark::Kind::Text, {{20, 20}});
    text.text = "HH";
    text.textSize = 40;
    const QImage out = drawMarks(white(200, 100), {text});
    int red = 0;
    for (int y = 0; y < out.height(); ++y) {
        for (int x = 0; x < out.width(); ++x) {
            if (QColor(out.pixel(x, y)) != QColor(Qt::red))
                continue;
            ++red;
            QVERIFY(x >= 18 && y >= 18);  // 2 px for letters that reach over their box
        }
    }
    QVERIFY(red > 100);
}

void TestImageEdit::textFollowsLinesAndAngle()
{
    if (QFontDatabase::families().isEmpty())
        QSKIP("no fonts on this system");
    Mark text = mark(Mark::Kind::Text, {{50, 50}});
    text.text = "HHHH";
    text.textSize = 20;
    const QRectF one = markPath(text).boundingRect();
    QVERIFY(one.width() > one.height());
    text.angle = -90;  // reads upwards: as tall as it was wide, above its point
    const QRectF turned = markPath(text).boundingRect();
    QVERIFY(turned.height() > turned.width());
    QVERIFY(turned.bottom() <= 52);
    text.angle = 0;
    text.text = "HHHH\nHHHH";
    QVERIFY(markPath(text).boundingRect().height() > 2 * one.height());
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

QTEST_MAIN(TestImageEdit)
#include "test_image_edit.moc"

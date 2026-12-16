// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-16
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// main.cpp -- starts the alternum image viewer.
//
// Run: alternum [image]
//
// macOS doesn't pass files from Finder (Open With, double-click) on the command line but
// as a QFileOpenEvent to the running app; FileOpenHandler turns those into openImage().
// On Windows and Linux the event never comes, so the handler costs nothing there.

#include "ui/main_window.h"
#include "ui/theme.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QFileOpenEvent>

namespace {
/// Opens the files macOS sends as QFileOpenEvent in the window.
class FileOpenHandler : public QObject
{
public:
    explicit FileOpenHandler(MainWindow *window) : QObject(window), m_window(window) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::FileOpen) {
            m_window->openImage(static_cast<QFileOpenEvent *>(event)->file());
            return true;
        }
        return QObject::eventFilter(watched, event);
    }

private:
    MainWindow *m_window;
};
}  // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("alternum");
    QApplication::setApplicationVersion(ALTERNUM_VERSION);

    QCommandLineParser parser;
    parser.setApplicationDescription("Image viewer");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("image", "Image file to open.", "[image]");
    parser.process(app);

    theme::apply(app);

    MainWindow window;
    // The handler belongs to the window, so it goes before the window does.
    app.installEventFilter(new FileOpenHandler(&window));
    window.show();
    if (const QStringList files = parser.positionalArguments(); !files.isEmpty())
        window.openImage(files.first());

    return app.exec();
}

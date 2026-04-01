#include "app/TrackerApp.h"
#include "window/TrackerWindow.h"

#include <QCommandLineParser>
#include <QDir>

int main(int argc, char *argv[])
{
    TrackerApp app(argc, argv);

    QCommandLineParser parser;
    parser.setApplicationDescription("Tracker-Qt — Spatial File Manager");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("path", "Directory to open", "[path]");
    parser.process(app);

    const QStringList args = parser.positionalArguments();
    QString path = args.isEmpty() ? QDir::homePath() : args.first();

    app.openWindow(path);

    return app.exec();
}

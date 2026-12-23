#include "ui/MainWindow.h"
#include "ui/Theme.h"
#include "core/ProcessTableModel.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QPixmap>
#include <QStyleFactory>
#include <QThread>

#include <cstdio>

namespace {

void waitMs(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(5);
    }
}

int columnFromName(const QString &name)
{
    const QString n = name.trimmed().toLower();
    using M = procpilot::ProcessTableModel;
    if (n == QLatin1String("pid")) return M::PidColumn;
    if (n == QLatin1String("name")) return M::NameColumn;
    if (n == QLatin1String("cpu") || n == QLatin1String("cpu%")) return M::CpuColumn;
    if (n == QLatin1String("memory") || n == QLatin1String("mem")) return M::MemoryColumn;
    if (n == QLatin1String("threads")) return M::ThreadsColumn;
    if (n == QLatin1String("status")) return M::StatusColumn;
    if (n == QLatin1String("user")) return M::UserColumn;
    if (n == QLatin1String("path")) return M::PathColumn;
    return -1;
}

} // namespace

int main(int argc, char *argv[])
{
    bool wantsOffscreen = false;
    bool wantsScreenshot = false;
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QLatin1String("--offscreen")) {
            wantsOffscreen = true;
        }
        if (arg == QLatin1String("--screenshot") || arg.startsWith(QLatin1String("--screenshot="))) {
            wantsScreenshot = true;
        }
    }
    if (wantsOffscreen && qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }
#ifdef Q_OS_WIN
    // The offscreen plugin on Windows has no system font database; point it at
    // the system font directory so text renders instead of placeholder boxes.
    if (wantsOffscreen && qEnvironmentVariableIsEmpty("QT_QPA_FONTDIR")) {
        const QString fontsDir = QStringLiteral("C:/Windows/Fonts");
        if (QDir(fontsDir).exists()) {
            qputenv("QT_QPA_FONTDIR", QDir::toNativeSeparators(fontsDir).toLocal8Bit());
        }
    }
#endif
    Q_UNUSED(wantsScreenshot);

    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("ProcPilot"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0.0"));
    QCoreApplication::setOrganizationName(QStringLiteral("issamdbg"));
    QApplication::setWindowIcon(procpilot::theme::appIcon());
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QApplication::setPalette(procpilot::theme::darkPalette());
    app.setStyleSheet(procpilot::theme::styleSheet());

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("ProcPilot — process manager with PID search, filters, details, process control and export."));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption demoOption(
        QStringLiteral("demo"),
        QStringLiteral("Use the synthetic demo dataset instead of real processes."));
    const QCommandLineOption realOption(
        QStringLiteral("real"),
        QStringLiteral("With --screenshot, capture real processes instead of the demo dataset."));
    const QCommandLineOption screenshotOption(
        QStringLiteral("screenshot"),
        QStringLiteral("Render the main window to <path> (PNG), then exit. Implies --demo unless --real is given."),
        QStringLiteral("path"));
    const QCommandLineOption offscreenOption(
        QStringLiteral("offscreen"),
        QStringLiteral("Use the offscreen platform plugin (for headless rendering)."));
    const QCommandLineOption queryOption(
        QStringLiteral("query"),
        QStringLiteral("Initial search query (e.g. \"pid:6210\" or \"name:chrome*\")."),
        QStringLiteral("query"));
    const QCommandLineOption scopeOption(
        QStringLiteral("scope"),
        QStringLiteral("Initial scope filter: all, user or system."),
        QStringLiteral("scope"));
    const QCommandLineOption statusOption(
        QStringLiteral("status"),
        QStringLiteral("Initial status filter: any, running, sleeping, suspended, zombie, idle or unknown."),
        QStringLiteral("status"));
    const QCommandLineOption selectOption(
        QStringLiteral("select-pid"),
        QStringLiteral("Select the row with this PID after startup."),
        QStringLiteral("pid"));
    const QCommandLineOption sortOption(
        QStringLiteral("sort"),
        QStringLiteral("Initial sort as <column>:<asc|desc> (pid, name, cpu, memory, threads, status, user, path)."),
        QStringLiteral("spec"));

    parser.addOptions({demoOption, realOption, screenshotOption, offscreenOption, queryOption,
                       scopeOption, statusOption, selectOption, sortOption});
    parser.process(app);

    const bool screenshot = parser.isSet(screenshotOption);
    const bool demoMode = parser.isSet(demoOption) || (screenshot && !parser.isSet(realOption));

    procpilot::MainWindow window(demoMode);
    if (screenshot) {
        window.setAutoRefreshEnabled(false);
    }

    if (parser.isSet(queryOption)) {
        window.applyQuery(parser.value(queryOption));
    }

    if (parser.isSet(scopeOption)) {
        const QString scope = parser.value(scopeOption).trimmed().toLower();
        if (scope == QLatin1String("user") || scope == QLatin1String("1")) {
            window.applyScope(1);
        } else if (scope == QLatin1String("system") || scope == QLatin1String("2")) {
            window.applyScope(2);
        } else {
            window.applyScope(0);
        }
    }

    if (parser.isSet(statusOption)) {
        static const QStringList statusNames = {
            QStringLiteral("any"), QStringLiteral("running"), QStringLiteral("sleeping"),
            QStringLiteral("suspended"), QStringLiteral("zombie"), QStringLiteral("idle"),
            QStringLiteral("unknown")};
        const int statusIndex = statusNames.indexOf(parser.value(statusOption).trimmed().toLower());
        if (statusIndex >= 0) {
            window.applyStatus(statusIndex);
        }
    }

    if (parser.isSet(sortOption)) {
        const QStringList parts = parser.value(sortOption).split(QLatin1Char(':'), Qt::SkipEmptyParts);
        const int column = columnFromName(parts.value(0));
        Qt::SortOrder order = Qt::AscendingOrder;
        if (parts.size() > 1) {
            const QString direction = parts.value(1).trimmed().toLower();
            if (direction == QLatin1String("desc") || direction == QLatin1String("descending")) {
                order = Qt::DescendingOrder;
            }
        }
        if (column >= 0) {
            window.applySort(column, order);
        }
    }

    qint64 selectPid = 0;
    if (parser.isSet(selectOption)) {
        bool ok = false;
        const qint64 value = parser.value(selectOption).toLongLong(&ok);
        if (ok && value > 0) {
            selectPid = value;
        }
    }

    window.show();

    if (!screenshot) {
        if (selectPid > 0) {
            window.selectPid(selectPid, true);
        }
        return app.exec();
    }

    // Automated screenshot: take a second sample so CPU percentages are populated.
    waitMs(150);
    window.refreshNow();
    waitMs(450);
    window.refreshNow();
    if (selectPid > 0) {
        window.selectPid(selectPid, true);
    }
    waitMs(150);

    const QString path = parser.value(screenshotOption);
    const QString absolutePath = QFileInfo(path).absoluteFilePath();
    QDir().mkpath(QFileInfo(absolutePath).absolutePath());

    const QPixmap pixmap = window.grab();
    if (pixmap.isNull() || !pixmap.save(path, "PNG")) {
        std::fprintf(stderr, "ProcPilot: failed to save screenshot to %s\n", qPrintable(path));
        return 1;
    }
    std::fprintf(stderr, "ProcPilot: screenshot saved to %s (%dx%d)\n",
                 qPrintable(path), pixmap.width(), pixmap.height());
    return 0;
}

#include "Format.h"

#include <QDateTime>

namespace procpilot {

QString formatBytes(quint64 bytes)
{
    if (bytes < 1024) {
        return QStringLiteral("%1 B").arg(bytes);
    }

    static const char *const units[] = {"KB", "MB", "GB", "TB", "PB"};
    double value = static_cast<double>(bytes) / 1024.0;
    int unit = 0;
    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }
    return QStringLiteral("%1 %2").arg(QString::number(value, 'f', 1), QString::fromLatin1(units[unit]));
}

QString formatDuration(qint64 totalSeconds)
{
    if (totalSeconds < 0) {
        totalSeconds = 0;
    }

    const qint64 days = totalSeconds / 86400;
    const qint64 hours = (totalSeconds % 86400) / 3600;
    const qint64 minutes = (totalSeconds % 3600) / 60;
    const qint64 seconds = totalSeconds % 60;

    if (days > 0) {
        return QStringLiteral("%1d %2h %3m")
            .arg(days)
            .arg(hours, 2, 10, QLatin1Char('0'))
            .arg(minutes, 2, 10, QLatin1Char('0'));
    }
    if (hours > 0) {
        return QStringLiteral("%1h %2m")
            .arg(hours)
            .arg(minutes, 2, 10, QLatin1Char('0'));
    }
    if (minutes > 0) {
        return QStringLiteral("%1m %2s")
            .arg(minutes)
            .arg(seconds, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1s").arg(seconds);
}

QString formatPercent(double value, int decimals)
{
    if (value < 0.0) {
        value = 0.0;
    }
    return QStringLiteral("%1 %").arg(QString::number(value, 'f', decimals));
}

QString formatStartTime(qint64 epochSecs)
{
    if (epochSecs <= 0) {
        return QStringLiteral("—");
    }
    return QDateTime::fromSecsSinceEpoch(epochSecs).toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}

} // namespace procpilot

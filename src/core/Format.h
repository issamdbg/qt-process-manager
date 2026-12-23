#pragma once

#include <QString>
#include <QtGlobal>

namespace procpilot {

/** 1536 -> "1.5 KB", 1048576 -> "1.0 MB" (binary units, one decimal). */
QString formatBytes(quint64 bytes);

/** 45 -> "45s", 125 -> "2m 05s", 90061 -> "1d 01h 01m". */
QString formatDuration(qint64 totalSeconds);

/** 4.234 -> "4.2 %" (locale-independent, space before %). */
QString formatPercent(double value, int decimals = 1);

/** Unix epoch seconds -> local "yyyy-MM-dd HH:mm:ss" or "—" when unknown. */
QString formatStartTime(qint64 epochSecs);

} // namespace procpilot

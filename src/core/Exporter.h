#pragma once

#include "ProcessInfo.h"

#include <QList>
#include <QString>

namespace procpilot {

/** Serialises process snapshots to CSV and JSON (no external dependencies). */
class Exporter {
public:
    static QString toCsv(const QList<ProcessInfo> &rows);
    static QString toJson(const QList<ProcessInfo> &rows);

private:
    static QString csvField(const QString &value);
};

} // namespace procpilot

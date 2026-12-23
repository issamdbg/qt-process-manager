#include "Exporter.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>

namespace procpilot {
namespace {

QString isoStartTime(qint64 epochSecs)
{
    if (epochSecs <= 0) {
        return {};
    }
    return QDateTime::fromSecsSinceEpoch(epochSecs).toUTC().toString(Qt::ISODate);
}

} // namespace

QString Exporter::csvField(const QString &value)
{
    if (value.contains(QLatin1Char(',')) || value.contains(QLatin1Char('"'))
        || value.contains(QLatin1Char('\n')) || value.contains(QLatin1Char('\r'))) {
        QString escaped = value;
        escaped.replace(QLatin1Char('"'), QLatin1String("\"\""));
        return QLatin1Char('"') + escaped + QLatin1Char('"');
    }
    return value;
}

QString Exporter::toCsv(const QList<ProcessInfo> &rows)
{
    QStringList lines;
    lines.reserve(rows.size() + 1);
    lines << QStringLiteral("pid,ppid,name,user,status,priority,threads,cpu_percent,memory_bytes,"
                            "virtual_bytes,io_read_bytes,io_write_bytes,started_at,path,command_line");

    for (const ProcessInfo &p : rows) {
        QStringList fields;
        fields.reserve(15);
        fields << QString::number(p.pid)
               << QString::number(p.ppid)
               << csvField(p.name)
               << csvField(p.user)
               << csvField(statusToString(p.status))
               << csvField(p.priority)
               << QString::number(p.threads)
               << QString::number(p.cpuPercent, 'f', 2)
               << QString::number(p.memoryBytes)
               << QString::number(p.virtualBytes)
               << QString::number(p.ioReadBytes)
               << QString::number(p.ioWriteBytes)
               << isoStartTime(p.startEpochSecs)
               << csvField(p.path)
               << csvField(p.commandLine);
        lines << fields.join(QLatin1Char(','));
    }

    return lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
}

QString Exporter::toJson(const QList<ProcessInfo> &rows)
{
    QJsonArray processes;
    for (const ProcessInfo &p : rows) {
        QJsonObject object;
        object.insert(QStringLiteral("pid"), p.pid);
        object.insert(QStringLiteral("ppid"), p.ppid);
        object.insert(QStringLiteral("name"), p.name);
        object.insert(QStringLiteral("user"), p.user);
        object.insert(QStringLiteral("status"), statusToString(p.status));
        object.insert(QStringLiteral("priority"), p.priority);
        object.insert(QStringLiteral("threads"), p.threads);
        object.insert(QStringLiteral("cpuPercent"), qRound(p.cpuPercent * 100.0) / 100.0);
        object.insert(QStringLiteral("memoryBytes"), static_cast<qint64>(p.memoryBytes));
        object.insert(QStringLiteral("virtualBytes"), static_cast<qint64>(p.virtualBytes));
        object.insert(QStringLiteral("ioReadBytes"), static_cast<qint64>(p.ioReadBytes));
        object.insert(QStringLiteral("ioWriteBytes"), static_cast<qint64>(p.ioWriteBytes));
        object.insert(QStringLiteral("startedAt"), isoStartTime(p.startEpochSecs));
        object.insert(QStringLiteral("startEpochSecs"), p.startEpochSecs);
        object.insert(QStringLiteral("path"), p.path);
        object.insert(QStringLiteral("commandLine"), p.commandLine);
        object.insert(QStringLiteral("system"), p.system);
        processes.append(object);
    }

    QJsonObject root;
    root.insert(QStringLiteral("generatedAt"),
                QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    root.insert(QStringLiteral("count"), processes.size());
    root.insert(QStringLiteral("processes"), processes);

    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

} // namespace procpilot

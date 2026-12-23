#pragma once

#include <QDateTime>
#include <QList>
#include <QString>
#include <Qt>

namespace procpilot {

enum class ProcessStatus {
    Running,
    Sleeping,
    Suspended,
    Zombie,
    Idle,
    Unknown,
};

inline QString statusToString(ProcessStatus status)
{
    switch (status) {
    case ProcessStatus::Running:   return QStringLiteral("Running");
    case ProcessStatus::Sleeping:  return QStringLiteral("Sleeping");
    case ProcessStatus::Suspended: return QStringLiteral("Suspended");
    case ProcessStatus::Zombie:    return QStringLiteral("Zombie");
    case ProcessStatus::Idle:      return QStringLiteral("Idle");
    case ProcessStatus::Unknown:   break;
    }
    return QStringLiteral("Unknown");
}

/** A single process sample. CPU percentages are filled in by ProcessSampler. */
struct ProcessInfo {
    qint64 pid = 0;
    qint64 ppid = 0;
    QString name;
    QString path;          ///< executable path, when accessible
    QString user;          ///< owning account (or "—" when unavailable)
    QString commandLine;   ///< full command line where the OS exposes it
    ProcessStatus status = ProcessStatus::Unknown;
    QString priority;      ///< human-readable scheduling priority

    int threads = 0;
    double cpuPercent = 0.0;   ///< normalised across all logical CPUs (0..100)
    double cpuSeconds = 0.0;   ///< cumulative CPU time (platform-independent seconds)
    quint64 memoryBytes = 0;   ///< resident set / working set
    quint64 virtualBytes = 0;  ///< committed / virtual memory
    quint64 ioReadBytes = 0;
    quint64 ioWriteBytes = 0;
    qint64 startEpochSecs = 0; ///< process start time (Unix epoch, seconds)
    bool system = false;       ///< runs as root / SYSTEM / service account
};

struct SystemInfo {
    int logicalCpus = 0;
    quint64 totalMemoryBytes = 0;
    quint64 usedMemoryBytes = 0;
    double cpuPercent = 0.0;   ///< aggregate CPU utilisation (0..100)
    qint64 uptimeSecs = 0;
};

struct ProcessSnapshot {
    QList<ProcessInfo> processes;
    SystemInfo system;
    qint64 timestampMs = 0;
    QString platformNote;
};

/** Custom item data roles exposed by ProcessTableModel. */
enum ProcessRole {
    PidRole = Qt::UserRole + 1,
    PpidRole,
    NameRole,
    UserRole,
    StatusRole,
    StatusTextRole,
    CpuRole,
    MemoryRole,
    VirtualMemoryRole,
    ThreadsRole,
    PriorityRole,
    StartedRole,
    StartEpochRole,
    PathRole,
    CommandLineRole,
    IoReadRole,
    IoWriteRole,
    SystemRole,
    CpuSecondsRole,
};

} // namespace procpilot

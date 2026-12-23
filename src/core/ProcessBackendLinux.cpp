// Linux process backend — /proc filesystem + POSIX signals.

#include "ProcessBackend.h"

#ifdef Q_OS_LINUX

#include <QDir>
#include <QFile>
#include <QHash>
#include <QStringList>

#include <cerrno>
#include <cstring>
#include <pwd.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>

namespace procpilot {
namespace {

QString readProcFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return QString::fromLocal8Bit(file.readAll());
}

qint64 bootTimeEpoch()
{
    const QString stat = readProcFile(QStringLiteral("/proc/stat"));
    const QStringList lines = stat.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (line.startsWith(QLatin1String("btime "))) {
            return line.mid(6).trimmed().toLongLong();
        }
    }
    return 0;
}

} // namespace

class LinuxBackend final : public ProcessBackend {
public:
    LinuxBackend()
    {
        m_clkTck = ::sysconf(_SC_CLK_TCK);
        if (m_clkTck <= 0) {
            m_clkTck = 100;
        }
    }

    QString backendName() const override
    {
        return QStringLiteral("Linux · /proc filesystem");
    }

    ProcessSnapshot rawSnapshot() override
    {
        ProcessSnapshot snapshot;
        snapshot.system.logicalCpus = qMax(1, static_cast<int>(::sysconf(_SC_NPROCESSORS_ONLN)));
        snapshot.system.uptimeSecs = readUptimeSecs();
        readMemoryInfo(snapshot.system);

        const qint64 bootEpoch = bootTimeEpoch();

        const QDir procDir(QStringLiteral("/proc"));
        const QStringList entries = procDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        snapshot.processes.reserve(entries.size());

        for (const QString &entry : entries) {
            bool ok = false;
            const qint64 pid = entry.toLongLong(&ok);
            if (!ok || pid <= 0) {
                continue;
            }

            ProcessInfo info;
            if (!readProcess(pid, bootEpoch, info)) {
                continue;
            }
            snapshot.processes.append(info);
        }

        return snapshot;
    }

    bool terminateProcess(qint64 pid, bool force, QString *error) override
    {
        if (pid <= 0) {
            setError(error, QStringLiteral("Invalid PID."));
            return false;
        }
        if (pid == 1) {
            setError(error, QStringLiteral("Refusing to signal PID 1 (init)."));
            return false;
        }
        if (::kill(static_cast<pid_t>(pid), force ? SIGKILL : SIGTERM) != 0) {
            setError(error, errorFromErrno());
            return false;
        }
        return true;
    }

    bool suspendProcess(qint64 pid, QString *error) override
    {
        return sendSignal(pid, SIGSTOP, error);
    }

    bool resumeProcess(qint64 pid, QString *error) override
    {
        return sendSignal(pid, SIGCONT, error);
    }

private:
    static void setError(QString *error, const QString &message)
    {
        if (error) {
            *error = message;
        }
    }

    static QString errorFromErrno()
    {
        const int code = errno;
        const char *text = std::strerror(code);
        return QStringLiteral("%1 (errno %2)")
            .arg(QString::fromLocal8Bit(text ? text : "Unknown error"))
            .arg(code);
    }

    bool sendSignal(qint64 pid, int signalNumber, QString *error)
    {
        if (pid <= 0) {
            setError(error, QStringLiteral("Invalid PID."));
            return false;
        }
        if (pid == 1) {
            setError(error, QStringLiteral("Refusing to signal PID 1 (init)."));
            return false;
        }
        if (::kill(static_cast<pid_t>(pid), signalNumber) != 0) {
            setError(error, errorFromErrno());
            return false;
        }
        return true;
    }

    static qint64 readUptimeSecs()
    {
        const QString uptime = readProcFile(QStringLiteral("/proc/uptime")).trimmed();
        const QString first = uptime.section(QLatin1Char(' '), 0, 0);
        return static_cast<qint64>(first.toDouble());
    }

    static void readMemoryInfo(SystemInfo &system)
    {
        const QString meminfo = readProcFile(QStringLiteral("/proc/meminfo"));
        const QStringList lines = meminfo.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        quint64 totalKb = 0;
        quint64 availableKb = 0;
        for (const QString &line : lines) {
            if (line.startsWith(QLatin1String("MemTotal:"))) {
                totalKb = line.section(QLatin1Char(' '), 1, 1).section(QLatin1Char(' '), 0, 0).toULongLong();
                totalKb = line.mid(9).trimmed().section(QLatin1Char(' '), 0, 0).toULongLong();
            } else if (line.startsWith(QLatin1String("MemAvailable:"))) {
                availableKb = line.mid(13).trimmed().section(QLatin1Char(' '), 0, 0).toULongLong();
            }
        }
        system.totalMemoryBytes = totalKb * 1024ULL;
        system.usedMemoryBytes = totalKb > availableKb ? (totalKb - availableKb) * 1024ULL : 0;
    }

    QString userNameForUid(uid_t uid)
    {
        const auto cached = m_userCache.constFind(static_cast<quint32>(uid));
        if (cached != m_userCache.constEnd()) {
            return cached.value();
        }

        QString name;
        long bufferSize = ::sysconf(_SC_GETPW_R_SIZE_MAX);
        if (bufferSize <= 0) {
            bufferSize = 16384;
        }
        QByteArray buffer(static_cast<int>(bufferSize), '\0');
        passwd pwd{};
        passwd *result = nullptr;
        if (::getpwuid_r(uid, &pwd, buffer.data(), static_cast<size_t>(buffer.size()), &result) == 0
            && result != nullptr) {
            name = QString::fromLocal8Bit(result->pw_name);
        }
        if (name.isEmpty()) {
            name = QString::number(static_cast<qulonglong>(uid));
        }
        m_userCache.insert(static_cast<quint32>(uid), name);
        return name;
    }

    static ProcessStatus parseState(QChar state)
    {
        switch (state.unicode()) {
        case 'R': return ProcessStatus::Running;
        case 'S': return ProcessStatus::Sleeping;
        case 'D': return ProcessStatus::Sleeping;
        case 'T':
        case 't': return ProcessStatus::Suspended;
        case 'Z': return ProcessStatus::Zombie;
        case 'I': return ProcessStatus::Idle;
        default:  return ProcessStatus::Unknown;
        }
    }

    bool readProcess(qint64 pid, qint64 bootEpoch, ProcessInfo &info)
    {
        const QString base = QStringLiteral("/proc/%1").arg(pid);
        const QString stat = readProcFile(base + QStringLiteral("/stat"));
        if (stat.isEmpty()) {
            return false;
        }

        const int openParen = stat.indexOf(QLatin1Char('('));
        const int closeParen = stat.lastIndexOf(QLatin1Char(')'));
        if (openParen < 0 || closeParen <= openParen) {
            return false;
        }

        info.pid = pid;
        info.name = stat.mid(openParen + 1, closeParen - openParen - 1);

        const QStringList rest = stat.mid(closeParen + 2).split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (rest.size() < 22) {
            return false;
        }

        info.status = parseState(rest.at(0).at(0));
        info.ppid = rest.at(1).toLongLong();
        const double utime = rest.at(11).toDouble();
        const double stime = rest.at(12).toDouble();
        const int nice = rest.at(16).toInt();
        const int numThreads = rest.at(17).toInt();
        const qint64 startTicks = rest.at(19).toLongLong();

        info.cpuSeconds = (utime + stime) / static_cast<double>(m_clkTck);
        info.threads = numThreads;
        info.priority = QStringLiteral("nice %1").arg(nice);
        if (bootEpoch > 0) {
            info.startEpochSecs = bootEpoch + startTicks / m_clkTck;
        }

        // Executable path (may be inaccessible for other users' processes).
        info.path = QFile::symLinkTarget(base + QStringLiteral("/exe"));

        // Command line.
        QFile cmdlineFile(base + QStringLiteral("/cmdline"));
        if (cmdlineFile.open(QIODevice::ReadOnly)) {
            QByteArray raw = cmdlineFile.readAll();
            raw.replace('\0', ' ');
            info.commandLine = QString::fromLocal8Bit(raw).trimmed();
        }
        if (info.commandLine.isEmpty()) {
            info.commandLine = info.path;
        }

        // /proc/<pid>/status gives uid, memory sizes and threads.
        const QString status = readProcFile(base + QStringLiteral("/status"));
        uid_t uid = 0;
        bool uidFound = false;
        const QStringList statusLines = status.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString &line : statusLines) {
            if (line.startsWith(QLatin1String("Uid:"))) {
                const QStringList parts = line.mid(4).split(QLatin1Char('\t'), Qt::SkipEmptyParts);
                if (!parts.isEmpty()) {
                    uid = static_cast<uid_t>(parts.first().trimmed().toUInt());
                    uidFound = true;
                }
            } else if (line.startsWith(QLatin1String("VmRSS:"))) {
                info.memoryBytes = line.mid(6).trimmed().section(QLatin1Char(' '), 0, 0).toULongLong() * 1024ULL;
            } else if (line.startsWith(QLatin1String("VmSize:"))) {
                info.virtualBytes = line.mid(7).trimmed().section(QLatin1Char(' '), 0, 0).toULongLong() * 1024ULL;
            } else if (line.startsWith(QLatin1String("VmPeak:"))) {
                // Fallback only when VmSize is missing.
                if (info.virtualBytes == 0) {
                    info.virtualBytes = line.mid(7).trimmed().section(QLatin1Char(' '), 0, 0).toULongLong() * 1024ULL;
                }
            }
        }

        if (!uidFound) {
            QFile statusFile(base + QStringLiteral("/status"));
            // Fall back to the owner of /proc/<pid> if Uid could not be parsed.
            uid = 0;
        }
        info.user = uidFound ? userNameForUid(uid) : QStringLiteral("—");
        info.system = uidFound && uid == 0;

        // Optional per-process I/O counters (often permission-restricted).
        const QString io = readProcFile(base + QStringLiteral("/io"));
        if (!io.isEmpty()) {
            const QStringList ioLines = io.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            for (const QString &line : ioLines) {
                if (line.startsWith(QLatin1String("read_bytes:"))) {
                    info.ioReadBytes = line.mid(11).trimmed().toULongLong();
                } else if (line.startsWith(QLatin1String("write_bytes:"))) {
                    info.ioWriteBytes = line.mid(12).trimmed().toULongLong();
                }
            }
        }

        return true;
    }

    long m_clkTck = 100;
    QHash<quint32, QString> m_userCache;
};

std::unique_ptr<ProcessBackend> createPlatformBackend()
{
    return std::make_unique<LinuxBackend>();
}

} // namespace procpilot

#endif // Q_OS_LINUX

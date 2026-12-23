// Synthetic demo backend — deterministic dataset used by --demo, screenshots and tests.

#include "ProcessBackend.h"

#include <QDateTime>
#include <QSet>

#include <cmath>

namespace procpilot {
namespace {

struct DemoProcess {
    qint64 pid;
    qint64 ppid;
    const char *name;
    const char *user;
    const char *path;
    const char *commandLine;
    ProcessStatus status;
    const char *priority;
    int threads;
    double baseCpuPercent;
    double memoryMb;
    double virtualMb;
    double initialCpuSeconds;
    bool system;
    bool protectedProcess;
};

// A realistic mix of desktop, developer and system processes.
const DemoProcess kDemoProcesses[] = {
    {4, 0, "System", "SYSTEM", "", "", ProcessStatus::Running, "High", 198, 0.3, 0.2, 12.0, 4100.0, true, true},
    {108, 4, "Registry", "SYSTEM", "", "", ProcessStatus::Running, "Normal", 4, 0.0, 8.4, 62.0, 4.0, true, true},
    {332, 4, "smss.exe", "SYSTEM", "C:\\Windows\\System32\\smss.exe", "\\SystemRoot\\System32\\smss.exe", ProcessStatus::Running, "Normal", 2, 0.0, 1.4, 4.2, 3.0, true, true},
    {488, 332, "csrss.exe", "SYSTEM", "C:\\Windows\\System32\\csrss.exe", "C:\\Windows\\system32\\csrss.exe -s", ProcessStatus::Running, "Normal", 12, 0.1, 4.8, 18.0, 58.0, true, true},
    {596, 332, "wininit.exe", "SYSTEM", "C:\\Windows\\System32\\wininit.exe", "wininit.exe", ProcessStatus::Running, "High", 4, 0.0, 3.2, 12.0, 22.0, true, true},
    {640, 596, "services.exe", "SYSTEM", "C:\\Windows\\System32\\services.exe", "C:\\Windows\\system32\\services.exe", ProcessStatus::Running, "Normal", 8, 0.2, 9.6, 28.0, 140.0, true, true},
    {684, 596, "lsass.exe", "SYSTEM", "C:\\Windows\\System32\\lsass.exe", "C:\\Windows\\system32\\lsass.exe", ProcessStatus::Running, "Normal", 14, 0.1, 21.5, 84.0, 62.0, true, true},
    {848, 640, "svchost.exe", "SYSTEM", "C:\\Windows\\System32\\svchost.exe", "C:\\Windows\\system32\\svchost.exe -k RPCSS -p", ProcessStatus::Running, "Normal", 9, 0.2, 12.8, 42.0, 210.0, true, true},
    {912, 4, "MemCompression", "SYSTEM", "", "", ProcessStatus::Running, "Normal", 32, 0.4, 412.0, 412.0, 980.0, true, true},
    {1024, 640, "svchost.exe", "LOCAL SERVICE", "C:\\Windows\\System32\\svchost.exe", "C:\\Windows\\system32\\svchost.exe -k LocalServiceNetworkRestricted", ProcessStatus::Running, "Normal", 16, 0.1, 18.3, 56.0, 154.0, true, true},
    {1156, 640, "svchost.exe", "NETWORK SERVICE", "C:\\Windows\\System32\\svchost.exe", "C:\\Windows\\system32\\svchost.exe -k NetworkService", ProcessStatus::Running, "Normal", 24, 0.3, 26.9, 78.0, 198.0, true, true},
    {1280, 640, "MsMpEng.exe", "SYSTEM", "C:\\ProgramData\\Microsoft\\Windows Defender\\Platform\\4.18.24090.11-0\\MsMpEng.exe", "\"C:\\ProgramData\\Microsoft\\Windows Defender\\Platform\\4.18.24090.11-0\\MsMpEng.exe\"", ProcessStatus::Running, "Normal", 38, 2.8, 186.4, 612.0, 1420.0, true, true},
    {1420, 640, "NisSrv.exe", "LOCAL SERVICE", "C:\\ProgramData\\Microsoft\\Windows Defender\\Platform\\4.18.24090.11-0\\NisSrv.exe", "\"C:\\ProgramData\\Microsoft\\Windows Defender\\Platform\\4.18.24090.11-0\\NisSrv.exe\"", ProcessStatus::Sleeping, "Normal", 6, 0.1, 9.2, 36.0, 64.0, true, true},
    {1684, 640, "spoolsv.exe", "SYSTEM", "C:\\Windows\\System32\\spoolsv.exe", "C:\\Windows\\System32\\spoolsv.exe", ProcessStatus::Sleeping, "Normal", 8, 0.0, 7.4, 29.0, 40.0, true, true},
    {2012, 640, "dockerd.exe", "SYSTEM", "C:\\Program Files\\Docker\\Docker\\resources\\dockerd.exe", "\"C:\\Program Files\\Docker\\Docker\\resources\\dockerd.exe\" -H npipe:////./pipe/docker_engine", ProcessStatus::Running, "Normal", 42, 0.9, 148.7, 520.0, 760.0, true, true},
    {2216, 2012, "com.docker.backend.exe", "Admin", "C:\\Program Files\\Docker\\Docker\\resources\\com.docker.backend.exe", "\"C:\\Program Files\\Docker\\Docker\\resources\\com.docker.backend.exe\" -p \"/ProgramData/Docker/...\"", ProcessStatus::Running, "Normal", 28, 0.5, 96.2, 310.0, 402.0, false, false},
    {2560, 640, "postgres.exe", "NETWORK SERVICE", "C:\\Program Files\\PostgreSQL\\16\\bin\\postgres.exe", "\"C:\\Program Files\\PostgreSQL\\16\\bin\\postgres.exe\" -D \"C:\\ProgramData\\PostgreSQL\\16\\data\"", ProcessStatus::Sleeping, "Normal", 7, 0.2, 48.5, 142.0, 312.0, true, false},
    {2718, 2560, "postgres.exe", "NETWORK SERVICE", "C:\\Program Files\\PostgreSQL\\16\\bin\\postgres.exe", "postgres: checkpointer", ProcessStatus::Sleeping, "Normal", 1, 0.0, 12.0, 142.0, 88.0, true, false},
    {2864, 640, "redis-server.exe", "Admin", "C:\\Program Files\\Redis\\redis-server.exe", "\"C:\\Program Files\\Redis\\redis-server.exe\" redis.windows.conf", ProcessStatus::Sleeping, "Normal", 6, 0.3, 22.6, 68.0, 142.0, false, false},
    {3020, 640, "nginx.exe", "SYSTEM", "C:\\nginx\\nginx.exe", "nginx: master process C:\\nginx\\nginx.exe", ProcessStatus::Sleeping, "Normal", 2, 0.1, 6.8, 38.0, 74.0, true, false},
    {3256, 4, "Memory Compression", "SYSTEM", "", "", ProcessStatus::Running, "Normal", 8, 0.1, 58.0, 58.0, 120.0, true, false},
    {3420, 3020, "nginx.exe", "SYSTEM", "C:\\nginx\\nginx.exe", "nginx: worker process", ProcessStatus::Running, "Normal", 4, 0.7, 11.4, 54.0, 96.0, true, false},
    {3568, 640, "TaskScheduler", "SYSTEM", "C:\\Windows\\System32\\svchost.exe", "C:\\Windows\\system32\\svchost.exe -k netsvcs -p -s Schedule", ProcessStatus::Sleeping, "Normal", 11, 0.1, 14.2, 48.0, 132.0, true, true},
    {3720, 640, "SearchIndexer.exe", "SYSTEM", "C:\\Windows\\System32\\SearchIndexer.exe", "C:\\Windows\\system32\\SearchIndexer.exe /Embedding", ProcessStatus::Sleeping, "Below normal", 14, 0.6, 42.7, 132.0, 286.0, true, true},
    {4012, 4, "dwm.exe", "Admin", "C:\\Windows\\System32\\dwm.exe", "dwm.exe", ProcessStatus::Running, "High", 18, 1.6, 98.4, 248.0, 428.0, false, false},
    {4242, 640, "explorer.exe", "Admin", "C:\\Windows\\explorer.exe", "C:\\Windows\\Explorer.EXE", ProcessStatus::Running, "Normal", 74, 0.8, 86.3, 262.0, 512.0, false, false},
    {4468, 4242, "WindowsTerminal.exe", "Admin", "C:\\Program Files\\WindowsApps\\Microsoft.WindowsTerminal_1.21\\WindowsTerminal.exe", "\"C:\\Program Files\\WindowsApps\\Microsoft.WindowsTerminal_1.21\\WindowsTerminal.exe\"", ProcessStatus::Running, "Normal", 16, 0.9, 74.5, 212.0, 284.0, false, false},
    {4512, 640, "conhost.exe", "SYSTEM", "C:\\Windows\\System32\\conhost.exe", "\\??\\C:\\Windows\\system32\\conhost.exe --headless", ProcessStatus::Sleeping, "Normal", 2, 0.0, 2.6, 14.0, 18.0, true, true},
    {4620, 4468, "pwsh.exe", "Admin", "C:\\Program Files\\PowerShell\\7\\pwsh.exe", "\"C:\\Program Files\\PowerShell\\7\\pwsh.exe\"", ProcessStatus::Sleeping, "Normal", 6, 0.3, 38.2, 118.0, 142.0, false, false},
    {4892, 4242, "Code.exe", "Admin", "C:\\Users\\Admin\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe", "\"C:\\Users\\Admin\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe\"", ProcessStatus::Running, "Normal", 38, 3.4, 312.8, 640.0, 980.0, false, false},
    {4936, 4892, "Code.exe", "Admin", "C:\\Users\\Admin\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe", "\"C:\\Users\\Admin\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe\" --type=gpu-process --enable-gpu-rasterization", ProcessStatus::Running, "Normal", 22, 1.8, 128.6, 296.0, 420.0, false, false},
    {4984, 4892, "Code.exe", "Admin", "C:\\Users\\Admin\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe", "\"C:\\Users\\Admin\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe\" --type=extensionHost --transformURIs", ProcessStatus::Running, "Normal", 26, 2.1, 164.2, 388.0, 610.0, false, false},
    {5140, 4892, "Code.exe", "Admin", "C:\\Users\\Admin\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe", "\"C:\\Users\\Admin\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe\" --type=utility --utility-sub-type=node.mojom.NodeService", ProcessStatus::Sleeping, "Normal", 11, 0.2, 54.8, 172.0, 240.0, false, false},
    {5350, 4620, "python.exe", "Admin", "C:\\Python313\\python.exe", "\"C:\\Python313\\python.exe\" E:\\Projet_Hire\\PHPLabs\\qt-process-manager\\tests\\run.py", ProcessStatus::Running, "Normal", 9, 0.6, 31.4, 96.0, 118.0, false, false},
    {5524, 4620, "php.exe", "Admin", "C:\\Users\\Admin\\.config\\herd\\bin\\php85\\php.exe", "\"C:\\Users\\Admin\\.config\\herd\\bin\\php85\\php.exe\" -d opcache.enable=0 -S 127.0.0.1:8082 -t public", ProcessStatus::Sleeping, "Normal", 2, 0.4, 14.8, 52.0, 84.0, false, false},
    {5680, 4620, "node.exe", "Admin", "C:\\Program Files\\nodejs\\node.exe", "\"C:\\Program Files\\nodejs\\node.exe\" C:\\Users\\Admin\\AppData\\Roaming\\npm\\vite", ProcessStatus::Running, "Normal", 17, 1.2, 88.6, 246.0, 356.0, false, false},
    {5932, 4620, "git.exe", "Admin", "C:\\Program Files\\Git\\cmd\\git.exe", "git status --short --branch", ProcessStatus::Running, "Normal", 1, 0.0, 2.1, 12.0, 8.0, false, false},
    {6048, 4620, "ssh.exe", "Admin", "C:\\Windows\\System32\\OpenSSH\\ssh.exe", "ssh -T git@github.com", ProcessStatus::Running, "Normal", 1, 0.0, 1.8, 10.0, 5.0, false, false},
    {6210, 4242, "chrome.exe", "Admin", "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe", "\"C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe\" --profile-directory=Default", ProcessStatus::Running, "Normal", 42, 4.8, 286.4, 780.0, 1120.0, false, false},
    {6256, 6210, "chrome.exe", "Admin", "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe", "\"C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe\" --type=gpu-process --gpu-preferences=...", ProcessStatus::Running, "Normal", 18, 1.9, 142.7, 396.0, 540.0, false, false},
    {6304, 6210, "chrome.exe", "Admin", "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe", "\"C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe\" --type=renderer --lang=en-US", ProcessStatus::Running, "Normal", 24, 3.2, 196.3, 512.0, 820.0, false, false},
    {6348, 6210, "chrome.exe", "Admin", "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe", "\"C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe\" --type=renderer --extension-process", ProcessStatus::Sleeping, "Normal", 16, 0.4, 88.1, 274.0, 310.0, false, false},
    {6410, 6210, "chrome.exe", "Admin", "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe", "\"C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe\" --type=utility --utility-sub-type=network.mojom.NetworkService", ProcessStatus::Sleeping, "Normal", 12, 0.2, 46.9, 168.0, 214.0, false, false},
    {6580, 4242, "msedge.exe", "Admin", "C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe", "\"C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe\" --no-startup-window", ProcessStatus::Sleeping, "Normal", 29, 0.5, 112.4, 384.0, 402.0, false, false},
    {6724, 4242, "OneDrive.exe", "Admin", "C:\\Users\\Admin\\AppData\\Local\\Microsoft\\OneDrive\\OneDrive.exe", "\"C:\\Users\\Admin\\AppData\\Local\\Microsoft\\OneDrive\\OneDrive.exe\" /background", ProcessStatus::Sleeping, "Below normal", 21, 0.3, 64.2, 194.0, 248.0, false, false},
    {6890, 4242, "Spotify.exe", "Admin", "C:\\Users\\Admin\\AppData\\Roaming\\Spotify\\Spotify.exe", "\"C:\\Users\\Admin\\AppData\\Roaming\\Spotify\\Spotify.exe\" --autostart", ProcessStatus::Sleeping, "Normal", 34, 0.7, 178.5, 512.0, 620.0, false, false},
    {7108, 4242, "Discord.exe", "Admin", "C:\\Users\\Admin\\AppData\\Local\\Discord\\app-1.0.9161\\Discord.exe", "\"C:\\Users\\Admin\\AppData\\Local\\Discord\\app-1.0.9161\\Discord.exe\" --processStart Discord.exe", ProcessStatus::Running, "Normal", 31, 1.4, 214.6, 642.0, 780.0, false, false},
    {7360, 4242, "Teams.exe", "Admin", "C:\\Users\\Admin\\AppData\\Local\\Microsoft\\Teams\\current\\Teams.exe", "\"C:\\Users\\Admin\\AppData\\Local\\Microsoft\\Teams\\current\\Teams.exe\" --system-initiated", ProcessStatus::Sleeping, "Normal", 27, 0.9, 192.3, 588.0, 690.0, false, false},
    {7584, 640, "taskhostw.exe", "SYSTEM", "C:\\Windows\\System32\\taskhostw.exe", "taskhostw.exe", ProcessStatus::Sleeping, "Normal", 7, 0.0, 9.8, 28.0, 72.0, true, true},
    {7812, 4242, "ctfmon.exe", "Admin", "C:\\Windows\\System32\\ctfmon.exe", "\"C:\\Windows\\system32\\ctfmon.exe\"", ProcessStatus::Running, "Normal", 4, 0.0, 7.2, 24.0, 44.0, false, false},
    {8024, 640, "RuntimeBroker.exe", "Admin", "C:\\Windows\\System32\\RuntimeBroker.exe", "C:\\Windows\\System32\\RuntimeBroker.exe -Embedding", ProcessStatus::Sleeping, "Normal", 9, 0.0, 16.4, 48.0, 86.0, false, false},
    {8140, 640, "sqlservr.exe", "NETWORK SERVICE", "C:\\Program Files\\Microsoft SQL Server\\MSSQL16.MSSQLSERVER\\MSSQL\\Binn\\sqlservr.exe", "\"C:\\Program Files\\Microsoft SQL Server\\MSSQL16.MSSQLSERVER\\MSSQL\\Binn\\sqlservr.exe\" -sMSSQLSERVER", ProcessStatus::Running, "Normal", 64, 2.4, 486.2, 1240.0, 2140.0, true, false},
    {8388, 4620, "backup-agent.exe", "Admin", "C:\\Tools\\backup-agent\\backup-agent.exe", "\"C:\\Tools\\backup-agent\\backup-agent.exe\" --schedule nightly", ProcessStatus::Sleeping, "Below normal", 3, 0.0, 18.9, 62.0, 52.0, false, false},
    {8524, 640, "WmiPrvSE.exe", "SYSTEM", "C:\\Windows\\System32\\wbem\\WmiPrvSE.exe", "C:\\Windows\\system32\\wbem\\wmiprvse.exe -secured -Embedding", ProcessStatus::Sleeping, "Normal", 8, 0.1, 13.6, 42.0, 92.0, true, true},
    {8676, 4620, "old-sync.exe", "Admin", "C:\\Tools\\legacy-sync\\old-sync.exe", "\"C:\\Tools\\legacy-sync\\old-sync.exe\" --watch", ProcessStatus::Zombie, "Normal", 0, 0.0, 0.0, 0.0, 4.0, false, false},
    {8804, 4242, "Qt Creator.exe", "Admin", "C:\\Qt\\Tools\\QtCreator\\bin\\qtcreator.exe", "\"C:\\Qt\\Tools\\QtCreator\\bin\\qtcreator.exe\" E:\\Projet_Hire\\PHPLabs\\qt-process-manager", ProcessStatus::Running, "Normal", 34, 1.7, 248.4, 690.0, 740.0, false, false},
    {9040, 640, "audiodg.exe", "LOCAL SERVICE", "C:\\Windows\\System32\\audiodg.exe", "C:\\Windows\\System32\\audiodg.exe", ProcessStatus::Running, "Normal", 6, 0.3, 24.8, 78.0, 110.0, true, true},
    {9216, 640, "sppsvc.exe", "NETWORK SERVICE", "C:\\Windows\\System32\\sppsvc.exe", "C:\\Windows\\System32\\sppsvc.exe", ProcessStatus::Sleeping, "Normal", 5, 0.0, 8.2, 26.0, 42.0, true, true},
    {9452, 4242, "firefox.exe", "Admin", "C:\\Program Files\\Mozilla Firefox\\firefox.exe", "\"C:\\Program Files\\Mozilla Firefox\\firefox.exe\" -contentproc -childID 2 -isForBrowser", ProcessStatus::Sleeping, "Normal", 22, 0.8, 96.7, 324.0, 382.0, false, false},
};

constexpr int kDemoCount = static_cast<int>(sizeof(kDemoProcesses) / sizeof(kDemoProcesses[0]));

double demoCpuSeconds(qint64 pid, double elapsed, double basePercent, double initial, int cores)
{
    const double variation = 1.0 + 0.35 * std::sin(elapsed * 0.55 + static_cast<double>(pid % 97) * 0.37);
    return initial + elapsed * (basePercent * variation / 100.0) * static_cast<double>(cores);
}

} // namespace

class DemoBackend final : public ProcessBackend {
public:
    DemoBackend()
        : m_startMs(QDateTime::currentMSecsSinceEpoch())
    {
        m_suspended.insert(8388); // backup-agent.exe starts suspended
    }

    QString backendName() const override
    {
        return QStringLiteral("Demo dataset · synthetic processes");
    }

    ProcessSnapshot rawSnapshot() override
    {
        ProcessSnapshot snapshot;
        snapshot.system.logicalCpus = m_cores;

        const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
        const double elapsed = static_cast<double>(nowMs - m_startMs) / 1000.0;

        snapshot.system.uptimeSecs = 3 * 86400 + 4 * 3600 + 12 * 60 + static_cast<qint64>(elapsed);
        snapshot.system.totalMemoryBytes = 32ULL * 1024ULL * 1024ULL * 1024ULL;
        snapshot.system.usedMemoryBytes = 9ULL * 1024ULL * 1024ULL * 1024ULL
                                           + 5ULL * 1024ULL * 1024ULL * 1024ULL / 10ULL;

        snapshot.processes.reserve(kDemoCount);
        quint64 workingSetSum = 0;

        for (int i = 0; i < kDemoCount; ++i) {
            const DemoProcess &demo = kDemoProcesses[i];
            if (m_terminated.contains(demo.pid)) {
                continue;
            }

            ProcessInfo info;
            info.pid = demo.pid;
            info.ppid = demo.ppid;
            info.name = QString::fromLatin1(demo.name);
            info.user = QString::fromLatin1(demo.user);
            info.path = QString::fromLatin1(demo.path);
            info.commandLine = QString::fromLatin1(demo.commandLine);
            info.status = demo.status;
            info.priority = QString::fromLatin1(demo.priority);
            info.threads = demo.threads;
            info.system = demo.system;
            if (m_suspended.contains(demo.pid)) {
                info.status = ProcessStatus::Suspended;
            }

            info.cpuSeconds = demoCpuSeconds(demo.pid, elapsed, demo.baseCpuPercent,
                                             demo.initialCpuSeconds, m_cores);

            // Memory is mostly stable with a tiny periodic wobble for realism.
            const double wobble = 1.0 + 0.015 * std::sin(elapsed * 0.4 + static_cast<double>(i));
            info.memoryBytes = info.status == ProcessStatus::Zombie
                                   ? 0
                                   : static_cast<quint64>(demo.memoryMb * 1024.0 * 1024.0 * wobble);
            info.virtualBytes = static_cast<quint64>(demo.virtualMb * 1024.0 * 1024.0);

            workingSetSum += info.memoryBytes;

            const double ioRate = 120.0 * 1024.0 * (demo.baseCpuPercent + 0.1);
            info.ioReadBytes = static_cast<quint64>((demo.initialCpuSeconds * 4096.0 + elapsed * ioRate) * 0.6);
            info.ioWriteBytes = static_cast<quint64>((demo.initialCpuSeconds * 2048.0 + elapsed * ioRate) * 0.4);

            info.startEpochSecs = nowMs / 1000 - static_cast<qint64>(demo.initialCpuSeconds * 4.0) - 600;
            snapshot.processes.append(info);
        }

        snapshot.system.usedMemoryBytes += workingSetSum / 3;
        if (snapshot.system.usedMemoryBytes > snapshot.system.totalMemoryBytes) {
            snapshot.system.usedMemoryBytes = snapshot.system.totalMemoryBytes;
        }
        snapshot.platformNote = QStringLiteral("Demo dataset — synthetic processes for previews and tests");
        return snapshot;
    }

    bool terminateProcess(qint64 pid, bool force, QString *error) override
    {
        Q_UNUSED(force);
        const DemoProcess *demo = findDemo(pid);
        if (!demo || m_terminated.contains(pid)) {
            setError(error, QStringLiteral("Process %1 is no longer running.").arg(pid));
            return false;
        }
        if (demo->protectedProcess) {
            setError(error, QStringLiteral("Access is denied. %1 is a protected system process.")
                                .arg(QString::fromLatin1(demo->name)));
            return false;
        }
        m_terminated.insert(pid);
        m_suspended.remove(pid);
        return true;
    }

    bool suspendProcess(qint64 pid, QString *error) override
    {
        const DemoProcess *demo = findDemo(pid);
        if (!demo || m_terminated.contains(pid)) {
            setError(error, QStringLiteral("Process %1 is no longer running.").arg(pid));
            return false;
        }
        if (demo->status == ProcessStatus::Zombie) {
            setError(error, QStringLiteral("A zombie process cannot be suspended."));
            return false;
        }
        if (m_suspended.contains(pid)) {
            return true;
        }
        m_suspended.insert(pid);
        return true;
    }

    bool resumeProcess(qint64 pid, QString *error) override
    {
        const DemoProcess *demo = findDemo(pid);
        if (!demo || m_terminated.contains(pid)) {
            setError(error, QStringLiteral("Process %1 is no longer running.").arg(pid));
            return false;
        }
        if (!m_suspended.contains(pid)) {
            return true;
        }
        m_suspended.remove(pid);
        return true;
    }

private:
    static const DemoProcess *findDemo(qint64 pid)
    {
        for (int i = 0; i < kDemoCount; ++i) {
            if (kDemoProcesses[i].pid == pid) {
                return &kDemoProcesses[i];
            }
        }
        return nullptr;
    }

    static void setError(QString *error, const QString &message)
    {
        if (error) {
            *error = message;
        }
    }

    const int m_cores = 12;
    qint64 m_startMs = 0;
    QSet<qint64> m_suspended;
    QSet<qint64> m_terminated;
};

std::unique_ptr<ProcessBackend> createDemoBackend()
{
    return std::make_unique<DemoBackend>();
}

} // namespace procpilot

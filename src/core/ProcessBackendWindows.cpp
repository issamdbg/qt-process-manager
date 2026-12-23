// Windows process backend — Toolhelp32 + Win32 process, token and memory APIs.

#include "ProcessBackend.h"

#ifdef Q_OS_WIN

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>

#include <QByteArray>
#include <QHash>
#include <QSet>
#include <QThread>

#include <cstring>

#ifndef PROCESS_SUSPEND_RESUME
#define PROCESS_SUSPEND_RESUME 0x0800
#endif

namespace procpilot {
namespace {

QString winErrorMessage(DWORD code)
{
    if (code == 0) {
        return QStringLiteral("Unknown error");
    }
    LPWSTR buffer = nullptr;
    const DWORD size = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPWSTR>(&buffer), 0, nullptr);
    QString message;
    if (size > 0 && buffer != nullptr) {
        message = QString::fromWCharArray(buffer, static_cast<int>(size)).trimmed();
        LocalFree(buffer);
    }
    if (message.isEmpty()) {
        message = QStringLiteral("Windows error %1").arg(code);
    }
    return message;
}

void setError(QString *error, const QString &message)
{
    if (error) {
        *error = message;
    }
}

QString accountNameFromToken(HANDLE process)
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(process, TOKEN_QUERY, &token)) {
        return {};
    }

    DWORD needed = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &needed);
    QString result;
    if (needed > 0 && needed < 64 * 1024) {
        QByteArray buffer(static_cast<int>(needed), '\0');
        if (GetTokenInformation(token, TokenUser, buffer.data(), needed, &needed)) {
            const auto *tokenUser = reinterpret_cast<const TOKEN_USER *>(buffer.constData());
            wchar_t name[256];
            wchar_t domain[256];
            DWORD nameLength = static_cast<DWORD>(sizeof(name) / sizeof(name[0]));
            DWORD domainLength = static_cast<DWORD>(sizeof(domain) / sizeof(domain[0]));
            SID_NAME_USE use = SidTypeUnknown;
            if (LookupAccountSidW(nullptr, tokenUser->User.Sid, name, &nameLength,
                                  domain, &domainLength, &use)) {
                result = QString::fromWCharArray(name, static_cast<int>(nameLength));
            }
        }
    }
    CloseHandle(token);
    return result;
}

QString priorityClassName(DWORD priorityClass)
{
    switch (priorityClass) {
    case IDLE_PRIORITY_CLASS:         return QStringLiteral("Idle");
    case BELOW_NORMAL_PRIORITY_CLASS: return QStringLiteral("Below normal");
    case NORMAL_PRIORITY_CLASS:       return QStringLiteral("Normal");
    case ABOVE_NORMAL_PRIORITY_CLASS: return QStringLiteral("Above normal");
    case HIGH_PRIORITY_CLASS:         return QStringLiteral("High");
    case REALTIME_PRIORITY_CLASS:     return QStringLiteral("Real time");
    default:                          return QStringLiteral("—");
    }
}

bool isSystemAccount(const QString &user, qint64 pid)
{
    if (pid == 0 || pid == 4) {
        return true;
    }
    const QString upper = user.trimmed().toUpper();
    if (upper.isEmpty() || upper == QLatin1String("—")) {
        return true;
    }
    return upper == QLatin1String("SYSTEM")
           || upper == QLatin1String("LOCAL SERVICE")
           || upper == QLatin1String("NETWORK SERVICE")
           || upper == QLatin1String("NT AUTHORITY\\SYSTEM")
           || upper == QLatin1String("NT AUTHORITY\\LOCAL SERVICE")
           || upper == QLatin1String("NT AUTHORITY\\NETWORK SERVICE");
}

using NtProcessFn = LONG(WINAPI *)(HANDLE);

NtProcessFn resolveNtProcessFunction(bool suspend)
{
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (!ntdll) {
        return nullptr;
    }
    FARPROC proc = GetProcAddress(ntdll, suspend ? "NtSuspendProcess" : "NtResumeProcess");
    if (!proc) {
        return nullptr;
    }
    NtProcessFn fn = nullptr;
    static_assert(sizeof(fn) == sizeof(proc), "unexpected function pointer size");
    std::memcpy(&fn, &proc, sizeof(fn));
    return fn;
}

class WindowsBackend final : public ProcessBackend {
public:
    QString backendName() const override
    {
        return QStringLiteral("Windows · Toolhelp32 / Win32 API");
    }

    ProcessSnapshot rawSnapshot() override
    {
        ProcessSnapshot snapshot;
        snapshot.system.logicalCpus = qMax(1, static_cast<int>(QThread::idealThreadCount()));

        MEMORYSTATUSEX memory{};
        memory.dwLength = sizeof(memory);
        if (GlobalMemoryStatusEx(&memory)) {
            snapshot.system.totalMemoryBytes = static_cast<quint64>(memory.ullTotalPhys);
            snapshot.system.usedMemoryBytes =
                static_cast<quint64>(memory.ullTotalPhys - memory.ullAvailPhys);
        }
        snapshot.system.uptimeSecs = static_cast<qint64>(GetTickCount64() / 1000ULL);

        const HANDLE toolhelp = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (toolhelp == INVALID_HANDLE_VALUE) {
            snapshot.platformNote = QStringLiteral("CreateToolhelp32Snapshot failed: ")
                                    + winErrorMessage(GetLastError());
            return snapshot;
        }

        if (m_userCache.size() > 8192) {
            m_userCache.clear();
        }

        QSet<qint64> seenPids;

        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        if (Process32FirstW(toolhelp, &entry)) {
            do {
                seenPids.insert(static_cast<qint64>(entry.th32ProcessID));
                ProcessInfo info;
                info.pid = static_cast<qint64>(entry.th32ProcessID);
                info.ppid = static_cast<qint64>(entry.th32ParentProcessID);
                info.name = QString::fromWCharArray(entry.szExeFile);
                info.threads = static_cast<int>(entry.cntThreads);
                info.status = ProcessStatus::Running;
                info.priority = QStringLiteral("—");

                HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ,
                                             FALSE, entry.th32ProcessID);
                if (!process) {
                    process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE,
                                          entry.th32ProcessID);
                }

                if (process) {
                    wchar_t pathBuffer[32768];
                    DWORD pathLength = static_cast<DWORD>(sizeof(pathBuffer) / sizeof(pathBuffer[0]));
                    if (QueryFullProcessImageNameW(process, 0, pathBuffer, &pathLength)) {
                        info.path = QString::fromWCharArray(pathBuffer, static_cast<int>(pathLength));
                    }

                    FILETIME creation{}, exitTime{}, kernel{}, user{};
                    if (GetProcessTimes(process, &creation, &exitTime, &kernel, &user)) {
                        ULARGE_INTEGER kernelTime;
                        ULARGE_INTEGER userTime;
                        ULARGE_INTEGER creationTime;
                        kernelTime.LowPart = kernel.dwLowDateTime;
                        kernelTime.HighPart = kernel.dwHighDateTime;
                        userTime.LowPart = user.dwLowDateTime;
                        userTime.HighPart = user.dwHighDateTime;
                        creationTime.LowPart = creation.dwLowDateTime;
                        creationTime.HighPart = creation.dwHighDateTime;

                        info.cpuSeconds =
                            static_cast<double>(kernelTime.QuadPart + userTime.QuadPart) / 1.0e7;

                        constexpr quint64 kEpochDifferenceSeconds = 11644473600ULL;
                        const quint64 unixSeconds = creationTime.QuadPart / 10000000ULL;
                        info.startEpochSecs = unixSeconds > kEpochDifferenceSeconds
                                                  ? static_cast<qint64>(unixSeconds - kEpochDifferenceSeconds)
                                                  : 0;
                    }

                    PROCESS_MEMORY_COUNTERS_EX counters{};
                    counters.cb = sizeof(counters);
                    if (GetProcessMemoryInfo(
                            process,
                            reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&counters),
                            sizeof(counters))) {
                        info.memoryBytes = static_cast<quint64>(counters.WorkingSetSize);
                        info.virtualBytes = static_cast<quint64>(counters.PagefileUsage);
                    }

                    IO_COUNTERS io{};
                    if (GetProcessIoCounters(process, &io)) {
                        info.ioReadBytes = static_cast<quint64>(io.ReadTransferCount);
                        info.ioWriteBytes = static_cast<quint64>(io.WriteTransferCount);
                    }

                    const DWORD priorityClass = GetPriorityClass(process);
                    if (priorityClass != 0) {
                        info.priority = priorityClassName(priorityClass);
                    }

                    const QString cacheKey = QString::number(info.pid) + QLatin1Char(':')
                                             + QString::number(info.startEpochSecs);
                    const auto cached = m_userCache.constFind(cacheKey);
                    if (cached != m_userCache.constEnd()) {
                        info.user = cached.value();
                    } else {
                        info.user = accountNameFromToken(process);
                        if (!info.user.isEmpty()) {
                            m_userCache.insert(cacheKey, info.user);
                        }
                    }

                    CloseHandle(process);
                }

                if (info.user.isEmpty()) {
                    info.user = QStringLiteral("—");
                }
                info.system = isSystemAccount(info.user, info.pid);
                if (m_suspendedPids.contains(info.pid) && info.status != ProcessStatus::Zombie) {
                    info.status = ProcessStatus::Suspended;
                }
                if (info.commandLine.isEmpty()) {
                    info.commandLine = info.path;
                }
                snapshot.processes.append(info);
            } while (Process32NextW(toolhelp, &entry));
        }
        CloseHandle(toolhelp);
        m_suspendedPids.intersect(seenPids);
        return snapshot;
    }

    bool terminateProcess(qint64 pid, bool force, QString *error) override
    {
        Q_UNUSED(force); // TerminateProcess is always forceful on Windows.
        if (pid <= 0) {
            setError(error, QStringLiteral("Invalid PID."));
            return false;
        }
        if (pid <= 4) {
            setError(error, QStringLiteral("Access is denied. This is a protected system process."));
            return false;
        }
        HANDLE process = OpenProcess(PROCESS_TERMINATE, FALSE, static_cast<DWORD>(pid));
        if (!process) {
            setError(error, winErrorMessage(GetLastError()));
            return false;
        }
        const BOOL ok = TerminateProcess(process, 1);
        const DWORD lastError = ok ? 0 : GetLastError();
        CloseHandle(process);
        if (!ok) {
            setError(error, winErrorMessage(lastError));
            return false;
        }
        m_suspendedPids.remove(pid);
        return true;
    }

    bool suspendProcess(qint64 pid, QString *error) override
    {
        return setSuspended(pid, true, error);
    }

    bool resumeProcess(qint64 pid, QString *error) override
    {
        return setSuspended(pid, false, error);
    }

private:
    bool setSuspended(qint64 pid, bool suspend, QString *error)
    {
        if (pid <= 0) {
            setError(error, QStringLiteral("Invalid PID."));
            return false;
        }
        if (pid <= 4) {
            setError(error, QStringLiteral("Access is denied. This is a protected system process."));
            return false;
        }
        NtProcessFn fn = resolveNtProcessFunction(suspend);
        if (!fn) {
            setError(error, QStringLiteral("NtSuspendProcess / NtResumeProcess is not available."));
            return false;
        }
        HANDLE process = OpenProcess(PROCESS_SUSPEND_RESUME, FALSE, static_cast<DWORD>(pid));
        if (!process) {
            setError(error, winErrorMessage(GetLastError()));
            return false;
        }
        const LONG status = fn(process);
        CloseHandle(process);
        if (status < 0) {
            setError(error, QStringLiteral("NTSTATUS 0x%1")
                                .arg(static_cast<quint32>(status), 8, 16, QLatin1Char('0')));
            return false;
        }
        if (suspend) {
            m_suspendedPids.insert(pid);
        } else {
            m_suspendedPids.remove(pid);
        }
        return true;
    }

    QHash<QString, QString> m_userCache;
    QSet<qint64> m_suspendedPids;
};

} // namespace

std::unique_ptr<ProcessBackend> createPlatformBackend()
{
    return std::make_unique<WindowsBackend>();
}

} // namespace procpilot

#endif // Q_OS_WIN

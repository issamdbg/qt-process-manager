#pragma once

#include "ProcessInfo.h"

#include <QHash>
#include <QString>

#include <memory>

namespace procpilot {

/**
 * Platform abstraction for enumerating and controlling processes.
 *
 * Implementations:
 *   - Windows: Toolhelp32 + Win32 process/token APIs (ProcessBackendWindows.cpp)
 *   - Linux:   /proc filesystem + POSIX signals        (ProcessBackendLinux.cpp)
 *   - Demo:    deterministic synthetic dataset          (ProcessBackendDemo.cpp)
 */
class ProcessBackend {
public:
    virtual ~ProcessBackend() = default;

    /** Human-readable backend description shown in the UI (e.g. "Linux /proc"). */
    virtual QString backendName() const = 0;

    /** Raw snapshot; cpuPercent values may be left at 0 (ProcessSampler computes them). */
    virtual ProcessSnapshot rawSnapshot() = 0;

    /** Terminate a process. `force` maps to SIGKILL on Linux; Windows always uses TerminateProcess. */
    virtual bool terminateProcess(qint64 pid, bool force, QString *error) = 0;

    /** Suspend execution (NtSuspendProcess on Windows, SIGSTOP on Linux). */
    virtual bool suspendProcess(qint64 pid, QString *error) = 0;

    /** Resume a suspended process (NtResumeProcess on Windows, SIGCONT on Linux). */
    virtual bool resumeProcess(qint64 pid, QString *error) = 0;

    /** Create the backend for the current operating system. */
    static std::unique_ptr<ProcessBackend> createReal();

    /** Create the synthetic demo backend used by --demo, tests and screenshots. */
    static std::unique_ptr<ProcessBackend> createDemo();
};

/** Computes per-process and aggregate CPU percentages from consecutive snapshots. */
class ProcessSampler {
public:
    /**
     * Takes a raw snapshot and annotates CPU usage using the delta since the
     * previous call. `nowMsOverride` is used by tests for deterministic timing.
     */
    ProcessSnapshot sample(ProcessBackend &backend, qint64 nowMsOverride = 0);

    /** Forget previous samples (e.g. after switching backends). */
    void reset();

private:
    QHash<qint64, double> m_previousCpuSeconds;
    qint64 m_lastSampleMs = 0;
    bool m_hasPrevious = false;
};

// Implemented once per platform translation unit.
std::unique_ptr<ProcessBackend> createPlatformBackend();
std::unique_ptr<ProcessBackend> createDemoBackend();

} // namespace procpilot

#include "ProcessBackend.h"

#include <QDateTime>

namespace procpilot {

std::unique_ptr<ProcessBackend> ProcessBackend::createReal()
{
    return createPlatformBackend();
}

std::unique_ptr<ProcessBackend> ProcessBackend::createDemo()
{
    return createDemoBackend();
}

ProcessSnapshot ProcessSampler::sample(ProcessBackend &backend, qint64 nowMsOverride)
{
    const qint64 nowMs = nowMsOverride > 0 ? nowMsOverride : QDateTime::currentMSecsSinceEpoch();
    ProcessSnapshot snapshot = backend.rawSnapshot();

    const int cores = qMax(1, snapshot.system.logicalCpus);
    const double dtSeconds = (m_hasPrevious && nowMs > m_lastSampleMs)
                                 ? static_cast<double>(nowMs - m_lastSampleMs) / 1000.0
                                 : 0.0;

    QHash<qint64, double> next;
    next.reserve(snapshot.processes.size());
    double totalDelta = 0.0;

    for (ProcessInfo &info : snapshot.processes) {
        const auto it = m_previousCpuSeconds.constFind(info.pid);
        if (it != m_previousCpuSeconds.constEnd() && dtSeconds > 0.0) {
            const double delta = info.cpuSeconds - it.value();
            if (delta > 0.0) {
                info.cpuPercent = qBound(0.0, (delta / (dtSeconds * cores)) * 100.0, 100.0);
                totalDelta += delta;
            } else {
                info.cpuPercent = 0.0;
            }
        } else {
            // First time we see this PID: no reliable delta yet.
            info.cpuPercent = 0.0;
        }
        next.insert(info.pid, info.cpuSeconds);
    }

    if (m_hasPrevious && dtSeconds > 0.0) {
        snapshot.system.cpuPercent =
            qBound(0.0, (totalDelta / (dtSeconds * cores)) * 100.0, 100.0);
    } else {
        snapshot.system.cpuPercent = 0.0;
    }

    m_previousCpuSeconds = std::move(next);
    m_lastSampleMs = nowMs;
    m_hasPrevious = true;
    snapshot.timestampMs = nowMs;
    return snapshot;
}

void ProcessSampler::reset()
{
    m_previousCpuSeconds.clear();
    m_lastSampleMs = 0;
    m_hasPrevious = false;
}

} // namespace procpilot

#if !defined(Q_OS_WIN) && !defined(Q_OS_LINUX)
#include <QObject>

namespace procpilot {
namespace {

class UnsupportedBackend final : public ProcessBackend {
public:
    QString backendName() const override { return QStringLiteral("Unsupported platform"); }

    ProcessSnapshot rawSnapshot() override
    {
        ProcessSnapshot snapshot;
        snapshot.system.logicalCpus = 1;
        snapshot.platformNote = QStringLiteral(
            "ProcPilot currently supports Windows and Linux. "
            "macOS and other platforms are not implemented yet.");
        return snapshot;
    }

    bool terminateProcess(qint64, bool, QString *error) override
    {
        return fail(error);
    }
    bool suspendProcess(qint64, QString *error) override { return fail(error); }
    bool resumeProcess(qint64, QString *error) override { return fail(error); }

private:
    static bool fail(QString *error)
    {
        if (error) {
            *error = QStringLiteral("This platform is not supported.");
        }
        return false;
    }
};

} // namespace

std::unique_ptr<ProcessBackend> createPlatformBackend()
{
    return std::make_unique<UnsupportedBackend>();
}

} // namespace procpilot
#endif

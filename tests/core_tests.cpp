// Zero-dependency unit tests for the ProcPilot core library.

#include "Exporter.h"
#include "Format.h"
#include "ProcessBackend.h"
#include "ProcessFilterProxyModel.h"
#include "ProcessTableModel.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

#include <cstdio>

using namespace procpilot;

namespace {

int g_checks = 0;
int g_failures = 0;

#define CHECK(condition)                                                               \
    do {                                                                               \
        ++g_checks;                                                                    \
        if (!(condition)) {                                                            \
            ++g_failures;                                                              \
            std::fprintf(stderr, "FAIL %s:%d  %s\n", __FILE__, __LINE__, #condition);  \
        }                                                                              \
    } while (false)

const ProcessInfo *findPid(const ProcessSnapshot &snapshot, qint64 pid)
{
    for (const ProcessInfo &info : snapshot.processes) {
        if (info.pid == pid) {
            return &info;
        }
    }
    return nullptr;
}

ProcessInfo sampleProcess()
{
    ProcessInfo info;
    info.pid = 6210;
    info.ppid = 4242;
    info.name = QStringLiteral("chrome.exe");
    info.user = QStringLiteral("alice");
    info.path = QStringLiteral("C:\\Program Files\\Google\\Chrome\\chrome.exe");
    info.commandLine = QStringLiteral("chrome.exe --profile-directory=Default");
    info.status = ProcessStatus::Running;
    info.priority = QStringLiteral("Normal");
    info.threads = 42;
    info.cpuPercent = 4.8;
    info.cpuSeconds = 1120.5;
    info.memoryBytes = 286ULL * 1024ULL * 1024ULL;
    info.virtualBytes = 780ULL * 1024ULL * 1024ULL;
    info.startEpochSecs = 1795000000;
    info.system = false;
    return info;
}

class FakeBackend final : public ProcessBackend {
public:
    FakeBackend()
    {
        info.pid = 42;
        info.ppid = 1;
        info.name = QStringLiteral("fake-worker");
        info.user = QStringLiteral("root");
        info.status = ProcessStatus::Running;
        info.cpuSeconds = 10.0;
    }

    QString backendName() const override { return QStringLiteral("fake"); }

    ProcessSnapshot rawSnapshot() override
    {
        ProcessSnapshot snapshot;
        snapshot.system.logicalCpus = 4;
        snapshot.processes.append(info);
        return snapshot;
    }

    bool terminateProcess(qint64, bool, QString *) override { return true; }
    bool suspendProcess(qint64, QString *) override { return true; }
    bool resumeProcess(qint64, QString *) override { return true; }

    ProcessInfo info;
};

void testFormat()
{
    CHECK(formatBytes(0) == QStringLiteral("0 B"));
    CHECK(formatBytes(1023) == QStringLiteral("1023 B"));
    CHECK(formatBytes(1536) == QStringLiteral("1.5 KB"));
    CHECK(formatBytes(1048576) == QStringLiteral("1.0 MB"));
    CHECK(formatBytes(3ULL * 1024ULL * 1024ULL * 1024ULL) == QStringLiteral("3.0 GB"));

    CHECK(formatDuration(0) == QStringLiteral("0s"));
    CHECK(formatDuration(45) == QStringLiteral("45s"));
    CHECK(formatDuration(125) == QStringLiteral("2m 05s"));
    CHECK(formatDuration(3661) == QStringLiteral("1h 01m"));
    CHECK(formatDuration(90061) == QStringLiteral("1d 01h 01m"));
    CHECK(formatDuration(-5) == QStringLiteral("0s"));

    CHECK(formatPercent(4.234) == QStringLiteral("4.2 %"));
    CHECK(formatPercent(-1.0) == QStringLiteral("0.0 %"));
    CHECK(formatStartTime(0) == QStringLiteral("—"));
}

void testFilterMatching()
{
    const ProcessInfo chrome = sampleProcess();

    CHECK(ProcessFilterProxyModel::matches(chrome, QString(), ProcessFilterProxyModel::Scope::All));
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("pid:6210"), ProcessFilterProxyModel::Scope::All));
    CHECK(!ProcessFilterProxyModel::matches(chrome, QStringLiteral("pid:621"), ProcessFilterProxyModel::Scope::All));
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("pid:62*"), ProcessFilterProxyModel::Scope::All));
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("ppid:4242"), ProcessFilterProxyModel::Scope::All));
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("name:chrome*"), ProcessFilterProxyModel::Scope::All));
    CHECK(!ProcessFilterProxyModel::matches(chrome, QStringLiteral("name:firefox"), ProcessFilterProxyModel::Scope::All));
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("user:ALICE"), ProcessFilterProxyModel::Scope::All));
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("path:chrome.exe"), ProcessFilterProxyModel::Scope::All));
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("status:run"), ProcessFilterProxyModel::Scope::All));
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("cmd:profile-directory"), ProcessFilterProxyModel::Scope::All));
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("-name:firefox"), ProcessFilterProxyModel::Scope::All));
    CHECK(!ProcessFilterProxyModel::matches(chrome, QStringLiteral("-name:chrome*"), ProcessFilterProxyModel::Scope::All));

    // Free text matches the PID, name, user, path and status.
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("6210"), ProcessFilterProxyModel::Scope::All));
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("chrome"), ProcessFilterProxyModel::Scope::All));
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("alice"), ProcessFilterProxyModel::Scope::All));
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("running"), ProcessFilterProxyModel::Scope::All));
    CHECK(!ProcessFilterProxyModel::matches(chrome, QStringLiteral("definitely-not-here"), ProcessFilterProxyModel::Scope::All));

    // Multiple terms are ANDed.
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("name:chrome* user:alice status:running"),
                                           ProcessFilterProxyModel::Scope::All));
    CHECK(!ProcessFilterProxyModel::matches(chrome, QStringLiteral("name:chrome* user:bob"),
                                            ProcessFilterProxyModel::Scope::All));

    // Unknown prefixes are treated as literal free text.
    CHECK(ProcessFilterProxyModel::matches(chrome, QStringLiteral("pid:not-a-pid"), ProcessFilterProxyModel::Scope::All) == false);
    CHECK(!ProcessFilterProxyModel::matches(chrome, QStringLiteral("weird:chrome"), ProcessFilterProxyModel::Scope::All));

    // Scope filtering uses the system flag.
    CHECK(ProcessFilterProxyModel::matches(chrome, QString(), ProcessFilterProxyModel::Scope::UserProcesses));
    CHECK(!ProcessFilterProxyModel::matches(chrome, QString(), ProcessFilterProxyModel::Scope::SystemProcesses));

    ProcessInfo rootProcess = chrome;
    rootProcess.system = true;
    CHECK(!ProcessFilterProxyModel::matches(rootProcess, QString(), ProcessFilterProxyModel::Scope::UserProcesses));
    CHECK(ProcessFilterProxyModel::matches(rootProcess, QString(), ProcessFilterProxyModel::Scope::SystemProcesses));
}

void testSampler()
{
    FakeBackend backend;
    ProcessSampler sampler;

    const ProcessSnapshot first = sampler.sample(backend, 1000);
    CHECK(first.processes.size() == 1);
    CHECK(first.processes.first().cpuPercent == 0.0);
    CHECK(first.system.cpuPercent == 0.0);
    CHECK(first.timestampMs == 1000);

    backend.info.cpuSeconds = 11.0; // +1 CPU second over 1 wall second on 4 cores = 25 %
    const ProcessSnapshot second = sampler.sample(backend, 2000);
    CHECK(qAbs(second.processes.first().cpuPercent - 25.0) < 0.0001);
    CHECK(qAbs(second.system.cpuPercent - 25.0) < 0.0001);

    // CPU time moving backwards (PID reuse) must not produce negative usage.
    backend.info.cpuSeconds = 2.0;
    const ProcessSnapshot third = sampler.sample(backend, 3000);
    CHECK(third.processes.first().cpuPercent == 0.0);

    sampler.reset();
    const ProcessSnapshot afterReset = sampler.sample(backend, 4000);
    CHECK(afterReset.processes.first().cpuPercent == 0.0);
}

void testDemoBackendAndActions()
{
    auto demo = ProcessBackend::createDemo();
    CHECK(demo != nullptr);
    CHECK(!demo->backendName().isEmpty());

    ProcessSnapshot snapshot = demo->rawSnapshot();
    CHECK(snapshot.processes.size() >= 55);
    CHECK(snapshot.system.logicalCpus == 12);
    CHECK(snapshot.system.totalMemoryBytes == 32ULL * 1024ULL * 1024ULL * 1024ULL);
    CHECK(snapshot.system.usedMemoryBytes > 0);
    CHECK(snapshot.system.usedMemoryBytes <= snapshot.system.totalMemoryBytes);

    const ProcessInfo *chrome = findPid(snapshot, 6210);
    CHECK(chrome != nullptr);
    if (chrome) {
        CHECK(chrome->name == QStringLiteral("chrome.exe"));
        CHECK(chrome->ppid == 4242);
        CHECK(chrome->threads == 42);
        CHECK(!chrome->system);
    }

    const ProcessInfo *system = findPid(snapshot, 4);
    CHECK(system != nullptr);
    if (system) {
        CHECK(system->system);
        CHECK(system->status == ProcessStatus::Running);
    }

    const ProcessInfo *suspended = findPid(snapshot, 8388);
    CHECK(suspended != nullptr);
    if (suspended) {
        CHECK(suspended->status == ProcessStatus::Suspended);
    }

    const ProcessInfo *zombie = findPid(snapshot, 8676);
    CHECK(zombie != nullptr);
    if (zombie) {
        CHECK(zombie->status == ProcessStatus::Zombie);
    }

    QString error;
    CHECK(!demo->terminateProcess(4, true, &error));
    CHECK(error.contains(QStringLiteral("protected"), Qt::CaseInsensitive));

    CHECK(demo->resumeProcess(8388, &error));
    snapshot = demo->rawSnapshot();
    const ProcessInfo *resumed = findPid(snapshot, 8388);
    CHECK(resumed != nullptr && resumed->status != ProcessStatus::Suspended);

    CHECK(demo->suspendProcess(6210, &error));
    snapshot = demo->rawSnapshot();
    const ProcessInfo *nowSuspended = findPid(snapshot, 6210);
    CHECK(nowSuspended != nullptr && nowSuspended->status == ProcessStatus::Suspended);

    const int beforeCount = snapshot.processes.size();
    CHECK(demo->terminateProcess(6210, true, &error));
    snapshot = demo->rawSnapshot();
    CHECK(snapshot.processes.size() == beforeCount - 1);
    CHECK(findPid(snapshot, 6210) == nullptr);

    CHECK(!demo->terminateProcess(6210, true, &error));
    CHECK(!error.isEmpty());

    // A new demo backend starts from the original dataset again.
    auto fresh = ProcessBackend::createDemo();
    CHECK(findPid(fresh->rawSnapshot(), 6210) != nullptr);
}

void testTableModelAndProxy()
{
    ProcessTableModel model;
    ProcessFilterProxyModel proxy;
    proxy.setSourceModel(&model);

    auto demo = ProcessBackend::createDemo();
    ProcessSnapshot snapshot = demo->rawSnapshot();
    model.setSnapshot(snapshot);

    CHECK(model.rowCount() == snapshot.processes.size());
    CHECK(model.columnCount() == ProcessTableModel::ColumnCount);
    CHECK(model.infoForPid(6210) != nullptr);
    CHECK(model.infoForPid(999999) == nullptr);

    int chromeRow = -1;
    for (int row = 0; row < snapshot.processes.size(); ++row) {
        if (snapshot.processes.at(row).pid == 6210) {
            chromeRow = row;
            break;
        }
    }
    CHECK(chromeRow >= 0);
    const QModelIndex nameIndex = model.index(chromeRow, ProcessTableModel::NameColumn);
    CHECK(nameIndex.data(Qt::DisplayRole).toString() == QStringLiteral("chrome.exe"));
    CHECK(nameIndex.data(NameRole).toString() == QStringLiteral("chrome.exe"));
    CHECK(nameIndex.data(PidRole).toLongLong() == 6210);

    CHECK(proxy.rowCount() == model.rowCount());

    proxy.setQuery(QStringLiteral("name:chrome*"));
    CHECK(proxy.rowCount() == 5);
    for (int row = 0; row < proxy.rowCount(); ++row) {
        CHECK(proxy.index(row, ProcessTableModel::NameColumn).data(NameRole).toString().startsWith(QStringLiteral("chrome")));
    }

    proxy.setQuery(QStringLiteral("pid:6210"));
    CHECK(proxy.rowCount() == 1);
    CHECK(proxy.index(0, ProcessTableModel::PidColumn).data(PidRole).toLongLong() == 6210);

    proxy.setQuery(QStringLiteral("pid:62*"));
    CHECK(proxy.rowCount() == 2);
    proxy.setQuery(QStringLiteral("pid:625*"));
    CHECK(proxy.rowCount() == 1);
    CHECK(proxy.index(0, ProcessTableModel::PidColumn).data(PidRole).toLongLong() == 6256);

    proxy.setQuery(QStringLiteral("6210"));
    CHECK(proxy.rowCount() == 1);

    proxy.setQuery(QStringLiteral("pid:6210 user:SYSTEM"));
    CHECK(proxy.rowCount() == 0);

    proxy.setQuery(QStringLiteral("user:Admin status:running"));
    CHECK(proxy.rowCount() > 0);
    for (int row = 0; row < proxy.rowCount(); ++row) {
        CHECK(proxy.index(row, ProcessTableModel::UserColumn).data(UserRole).toString() == QStringLiteral("Admin"));
        CHECK(proxy.index(row, ProcessTableModel::StatusColumn).data(StatusRole).toString() == QStringLiteral("Running"));
    }

    proxy.setQuery(QString());
    const int allCount = proxy.rowCount();
    proxy.setScope(ProcessFilterProxyModel::Scope::UserProcesses);
    CHECK(proxy.rowCount() > 0 && proxy.rowCount() < allCount);
    for (int row = 0; row < proxy.rowCount(); ++row) {
        CHECK(!proxy.index(row, 0).data(SystemRole).toBool());
    }
    proxy.setScope(ProcessFilterProxyModel::Scope::SystemProcesses);
    CHECK(proxy.rowCount() > 0);
    for (int row = 0; row < proxy.rowCount(); ++row) {
        CHECK(proxy.index(row, 0).data(SystemRole).toBool());
    }
    proxy.setScope(ProcessFilterProxyModel::Scope::All);
    CHECK(proxy.rowCount() == allCount);

    proxy.setStatusFilter(static_cast<int>(ProcessStatus::Suspended));
    CHECK(proxy.rowCount() == 1);
    CHECK(proxy.index(0, 0).data(PidRole).toLongLong() == 8388);
    proxy.setStatusFilter(-1);
    CHECK(proxy.rowCount() == allCount);

    proxy.sort(ProcessTableModel::MemoryColumn, Qt::DescendingOrder);
    CHECK(proxy.index(0, 0).data(PidRole).toLongLong() == 8140); // sqlservr.exe uses the most memory

    proxy.sort(ProcessTableModel::CpuColumn, Qt::DescendingOrder);
    CHECK(proxy.index(0, 0).data(CpuRole).toDouble() == 0.0); // raw snapshot has no CPU delta yet

    proxy.sort(ProcessTableModel::PidColumn, Qt::AscendingOrder);
    CHECK(proxy.index(0, 0).data(PidRole).toLongLong() == 4);

    // A filtered PID lookup like the one used by the search box.
    proxy.setQuery(QStringLiteral("pid:6256"));
    CHECK(proxy.rowCount() == 1);
    CHECK(proxy.index(0, ProcessTableModel::NameColumn).data(NameRole).toString() == QStringLiteral("chrome.exe"));
}

void testExporter()
{
    ProcessInfo info = sampleProcess();
    info.name = QStringLiteral("a,b\"c");
    info.status = ProcessStatus::Suspended;
    info.cpuPercent = 12.345;

    QList<ProcessInfo> rows;
    rows.append(info);

    const QString csv = Exporter::toCsv(rows);
    CHECK(csv.startsWith(QStringLiteral(
        "pid,ppid,name,user,status,priority,threads,cpu_percent,memory_bytes,virtual_bytes,"
        "io_read_bytes,io_write_bytes,started_at,path,command_line\n")));
    CHECK(csv.contains(QStringLiteral("\"a,b\"\"c\"")));
    CHECK(csv.contains(QStringLiteral("Suspended")));
    CHECK(csv.contains(QStringLiteral("12.35")));

    const QString json = Exporter::toJson(rows);
    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(json.toUtf8(), &parseError);
    CHECK(parseError.error == QJsonParseError::NoError);
    CHECK(document.isObject());
    const QJsonObject root = document.object();
    CHECK(root.value(QStringLiteral("count")).toInt() == 1);
    const QJsonArray processes = root.value(QStringLiteral("processes")).toArray();
    CHECK(processes.size() == 1);
    const QJsonObject object = processes.at(0).toObject();
    CHECK(object.value(QStringLiteral("pid")).toInt() == 6210);
    CHECK(object.value(QStringLiteral("name")).toString() == QStringLiteral("a,b\"c"));
    CHECK(object.value(QStringLiteral("status")).toString() == QStringLiteral("Suspended"));
    CHECK(object.value(QStringLiteral("cpuPercent")).toDouble() == 12.35);
    CHECK(object.value(QStringLiteral("system")).toBool() == false);
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    testFormat();
    testFilterMatching();
    testSampler();
    testDemoBackendAndActions();
    testTableModelAndProxy();
    testExporter();

    if (g_failures == 0) {
        std::printf("PASS  procpilot_core_tests (%d checks)\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "FAILED  procpilot_core_tests (%d of %d checks failed)\n", g_failures, g_checks);
    return 1;
}

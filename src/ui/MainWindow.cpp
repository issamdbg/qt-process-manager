#include "MainWindow.h"

#include "Theme.h"
#include "UsageBarDelegate.h"
#include "ProcessDetailsPanel.h"
#include "core/Exporter.h"
#include "core/Format.h"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTableView>
#include <QTextBrowser>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>

#include <functional>

namespace procpilot {
namespace {

void makeStatChip(QHBoxLayout *layout, const QString &key, int minWidth, QLabel *&valueOut)
{
    auto *chip = new QFrame;
    chip->setObjectName("statChip");
    chip->setMinimumWidth(minWidth);

    auto *chipLayout = new QVBoxLayout(chip);
    chipLayout->setContentsMargins(12, 6, 12, 6);
    chipLayout->setSpacing(0);

    auto *keyLabel = new QLabel(key);
    keyLabel->setObjectName("statKey");
    auto *valueLabel = new QLabel(QStringLiteral("—"));
    valueLabel->setObjectName("statValue");

    chipLayout->addWidget(keyLabel);
    chipLayout->addWidget(valueLabel);
    layout->addWidget(chip);
    valueOut = valueLabel;
}

QString codeSpan(const QString &text)
{
    return QStringLiteral("<span style=\"font-family:Consolas,'DejaVu Sans Mono',monospace;color:#7dd3fc;\">%1</span>")
        .arg(text.toHtmlEscaped());
}

} // namespace

MainWindow::MainWindow(bool demoMode, QWidget *parent)
    : QMainWindow(parent)
    , m_backend(demoMode ? ProcessBackend::createDemo() : ProcessBackend::createReal())
    , m_model(new ProcessTableModel(this))
    , m_proxy(new ProcessFilterProxyModel(this))
    , m_demoMode(demoMode)
{
    m_proxy->setSourceModel(m_model);

    setWindowTitle(demoMode ? QStringLiteral("ProcPilot — Process Manager (Demo)")
                            : QStringLiteral("ProcPilot — Process Manager"));
    setWindowIcon(theme::appIcon());
    resize(1480, 920);
    setMinimumSize(1100, 700);

    m_timer = new QTimer(this);
    m_timer->setInterval(m_refreshIntervalMs);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::refreshNow);
    m_timer->start();

    buildUi();
    refreshNow();
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi()
{
    buildMenus();

    auto *root = new QWidget;
    root->setObjectName("root");
    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(16, 12, 16, 10);
    rootLayout->setSpacing(12);

    rootLayout->addWidget(buildHeader());
    rootLayout->addWidget(buildSearchBar());

    auto *splitter = new QSplitter(Qt::Horizontal);
    splitter->setChildrenCollapsible(false);
    splitter->setHandleWidth(10);

    auto *tablePanel = new QFrame;
    tablePanel->setObjectName("panel");
    auto *tableLayout = new QVBoxLayout(tablePanel);
    tableLayout->setContentsMargins(8, 8, 8, 8);
    tableLayout->setSpacing(0);

    m_table = new QTableView;
    m_table->setObjectName("processTable");
    m_table->setModel(m_proxy);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setSortingEnabled(true);
    m_table->setWordWrap(false);
    m_table->setCornerButtonEnabled(false);
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);
    m_table->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(34);
    m_table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);

    auto *header = m_table->horizontalHeader();
    header->setHighlightSections(false);
    header->setSortIndicatorShown(true);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setMinimumSectionSize(54);
    header->setSectionResizeMode(QHeaderView::Interactive);
    header->setSectionResizeMode(ProcessTableModel::PathColumn, QHeaderView::Stretch);
    header->resizeSection(ProcessTableModel::PidColumn, 78);
    header->resizeSection(ProcessTableModel::NameColumn, 184);
    header->resizeSection(ProcessTableModel::CpuColumn, 112);
    header->resizeSection(ProcessTableModel::MemoryColumn, 112);
    header->resizeSection(ProcessTableModel::ThreadsColumn, 78);
    header->resizeSection(ProcessTableModel::StatusColumn, 104);
    header->resizeSection(ProcessTableModel::UserColumn, 152);
    m_table->sortByColumn(ProcessTableModel::CpuColumn, Qt::DescendingOrder);

    m_cpuDelegate = new UsageBarDelegate(UsageBarDelegate::Kind::Cpu, this);
    m_memoryDelegate = new UsageBarDelegate(UsageBarDelegate::Kind::Memory, this);
    m_table->setItemDelegateForColumn(ProcessTableModel::CpuColumn, m_cpuDelegate);
    m_table->setItemDelegateForColumn(ProcessTableModel::MemoryColumn, m_memoryDelegate);

    tableLayout->addWidget(m_table);

    m_details = new ProcessDetailsPanel;
    m_details->setMinimumWidth(410);
    m_details->setMaximumWidth(500);

    splitter->addWidget(tablePanel);
    splitter->addWidget(m_details);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 0);
    splitter->setSizes({1000, 430});

    rootLayout->addWidget(splitter, 1);
    setCentralWidget(root);

    auto *sb = statusBar();
    sb->setSizeGripEnabled(false);
    m_statusLeft = new QLabel(QStringLiteral("Loading processes..."));
    m_statusRight = new QLabel;
    m_statusRight->setObjectName("statusRight");
    sb->addWidget(m_statusLeft, 1);
    sb->addPermanentWidget(m_statusRight);

    // ------------------------------------------------------------- connections
    connect(m_searchEdit, &QLineEdit::textChanged, this, &MainWindow::onQueryChanged);
    connect(m_scopeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onScopeChanged);
    connect(m_statusCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onStatusChanged);
    connect(m_intervalCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onRefreshIntervalChanged);
    connect(m_refreshButton, &QPushButton::clicked, this, &MainWindow::refreshNow);

    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MainWindow::onSelectionChanged);
    connect(m_table, &QTableView::customContextMenuRequested,
            this, &MainWindow::onTableContextMenu);

    connect(m_details, &ProcessDetailsPanel::terminateRequested,
            this, &MainWindow::terminateSelected);
    connect(m_details, &ProcessDetailsPanel::suspendRequested,
            this, &MainWindow::suspendSelected);
    connect(m_details, &ProcessDetailsPanel::resumeRequested,
            this, &MainWindow::resumeSelected);
    connect(m_details, &ProcessDetailsPanel::copyRequested,
            this, &MainWindow::copySelectedDetails);
}

QWidget *MainWindow::buildHeader()
{
    auto *header = new QFrame;
    header->setObjectName("header");
    auto *layout = new QHBoxLayout(header);
    layout->setContentsMargins(18, 13, 18, 13);
    layout->setSpacing(14);

    auto *logo = new QLabel;
    logo->setPixmap(theme::logoPixmap(42));
    logo->setFixedSize(42, 42);
    layout->addWidget(logo);

    auto *titleColumn = new QVBoxLayout;
    titleColumn->setSpacing(1);
    auto *title = new QLabel(QStringLiteral("ProcPilot"));
    title->setObjectName("appTitle");
    titleColumn->addWidget(title);

    auto *subtitleRow = new QHBoxLayout;
    subtitleRow->setSpacing(8);
    auto *subtitle = new QLabel(QStringLiteral("Process manager for Windows & Linux"));
    subtitle->setObjectName("appSubtitle");
    subtitleRow->addWidget(subtitle);
    m_demoBadge = new QLabel(QStringLiteral("DEMO DATA"));
    m_demoBadge->setObjectName("demoBadge");
    m_demoBadge->setToolTip(QStringLiteral("Synthetic dataset — no real processes are touched"));
    m_demoBadge->setVisible(m_demoMode);
    subtitleRow->addWidget(m_demoBadge);
    subtitleRow->addStretch(1);
    titleColumn->addLayout(subtitleRow);
    layout->addLayout(titleColumn);
    layout->addStretch(1);

    makeStatChip(layout, QStringLiteral("CPU"), 88, m_cpuChip);
    makeStatChip(layout, QStringLiteral("MEMORY"), 170, m_memoryChip);
    makeStatChip(layout, QStringLiteral("PROCESSES"), 88, m_processChip);
    makeStatChip(layout, QStringLiteral("UPTIME"), 108, m_uptimeChip);

    m_intervalCombo = new QComboBox;
    m_intervalCombo->addItems({QStringLiteral("Every 1s"), QStringLiteral("Every 2s"),
                               QStringLiteral("Every 5s"), QStringLiteral("Paused")});
    m_intervalCombo->setToolTip(QStringLiteral("Auto-refresh interval"));
    m_intervalCombo->setMinimumWidth(110);
    layout->addWidget(m_intervalCombo);

    m_refreshButton = new QPushButton(QStringLiteral("Refresh"));
    m_refreshButton->setObjectName("ghostButton");
    m_refreshButton->setToolTip(QStringLiteral("Refresh now (F5)"));
    layout->addWidget(m_refreshButton);

    return header;
}

QWidget *MainWindow::buildSearchBar()
{
    auto *bar = new QWidget;
    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(2, 0, 2, 0);
    layout->setSpacing(8);

    m_searchEdit = new QLineEdit;
    m_searchEdit->setObjectName("searchEdit");
    m_searchEdit->setPlaceholderText(
        QStringLiteral("Search PID, name, user, path or command...  (pid:6210 · name:chrome*)"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setMinimumWidth(320);
    m_searchEdit->setMinimumHeight(36);
    m_searchEdit->setToolTip(QStringLiteral(
        "Free text matches PID, name, user, path or status.\n"
        "Filters: pid:6210  pid:62*  name:chrome*  user:Admin  path:system32  status:suspended  cmd:--port  -name:svchost"));
    layout->addWidget(m_searchEdit, 1);

    m_scopeCombo = new QComboBox;
    m_scopeCombo->addItems({QStringLiteral("All processes"), QStringLiteral("User processes"),
                            QStringLiteral("System processes")});
    m_scopeCombo->setMinimumWidth(146);
    m_scopeCombo->setToolTip(QStringLiteral("Filter by process owner (system = root / SYSTEM / service accounts)"));
    layout->addWidget(m_scopeCombo);

    m_statusCombo = new QComboBox;
    m_statusCombo->addItems({QStringLiteral("Any status"), QStringLiteral("Running"),
                             QStringLiteral("Sleeping"), QStringLiteral("Suspended"),
                             QStringLiteral("Zombie"), QStringLiteral("Idle"),
                             QStringLiteral("Unknown")});
    m_statusCombo->setMinimumWidth(126);
    m_statusCombo->setToolTip(QStringLiteral("Filter by process status"));
    layout->addWidget(m_statusCombo);

    auto *exportCsvButton = new QPushButton(QStringLiteral("Export CSV"));
    exportCsvButton->setObjectName("ghostButton");
    exportCsvButton->setToolTip(QStringLiteral("Export the filtered view as CSV (Ctrl+Shift+C)"));
    layout->addWidget(exportCsvButton);

    auto *exportJsonButton = new QPushButton(QStringLiteral("Export JSON"));
    exportJsonButton->setObjectName("ghostButton");
    exportJsonButton->setToolTip(QStringLiteral("Export the filtered view as JSON (Ctrl+Shift+J)"));
    layout->addWidget(exportJsonButton);

    connect(exportCsvButton, &QPushButton::clicked, this, &MainWindow::exportCsv);
    connect(exportJsonButton, &QPushButton::clicked, this, &MainWindow::exportJson);

    return bar;
}

void MainWindow::buildMenus()
{
    const auto addAction = [this](QMenu *menu, const QString &text, const QKeySequence &shortcut,
                                  std::function<void()> handler) {
        auto *action = new QAction(text, this);
        if (!shortcut.isEmpty()) {
            action->setShortcut(shortcut);
        }
        connect(action, &QAction::triggered, this, [handler]() { handler(); });
        menu->addAction(action);
        return action;
    };

    QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("&File"));
    addAction(fileMenu, QStringLiteral("&Export CSV..."), QKeySequence(QStringLiteral("Ctrl+Shift+C")),
              [this]() { exportCsv(); });
    addAction(fileMenu, QStringLiteral("Export &JSON..."), QKeySequence(QStringLiteral("Ctrl+Shift+J")),
              [this]() { exportJson(); });
    fileMenu->addSeparator();
    addAction(fileMenu, QStringLiteral("&Quit"), QKeySequence(QStringLiteral("Ctrl+Q")),
              [this]() { close(); });

    QMenu *viewMenu = menuBar()->addMenu(QStringLiteral("&View"));
    addAction(viewMenu, QStringLiteral("&Refresh now"), QKeySequence(QStringLiteral("F5")),
              [this]() { refreshNow(); });
    addAction(viewMenu, QStringLiteral("Focus &search"), QKeySequence(QStringLiteral("Ctrl+F")),
              [this]() { focusSearch(); });

    QMenu *helpMenu = menuBar()->addMenu(QStringLiteral("&Help"));
    addAction(helpMenu, QStringLiteral("&Search syntax"), QKeySequence(), [this]() { showSearchHelp(); });
    addAction(helpMenu, QStringLiteral("&Keyboard shortcuts"), QKeySequence(), [this]() { showShortcuts(); });
    helpMenu->addSeparator();
    addAction(helpMenu, QStringLiteral("&About ProcPilot"), QKeySequence(), [this]() { showAbout(); });
}

void MainWindow::focusSearch()
{
    m_searchEdit->setFocus();
    m_searchEdit->selectAll();
}

void MainWindow::refreshNow()
{
    if (m_suppressRefresh) {
        return;
    }

    QElapsedTimer timer;
    timer.start();

    const qint64 keepPid = selectedPid();
    ProcessSnapshot snapshot = m_sampler.sample(*m_backend);

    double maxCpu = 1.0;
    double maxMemory = 1.0;
    for (const ProcessInfo &info : snapshot.processes) {
        maxCpu = qMax(maxCpu, info.cpuPercent);
        maxMemory = qMax(maxMemory, static_cast<double>(info.memoryBytes));
    }
    m_cpuDelegate->setMaxValue(qMax(10.0, maxCpu * 1.1));
    m_memoryDelegate->setMaxValue(maxMemory * 1.05);

    m_model->setSnapshot(snapshot);

    if (keepPid > 0) {
        selectPidInternal(keepPid, false);
    }
    updateDetails();
    refreshSummary();
    updateVisibleStatus();
    m_table->viewport()->update();

    m_statusRight->setText(QStringLiteral("Updated %1 · %2 ms · %3")
                               .arg(QTime::currentTime().toString(QStringLiteral("HH:mm:ss")))
                               .arg(timer.elapsed())
                               .arg(m_backend->backendName()));
}

void MainWindow::refreshSummary()
{
    const ProcessSnapshot &snapshot = m_model->snapshot();
    const SystemInfo &system = snapshot.system;

    m_cpuChip->setText(formatPercent(system.cpuPercent));
    m_cpuChip->setToolTip(QStringLiteral("Aggregate CPU usage across %1 logical CPUs").arg(system.logicalCpus));

    const int memoryPercent = system.totalMemoryBytes > 0
                                  ? static_cast<int>(qRound(100.0 * static_cast<double>(system.usedMemoryBytes)
                                                            / static_cast<double>(system.totalMemoryBytes)))
                                  : 0;
    m_memoryChip->setText(QStringLiteral("%1 / %2").arg(formatBytes(system.usedMemoryBytes),
                                                        formatBytes(system.totalMemoryBytes)));
    m_memoryChip->setToolTip(QStringLiteral("%1% of physical memory used").arg(memoryPercent));

    m_processChip->setText(QString::number(snapshot.processes.size()));
    m_processChip->setToolTip(QStringLiteral("Processes in the latest snapshot"));

    m_uptimeChip->setText(formatDuration(system.uptimeSecs));
    m_uptimeChip->setToolTip(QStringLiteral("System uptime"));
}

void MainWindow::updateVisibleStatus()
{
    const int total = m_model->rowCount();
    const int visible = m_proxy->rowCount();
    if (visible == total) {
        m_statusLeft->setText(QStringLiteral("%1 processes").arg(total));
    } else {
        m_statusLeft->setText(QStringLiteral("Showing %1 of %2 processes").arg(visible).arg(total));
    }
}

const ProcessInfo *MainWindow::selectedProcess() const
{
    const qint64 pid = selectedPid();
    return pid > 0 ? m_model->infoForPid(pid) : nullptr;
}

qint64 MainWindow::selectedPid() const
{
    if (!m_table || !m_table->selectionModel()) {
        return 0;
    }
    const QModelIndexList rows = m_table->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        return 0;
    }
    return rows.first().data(PidRole).toLongLong();
}

bool MainWindow::selectPidInternal(qint64 pid, bool scroll)
{
    if (pid <= 0 || !m_table->selectionModel()) {
        return false;
    }
    for (int row = 0; row < m_proxy->rowCount(); ++row) {
        const QModelIndex index = m_proxy->index(row, ProcessTableModel::PidColumn);
        if (index.data(PidRole).toLongLong() == pid) {
            m_table->selectionModel()->setCurrentIndex(
                index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
            if (scroll) {
                m_table->scrollTo(index, QAbstractItemView::PositionAtCenter);
            }
            return true;
        }
    }
    return false;
}

void MainWindow::selectPid(qint64 pid, bool scroll)
{
    selectPidInternal(pid, scroll);
    updateDetails();
}

void MainWindow::updateDetails()
{
    if (!m_details) {
        return;
    }
    const ProcessInfo *info = selectedProcess();
    if (info) {
        m_details->setProcess(info, !m_demoMode);
    } else {
        m_details->clearSelection();
    }
}

void MainWindow::onSelectionChanged()
{
    updateDetails();
}

void MainWindow::applyQuery(const QString &query)
{
    if (m_searchEdit) {
        m_searchEdit->setText(query);
    }
}

void MainWindow::applyScope(int index)
{
    if (m_scopeCombo && index >= 0 && index < m_scopeCombo->count()) {
        m_scopeCombo->setCurrentIndex(index);
    }
}

void MainWindow::applyStatus(int index)
{
    if (m_statusCombo && index >= 0 && index < m_statusCombo->count()) {
        m_statusCombo->setCurrentIndex(index);
    }
}

void MainWindow::applySort(int column, Qt::SortOrder order)
{
    if (m_table && column >= 0 && column < ProcessTableModel::ColumnCount) {
        m_table->sortByColumn(column, order);
    }
}

void MainWindow::setAutoRefreshEnabled(bool enabled)
{
    if (enabled && m_refreshIntervalMs > 0) {
        m_timer->start(m_refreshIntervalMs);
    } else {
        m_timer->stop();
    }
}

void MainWindow::onQueryChanged(const QString &text)
{
    m_proxy->setQuery(text);
    updateDetails();
    updateVisibleStatus();
}

void MainWindow::onScopeChanged(int index)
{
    switch (index) {
    case 1:  m_proxy->setScope(ProcessFilterProxyModel::Scope::UserProcesses); break;
    case 2:  m_proxy->setScope(ProcessFilterProxyModel::Scope::SystemProcesses); break;
    default: m_proxy->setScope(ProcessFilterProxyModel::Scope::All); break;
    }
    updateDetails();
    updateVisibleStatus();
}

void MainWindow::onStatusChanged(int index)
{
    static const int statusMap[] = {-1, 0, 1, 2, 3, 4, 5};
    if (index < 0 || index >= static_cast<int>(sizeof(statusMap) / sizeof(statusMap[0]))) {
        return;
    }
    m_proxy->setStatusFilter(statusMap[index]);
    updateDetails();
    updateVisibleStatus();
}

void MainWindow::onRefreshIntervalChanged(int index)
{
    static const int intervals[] = {1000, 2000, 5000, 0};
    if (index < 0 || index >= static_cast<int>(sizeof(intervals) / sizeof(intervals[0]))) {
        return;
    }
    m_refreshIntervalMs = intervals[index];
    if (m_refreshIntervalMs > 0) {
        m_timer->start(m_refreshIntervalMs);
        statusBar()->showMessage(
            QStringLiteral("Auto-refresh every %1 second(s)").arg(m_refreshIntervalMs / 1000), 2200);
    } else {
        m_timer->stop();
        statusBar()->showMessage(
            QStringLiteral("Auto-refresh paused — press F5 or click Refresh to update"), 3000);
    }
}

void MainWindow::onTableContextMenu(const QPoint &pos)
{
    const QModelIndex index = m_table->indexAt(pos);
    if (!index.isValid()) {
        return;
    }
    m_table->selectionModel()->setCurrentIndex(
        index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    updateDetails();

    const ProcessInfo *info = selectedProcess();
    if (!info) {
        return;
    }
    const ProcessInfo target = *info;

    QMenu menu(this);
    QAction *suspendAction = menu.addAction(QStringLiteral("Suspend process"));
    suspendAction->setEnabled(target.status != ProcessStatus::Suspended
                              && target.status != ProcessStatus::Zombie);
    QAction *resumeAction = menu.addAction(QStringLiteral("Resume process"));
    resumeAction->setEnabled(target.status == ProcessStatus::Suspended);
    menu.addSeparator();
    QAction *terminateAction = menu.addAction(QStringLiteral("Terminate process..."));
    terminateAction->setEnabled(target.status != ProcessStatus::Zombie);
    menu.addSeparator();
    QAction *copyDetailsAction = menu.addAction(QStringLiteral("Copy details"));
    QAction *copyPidAction = menu.addAction(QStringLiteral("Copy PID (%1)").arg(target.pid));

    QAction *chosen = menu.exec(m_table->viewport()->mapToGlobal(pos));
    if (chosen == suspendAction) {
        suspendSelected();
    } else if (chosen == resumeAction) {
        resumeSelected();
    } else if (chosen == terminateAction) {
        terminateSelected();
    } else if (chosen == copyDetailsAction) {
        copySelectedDetails();
    } else if (chosen == copyPidAction) {
        QGuiApplication::clipboard()->setText(QString::number(target.pid));
        statusBar()->showMessage(QStringLiteral("Copied PID %1").arg(target.pid), 2500);
    }
}

void MainWindow::suspendSelected()
{
    const ProcessInfo *info = selectedProcess();
    if (!info) {
        return;
    }
    const ProcessInfo target = *info;
    if (target.status == ProcessStatus::Suspended || target.status == ProcessStatus::Zombie) {
        return;
    }
    if (!m_demoMode && target.pid == QCoreApplication::applicationPid()) {
        showError(QStringLiteral("Not allowed"), QStringLiteral("ProcPilot cannot suspend itself."));
        return;
    }

    if (target.system) {
        m_suppressRefresh = true;
        QMessageBox box(this);
        box.setWindowTitle(QStringLiteral("Suspend system process"));
        box.setIcon(QMessageBox::Warning);
        box.setText(QStringLiteral("Suspend \"%1\" (PID %2)?").arg(target.name).arg(target.pid));
        box.setInformativeText(QStringLiteral(
            "This process runs as a system account. Suspending it may make the system or services unstable."));
        QPushButton *confirm = box.addButton(QStringLiteral("Suspend"), QMessageBox::YesRole);
        confirm->setObjectName("warningButton");
        QPushButton *cancel = box.addButton(QStringLiteral("Cancel"), QMessageBox::RejectRole);
        box.setDefaultButton(cancel);
        box.setEscapeButton(cancel);
        box.exec();
        const bool accepted = box.clickedButton() == confirm;
        m_suppressRefresh = false;
        if (!accepted) {
            return;
        }
    }

    QString error;
    if (m_backend->suspendProcess(target.pid, &error)) {
        refreshNow();
        statusBar()->showMessage(QStringLiteral("Suspended \"%1\" (PID %2)").arg(target.name).arg(target.pid), 4000);
    } else {
        showError(QStringLiteral("Could not suspend \"%1\"").arg(target.name), error);
        refreshNow();
    }
}

void MainWindow::resumeSelected()
{
    const ProcessInfo *info = selectedProcess();
    if (!info) {
        return;
    }
    const ProcessInfo target = *info;
    if (target.status != ProcessStatus::Suspended) {
        return;
    }

    QString error;
    if (m_backend->resumeProcess(target.pid, &error)) {
        refreshNow();
        statusBar()->showMessage(QStringLiteral("Resumed \"%1\" (PID %2)").arg(target.name).arg(target.pid), 4000);
    } else {
        showError(QStringLiteral("Could not resume \"%1\"").arg(target.name), error);
        refreshNow();
    }
}

void MainWindow::terminateSelected()
{
    const ProcessInfo *info = selectedProcess();
    if (!info) {
        return;
    }
    const ProcessInfo target = *info;
    if (target.status == ProcessStatus::Zombie) {
        showError(QStringLiteral("Cannot terminate process"),
                  QStringLiteral("The selected process is already a zombie."));
        return;
    }
    if (!m_demoMode && target.pid == QCoreApplication::applicationPid()) {
        showError(QStringLiteral("Not allowed"), QStringLiteral("ProcPilot cannot terminate itself."));
        return;
    }

    m_suppressRefresh = true;
    QMessageBox box(this);
    box.setWindowTitle(QStringLiteral("Terminate process"));
    box.setIcon(QMessageBox::Warning);
    box.setText(QStringLiteral("Terminate \"%1\" (PID %2)?").arg(target.name).arg(target.pid));
    box.setInformativeText(m_demoMode
                               ? QStringLiteral("Demo mode: this only removes the process from the synthetic dataset.")
                               : QStringLiteral("Unsaved work in this process will be lost. Terminating a process cannot be undone."));
    QPushButton *confirm = box.addButton(QStringLiteral("Terminate"), QMessageBox::DestructiveRole);
    confirm->setObjectName("dangerButton");
    QPushButton *cancel = box.addButton(QStringLiteral("Cancel"), QMessageBox::RejectRole);
    box.setDefaultButton(cancel);
    box.setEscapeButton(cancel);
    box.exec();
    const bool accepted = box.clickedButton() == confirm;
    m_suppressRefresh = false;

    if (!accepted) {
        return;
    }

    QString error;
    if (m_backend->terminateProcess(target.pid, true, &error)) {
        refreshNow();
        statusBar()->showMessage(QStringLiteral("Terminated \"%1\" (PID %2)").arg(target.name).arg(target.pid), 4000);
    } else {
        showError(QStringLiteral("Could not terminate \"%1\"").arg(target.name), error);
        refreshNow();
    }
}

void MainWindow::copySelectedDetails()
{
    if (!m_details || !m_details->hasProcess()) {
        return;
    }
    QGuiApplication::clipboard()->setText(m_details->plainText());
    statusBar()->showMessage(QStringLiteral("Copied details for \"%1\"").arg(m_details->currentProcess().name), 3000);
}

QList<ProcessInfo> MainWindow::visibleProcesses() const
{
    QList<ProcessInfo> rows;
    rows.reserve(m_proxy->rowCount());
    for (int row = 0; row < m_proxy->rowCount(); ++row) {
        const qint64 pid = m_proxy->index(row, 0).data(PidRole).toLongLong();
        if (const ProcessInfo *info = m_model->infoForPid(pid)) {
            rows.append(*info);
        }
    }
    return rows;
}

void MainWindow::exportCsv()
{
    exportRows(false);
}

void MainWindow::exportJson()
{
    exportRows(true);
}

void MainWindow::exportRows(bool json)
{
    const QList<ProcessInfo> rows = visibleProcesses();
    if (rows.isEmpty()) {
        showError(QStringLiteral("Nothing to export"),
                  QStringLiteral("No processes match the current search and filters."));
        return;
    }

    const QString extension = json ? QStringLiteral("json") : QStringLiteral("csv");
    const QString filter = json ? QStringLiteral("JSON files (*.json);;All files (*)")
                                : QStringLiteral("CSV files (*.csv);;All files (*)");
    QString directory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (directory.isEmpty()) {
        directory = QDir::homePath();
    }
    const QString defaultName = QStringLiteral("procpilot-%1.%2")
                                    .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss")),
                                         extension);
    QString path = QFileDialog::getSaveFileName(
        this,
        json ? QStringLiteral("Export processes as JSON") : QStringLiteral("Export processes as CSV"),
        QDir(directory).filePath(defaultName),
        filter);
    if (path.isEmpty()) {
        return;
    }
    if (!path.endsWith(QLatin1Char('.') + extension, Qt::CaseInsensitive)) {
        path += QLatin1Char('.') + extension;
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        showError(QStringLiteral("Export failed"), file.errorString());
        return;
    }
    const QByteArray data = (json ? Exporter::toJson(rows) : Exporter::toCsv(rows)).toUtf8();
    if (file.write(data) != data.size() || !file.commit()) {
        showError(QStringLiteral("Export failed"), file.errorString());
        return;
    }

    statusBar()->showMessage(QStringLiteral("Exported %1 processes to %2")
                                 .arg(rows.size())
                                 .arg(QDir::toNativeSeparators(path)),
                             5000);
}

void MainWindow::showInfoDialog(const QString &title, const QString &html)
{
    QDialog dialog(this);
    dialog.setWindowTitle(title);
    dialog.setModal(true);
    dialog.resize(640, 540);

    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto *browser = new QTextBrowser(&dialog);
    browser->setObjectName("infoText");
    browser->setOpenExternalLinks(true);
    browser->setHtml(html);
    layout->addWidget(browser, 1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.exec();
}

void MainWindow::showSearchHelp()
{
    const QString tableOpen = QStringLiteral(
        "<table cellspacing=\"0\" cellpadding=\"5\" width=\"100%\">"
        "<tr><td style=\"color:#7c8db0;\"><b>Filter</b></td><td style=\"color:#7c8db0;\"><b>Meaning</b></td></tr>");
    QString html = QStringLiteral(
        "<h2 style=\"color:#f1f5f9;\">Search syntax</h2>"
        "<p style=\"color:#a7b6d0;\">Terms are case-insensitive and combined with <b>AND</b>. "
        "Wildcards (<code>*</code>) work in any value. Prefix a term with <code>-</code> to negate it.</p>");
    html += tableOpen;
    html += QStringLiteral("<tr><td>%1</td><td>Free text — matches PID, name, user, path or status</td></tr>").arg(codeSpan("6210"));
    html += QStringLiteral("<tr><td>%1</td><td>Exact PID (wildcards allowed, e.g. %2)</td></tr>").arg(codeSpan("pid:6210"), codeSpan("pid:62*"));
    html += QStringLiteral("<tr><td>%1</td><td>Parent PID</td></tr>").arg(codeSpan("ppid:4242"));
    html += QStringLiteral("<tr><td>%1</td><td>Process name (substring or wildcard)</td></tr>").arg(codeSpan("name:chrome*"));
    html += QStringLiteral("<tr><td>%1</td><td>Owning user</td></tr>").arg(codeSpan("user:Admin"));
    html += QStringLiteral("<tr><td>%1</td><td>Executable path</td></tr>").arg(codeSpan("path:system32"));
    html += QStringLiteral("<tr><td>%1</td><td>Status: running, sleeping, suspended, zombie, idle</td></tr>").arg(codeSpan("status:suspended"));
    html += QStringLiteral("<tr><td>%1</td><td>Command line</td></tr>").arg(codeSpan("cmd:--port"));
    html += QStringLiteral("<tr><td>%1</td><td>Exclude matches</td></tr>").arg(codeSpan("-name:svchost"));
    html += QStringLiteral("</table>");
    html += QStringLiteral(
        "<h3 style=\"color:#e2e8f0;\">Examples</h3>"
        "<p style=\"color:#a7b6d0;\">%1 — find a PID directly<br>"
        "%2 — Chrome processes running as Admin<br>"
        "%3 — user processes excluding system services<br>"
        "%4 — suspended processes only</p>")
        .arg(codeSpan("pid:6210"), codeSpan("name:chrome* user:Admin"),
             codeSpan("user:Admin status:running"), codeSpan("status:suspended"));
    html += QStringLiteral(
        "<p style=\"color:#7c8db0;\">Tip: the <b>Scope</b> and <b>Status</b> dropdowns combine with the search box, "
        "and clicking any column header sorts the filtered result.</p>");
    showInfoDialog(QStringLiteral("Search syntax"), html);
}

void MainWindow::showShortcuts()
{
    QString html = QStringLiteral("<h2 style=\"color:#f1f5f9;\">Keyboard shortcuts</h2>");
    html += QStringLiteral("<table cellspacing=\"0\" cellpadding=\"6\" width=\"100%\">");
    const auto row = [&html](const QString &keys, const QString &description) {
        html += QStringLiteral("<tr><td style=\"color:#7dd3fc;font-family:Consolas,monospace;\">%1</td><td>%2</td></tr>")
                    .arg(keys.toHtmlEscaped(), description);
    };
    row(QStringLiteral("Ctrl+F"), QStringLiteral("Focus the search box and select its text"));
    row(QStringLiteral("F5"), QStringLiteral("Refresh processes immediately"));
    row(QStringLiteral("Ctrl+Shift+C"), QStringLiteral("Export the filtered view as CSV"));
    row(QStringLiteral("Ctrl+Shift+J"), QStringLiteral("Export the filtered view as JSON"));
    row(QStringLiteral("Ctrl+Q"), QStringLiteral("Quit ProcPilot"));
    row(QStringLiteral("Right-click"), QStringLiteral("Context menu with suspend / resume / terminate / copy"));
    row(QStringLiteral("Click header"), QStringLiteral("Sort by PID, name, CPU, memory, threads, status, user or path"));
    html += QStringLiteral("</table>");
    showInfoDialog(QStringLiteral("Keyboard shortcuts"), html);
}

void MainWindow::showAbout()
{
    const QString html = QStringLiteral(
        "<h2 style=\"color:#f1f5f9;\">ProcPilot <span style=\"color:#7c8db0;font-size:13px;font-weight:400;\">v%1</span></h2>"
        "<p style=\"color:#a7b6d0;\">A fast, native process manager built with <b>Qt 6</b> and <b>C++17</b>.</p>"
        "<ul style=\"color:#cbd5e1;\">"
        "<li>Live process table with PID, name, CPU, memory, threads, status, user and path</li>"
        "<li>Instant search by PID or name, plus <code>pid:</code>, <code>name:</code>, <code>user:</code>, "
        "<code>path:</code>, <code>status:</code>, <code>cmd:</code> filters and wildcards</li>"
        "<li>Scope and status filters, column sorting and a details pane</li>"
        "<li>Suspend, resume and terminate processes with confirmation</li>"
        "<li>Export the filtered view to CSV or JSON</li>"
        "<li>Windows (Toolhelp32 / Win32) and Linux (/proc + POSIX signals) backends</li>"
        "<li>Demo dataset (<code>--demo</code>) for safe previews and screenshots</li>"
        "</ul>"
        "<p><a href=\"https://github.com/issamdbg/qt-process-manager\" style=\"color:#38bdf8;\">"
        "github.com/issamdbg/qt-process-manager</a></p>"
        "<p style=\"color:#7c8db0;\">MIT License © 2026 ISSAM (issamdbg)</p>")
        .arg(QCoreApplication::applicationVersion().toHtmlEscaped());
    showInfoDialog(QStringLiteral("About ProcPilot"), html);
}

void MainWindow::showError(const QString &title, const QString &message)
{
    QMessageBox box(this);
    box.setWindowTitle(QStringLiteral("ProcPilot"));
    box.setIcon(QMessageBox::Critical);
    box.setText(title);
    box.setInformativeText(message);
    box.setStandardButtons(QMessageBox::Ok);
    box.exec();
}

} // namespace procpilot

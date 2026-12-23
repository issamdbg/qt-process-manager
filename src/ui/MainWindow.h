#pragma once

#include "core/ProcessBackend.h"
#include "core/ProcessFilterProxyModel.h"
#include "core/ProcessInfo.h"
#include "core/ProcessTableModel.h"

#include <QList>
#include <QMainWindow>
#include <memory>

class QAction;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableView;
class QTimer;

namespace procpilot {

class ProcessDetailsPanel;
class UsageBarDelegate;

/** Top-level ProcPilot window: summary header, search/filter bar, table and details pane. */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(bool demoMode, QWidget *parent = nullptr);
    ~MainWindow() override;

    /** Take a sample, update the table and the details pane. */
    void refreshNow();

    // Helpers used by the CLI options and the automated screenshot mode.
    void applyQuery(const QString &query);
    void applyScope(int index);
    void applyStatus(int index);
    void selectPid(qint64 pid, bool scroll = true);
    void applySort(int column, Qt::SortOrder order);
    void setAutoRefreshEnabled(bool enabled);

private slots:
    void onSelectionChanged();
    void onRefreshIntervalChanged(int index);
    void onQueryChanged(const QString &text);
    void onScopeChanged(int index);
    void onStatusChanged(int index);
    void onTableContextMenu(const QPoint &pos);
    void terminateSelected();
    void suspendSelected();
    void resumeSelected();
    void copySelectedDetails();

private:
    void buildUi();
    QWidget *buildHeader();
    QWidget *buildSearchBar();
    void buildMenus();
    void refreshSummary();
    void updateDetails();
    void updateVisibleStatus();
    void focusSearch();

    const ProcessInfo *selectedProcess() const;
    qint64 selectedPid() const;
    bool selectPidInternal(qint64 pid, bool scroll);
    QList<ProcessInfo> visibleProcesses() const;

    void exportCsv();
    void exportJson();
    void exportRows(bool json);

    void showSearchHelp();
    void showShortcuts();
    void showAbout();
    void showInfoDialog(const QString &title, const QString &html);
    void showError(const QString &title, const QString &message);

    std::unique_ptr<ProcessBackend> m_backend;
    ProcessSampler m_sampler;
    ProcessTableModel *m_model = nullptr;
    ProcessFilterProxyModel *m_proxy = nullptr;

    QTableView *m_table = nullptr;
    ProcessDetailsPanel *m_details = nullptr;
    UsageBarDelegate *m_cpuDelegate = nullptr;
    UsageBarDelegate *m_memoryDelegate = nullptr;

    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_scopeCombo = nullptr;
    QComboBox *m_statusCombo = nullptr;
    QComboBox *m_intervalCombo = nullptr;
    QPushButton *m_refreshButton = nullptr;
    QTimer *m_timer = nullptr;

    QLabel *m_cpuChip = nullptr;
    QLabel *m_memoryChip = nullptr;
    QLabel *m_processChip = nullptr;
    QLabel *m_uptimeChip = nullptr;
    QLabel *m_demoBadge = nullptr;
    QLabel *m_statusLeft = nullptr;
    QLabel *m_statusRight = nullptr;

    int m_refreshIntervalMs = 1000;
    bool m_demoMode = false;
    bool m_suppressRefresh = false;
};

} // namespace procpilot

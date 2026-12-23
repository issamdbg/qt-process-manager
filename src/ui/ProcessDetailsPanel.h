#pragma once

#include "core/ProcessInfo.h"

#include <QFrame>

class QLabel;
class QPushButton;
class QStackedWidget;

namespace procpilot {

/** Right-hand details pane for the currently selected process. */
class ProcessDetailsPanel : public QFrame {
    Q_OBJECT

public:
    explicit ProcessDetailsPanel(QWidget *parent = nullptr);

    /** Show a process, or pass nullptr to return to the empty state. */
    void setProcess(const ProcessInfo *info, bool realMode);
    void clearSelection();

    bool hasProcess() const { return m_hasProcess; }
    const ProcessInfo &currentProcess() const { return m_info; }

    /** Plain-text summary used by "Copy details". */
    QString plainText() const;

signals:
    void terminateRequested();
    void suspendRequested();
    void resumeRequested();
    void copyRequested();

private:
    void repolish(QWidget *widget);

    QStackedWidget *m_stack = nullptr;

    QLabel *m_name = nullptr;
    QLabel *m_pidChip = nullptr;
    QLabel *m_statusChip = nullptr;
    QLabel *m_systemChip = nullptr;
    QLabel *m_modeNote = nullptr;

    QLabel *m_pid = nullptr;
    QLabel *m_ppid = nullptr;
    QLabel *m_user = nullptr;
    QLabel *m_priority = nullptr;
    QLabel *m_threads = nullptr;
    QLabel *m_started = nullptr;

    QLabel *m_cpu = nullptr;
    QLabel *m_cpuTime = nullptr;
    QLabel *m_memory = nullptr;
    QLabel *m_virtual = nullptr;
    QLabel *m_read = nullptr;
    QLabel *m_write = nullptr;

    QLabel *m_path = nullptr;
    QLabel *m_cmd = nullptr;

    QPushButton *m_terminate = nullptr;
    QPushButton *m_suspend = nullptr;
    QPushButton *m_resume = nullptr;
    QPushButton *m_copy = nullptr;

    ProcessInfo m_info;
    bool m_hasProcess = false;
};

} // namespace procpilot

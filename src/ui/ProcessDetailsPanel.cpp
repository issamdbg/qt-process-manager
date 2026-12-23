#include "ProcessDetailsPanel.h"

#include "core/Format.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QStyle>
#include <QVBoxLayout>

namespace procpilot {
namespace {

QFrame *createCard(const QString &title, const QString &objectName, QGridLayout *&gridOut)
{
    auto *card = new QFrame;
    card->setObjectName(objectName);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(13, 10, 13, 11);
    layout->setSpacing(6);

    auto *titleLabel = new QLabel(title);
    titleLabel->setObjectName("cardTitle");
    layout->addWidget(titleLabel);

    auto *grid = new QGridLayout;
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(5);
    grid->setColumnStretch(1, 1);
    layout->addLayout(grid);
    gridOut = grid;
    return card;
}

QString formatCpuSeconds(double seconds)
{
    if (seconds < 60.0) {
        return QStringLiteral("%1 s").arg(QString::number(seconds, 'f', 2));
    }
    return formatDuration(static_cast<qint64>(seconds));
}

QString orDash(const QString &value)
{
    return value.trimmed().isEmpty() ? QStringLiteral("—") : value;
}

QLabel *addMetric(QGridLayout *grid, int row, const QString &key)
{
    auto *keyLabel = new QLabel(key);
    keyLabel->setObjectName("metricKey");
    auto *valueLabel = new QLabel(QStringLiteral("—"));
    valueLabel->setObjectName("metricValue");
    valueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    grid->addWidget(keyLabel, row, 0, Qt::AlignLeft | Qt::AlignVCenter);
    grid->addWidget(valueLabel, row, 1, Qt::AlignRight | Qt::AlignVCenter);
    return valueLabel;
}

QLabel *addTextBlock(QGridLayout *grid, int row, const QString &key)
{
    auto *keyLabel = new QLabel(key);
    keyLabel->setObjectName("metricKey");
    auto *valueLabel = new QLabel(QStringLiteral("—"));
    valueLabel->setObjectName("monoValue");
    valueLabel->setWordWrap(true);
    valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    valueLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    valueLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    valueLabel->setMinimumWidth(0);
    grid->addWidget(keyLabel, row, 0, 1, 2);
    grid->addWidget(valueLabel, row + 1, 0, 1, 2);
    return valueLabel;
}

} // namespace

ProcessDetailsPanel::ProcessDetailsPanel(QWidget *parent)
    : QFrame(parent)
{
    setObjectName("detailsPanel");
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_stack = new QStackedWidget(this);
    root->addWidget(m_stack);

    // ---------------------------------------------------------------- empty page
    auto *placeholder = new QWidget;
    auto *placeholderLayout = new QVBoxLayout(placeholder);
    placeholderLayout->setContentsMargins(36, 36, 36, 36);
    placeholderLayout->setSpacing(12);
    placeholderLayout->addStretch(1);

    auto *emptyIcon = new QLabel(QStringLiteral("PID"));
    emptyIcon->setObjectName("emptyIcon");
    emptyIcon->setAlignment(Qt::AlignCenter);
    emptyIcon->setFixedSize(58, 58);

    auto *emptyTitle = new QLabel(QStringLiteral("No process selected"));
    emptyTitle->setObjectName("noSelectionTitle");
    emptyTitle->setAlignment(Qt::AlignHCenter);

    auto *emptyText = new QLabel(
        QStringLiteral("Select a row in the table to inspect its details, controls and command line.\n"
                       "Search by PID, name, user, path or status to narrow the list."));
    emptyText->setObjectName("noSelectionText");
    emptyText->setAlignment(Qt::AlignHCenter);
    emptyText->setWordWrap(true);

    placeholderLayout->addWidget(emptyIcon, 0, Qt::AlignHCenter);
    placeholderLayout->addWidget(emptyTitle, 0, Qt::AlignHCenter);
    placeholderLayout->addWidget(emptyText);
    placeholderLayout->addStretch(1);
    m_stack->addWidget(placeholder);

    // -------------------------------------------------------------- details page
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *content = new QWidget;
    content->setObjectName(QStringLiteral("detailsContent"));
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(16, 14, 16, 14);
    contentLayout->setSpacing(8);

    auto *eyebrow = new QLabel(QStringLiteral("PROCESS DETAILS"));
    eyebrow->setObjectName("eyebrow");
    contentLayout->addWidget(eyebrow);

    m_name = new QLabel(QStringLiteral("—"));
    m_name->setObjectName("processName");
    m_name->setWordWrap(true);
    contentLayout->addWidget(m_name);

    auto *chipRow = new QHBoxLayout;
    chipRow->setSpacing(6);
    m_pidChip = new QLabel(QStringLiteral("PID —"));
    m_pidChip->setObjectName("chipPid");
    m_statusChip = new QLabel(QStringLiteral("UNKNOWN"));
    m_statusChip->setObjectName("statusChip");
    m_statusChip->setProperty("state", QStringLiteral("unknown"));
    m_systemChip = new QLabel(QStringLiteral("SYSTEM"));
    m_systemChip->setObjectName("systemChip");
    m_systemChip->setToolTip(QStringLiteral("Runs as root / SYSTEM / a service account"));
    chipRow->addWidget(m_pidChip);
    chipRow->addWidget(m_statusChip);
    chipRow->addWidget(m_systemChip);
    chipRow->addStretch(1);
    contentLayout->addLayout(chipRow);

    auto *buttonGrid = new QGridLayout;
    buttonGrid->setHorizontalSpacing(8);
    buttonGrid->setVerticalSpacing(6);
    m_suspend = new QPushButton(QStringLiteral("Suspend"));
    m_suspend->setObjectName("warningButton");
    m_suspend->setToolTip(QStringLiteral("Pause the process (SIGSTOP / NtSuspendProcess)"));
    m_resume = new QPushButton(QStringLiteral("Resume"));
    m_resume->setToolTip(QStringLiteral("Continue a suspended process (SIGCONT / NtResumeProcess)"));
    m_terminate = new QPushButton(QStringLiteral("Terminate"));
    m_terminate->setObjectName("dangerButton");
    m_terminate->setToolTip(QStringLiteral("End the process (SIGKILL / TerminateProcess)"));
    m_copy = new QPushButton(QStringLiteral("Copy details"));
    m_copy->setObjectName("ghostButton");
    m_copy->setToolTip(QStringLiteral("Copy all details of this process to the clipboard"));
    buttonGrid->addWidget(m_suspend, 0, 0);
    buttonGrid->addWidget(m_resume, 0, 1);
    buttonGrid->addWidget(m_terminate, 1, 0);
    buttonGrid->addWidget(m_copy, 1, 1);
    buttonGrid->setColumnStretch(0, 1);
    buttonGrid->setColumnStretch(1, 1);
    contentLayout->addLayout(buttonGrid);

    m_modeNote = new QLabel;
    m_modeNote->setObjectName("sectionHint");
    m_modeNote->setWordWrap(true);
    contentLayout->addWidget(m_modeNote);

    // Overview card
    QGridLayout *overviewGrid = nullptr;
    QFrame *overviewCard = createCard(QStringLiteral("OVERVIEW"), QStringLiteral("card"), overviewGrid);
    m_pid = addMetric(overviewGrid, 0, QStringLiteral("PID"));
    m_ppid = addMetric(overviewGrid, 1, QStringLiteral("Parent PID"));
    m_user = addMetric(overviewGrid, 2, QStringLiteral("User"));
    m_priority = addMetric(overviewGrid, 3, QStringLiteral("Priority"));
    m_threads = addMetric(overviewGrid, 4, QStringLiteral("Threads"));
    m_started = addMetric(overviewGrid, 5, QStringLiteral("Started"));
    contentLayout->addWidget(overviewCard);

    // Resources card
    QGridLayout *resourcesGrid = nullptr;
    QFrame *resourcesCard = createCard(QStringLiteral("RESOURCES"), QStringLiteral("card"), resourcesGrid);
    m_cpu = addMetric(resourcesGrid, 0, QStringLiteral("CPU usage"));
    m_cpuTime = addMetric(resourcesGrid, 1, QStringLiteral("CPU time"));
    m_memory = addMetric(resourcesGrid, 2, QStringLiteral("Memory (RSS)"));
    m_virtual = addMetric(resourcesGrid, 3, QStringLiteral("Virtual memory"));
    m_read = addMetric(resourcesGrid, 4, QStringLiteral("Disk read"));
    m_write = addMetric(resourcesGrid, 5, QStringLiteral("Disk write"));
    contentLayout->addWidget(resourcesCard);

    // Identity card
    QGridLayout *identityGrid = nullptr;
    QFrame *identityCard = createCard(QStringLiteral("IDENTITY"), QStringLiteral("card"), identityGrid);
    m_path = addTextBlock(identityGrid, 0, QStringLiteral("Executable path"));
    m_cmd = addTextBlock(identityGrid, 2, QStringLiteral("Command line"));
    contentLayout->addWidget(identityCard);

    contentLayout->addStretch(1);

    scroll->setWidget(content);
    m_stack->addWidget(scroll);
    m_stack->setCurrentIndex(0);

    connect(m_terminate, &QPushButton::clicked, this, &ProcessDetailsPanel::terminateRequested);
    connect(m_suspend, &QPushButton::clicked, this, &ProcessDetailsPanel::suspendRequested);
    connect(m_resume, &QPushButton::clicked, this, &ProcessDetailsPanel::resumeRequested);
    connect(m_copy, &QPushButton::clicked, this, &ProcessDetailsPanel::copyRequested);
}

void ProcessDetailsPanel::repolish(QWidget *widget)
{
    if (!widget || !widget->style()) {
        return;
    }
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

void ProcessDetailsPanel::setProcess(const ProcessInfo *info, bool realMode)
{
    if (!info) {
        clearSelection();
        return;
    }

    m_info = *info;
    m_hasProcess = true;
    m_stack->setCurrentIndex(1);

    m_name->setText(orDash(info->name));
    m_pidChip->setText(QStringLiteral("PID %1").arg(info->pid));
    const QString statusText = statusToString(info->status);
    m_statusChip->setText(statusText.toUpper());
    m_statusChip->setProperty("state", statusText.toLower());
    repolish(m_statusChip);
    m_systemChip->setVisible(info->system);

    m_pid->setText(QString::number(info->pid));
    m_ppid->setText(info->ppid > 0 ? QString::number(info->ppid) : QStringLiteral("—"));
    m_user->setText(orDash(info->user));
    m_priority->setText(orDash(info->priority));
    m_threads->setText(QString::number(info->threads));
    m_started->setText(formatStartTime(info->startEpochSecs));

    m_cpu->setText(formatPercent(info->cpuPercent));
    m_cpuTime->setText(formatCpuSeconds(info->cpuSeconds));
    m_memory->setText(formatBytes(info->memoryBytes));
    m_virtual->setText(info->virtualBytes > 0 ? formatBytes(info->virtualBytes) : QStringLiteral("—"));
    m_read->setText(info->ioReadBytes > 0 ? formatBytes(info->ioReadBytes) : QStringLiteral("—"));
    m_write->setText(info->ioWriteBytes > 0 ? formatBytes(info->ioWriteBytes) : QStringLiteral("—"));

    m_path->setText(orDash(info->path));
    m_cmd->setText(orDash(info->commandLine));

    m_terminate->setEnabled(info->status != ProcessStatus::Zombie);
    m_suspend->setEnabled(info->status != ProcessStatus::Suspended
                          && info->status != ProcessStatus::Zombie);
    m_resume->setEnabled(info->status == ProcessStatus::Suspended);
    m_copy->setEnabled(true);

    m_modeNote->setText(realMode
                            ? QStringLiteral("Real processes: terminating or suspending can cause data loss.")
                            : QStringLiteral("Demo mode — actions only affect the synthetic dataset."));
}

void ProcessDetailsPanel::clearSelection()
{
    m_hasProcess = false;
    m_stack->setCurrentIndex(0);
}

QString ProcessDetailsPanel::plainText() const
{
    if (!m_hasProcess) {
        return {};
    }
    const ProcessInfo &i = m_info;
    QStringList lines;
    lines << QStringLiteral("Name: %1").arg(orDash(i.name))
          << QStringLiteral("PID: %1").arg(i.pid)
          << QStringLiteral("Parent PID: %1").arg(i.ppid > 0 ? QString::number(i.ppid) : QStringLiteral("—"))
          << QStringLiteral("User: %1").arg(orDash(i.user))
          << QStringLiteral("Status: %1").arg(statusToString(i.status))
          << QStringLiteral("Priority: %1").arg(orDash(i.priority))
          << QStringLiteral("Threads: %1").arg(i.threads)
          << QStringLiteral("Started: %1").arg(formatStartTime(i.startEpochSecs))
          << QStringLiteral("CPU usage: %1").arg(formatPercent(i.cpuPercent))
          << QStringLiteral("CPU time: %1").arg(formatCpuSeconds(i.cpuSeconds))
          << QStringLiteral("Memory (RSS): %1").arg(formatBytes(i.memoryBytes))
          << QStringLiteral("Virtual memory: %1").arg(i.virtualBytes > 0 ? formatBytes(i.virtualBytes) : QStringLiteral("—"))
          << QStringLiteral("Disk read: %1").arg(i.ioReadBytes > 0 ? formatBytes(i.ioReadBytes) : QStringLiteral("—"))
          << QStringLiteral("Disk write: %1").arg(i.ioWriteBytes > 0 ? formatBytes(i.ioWriteBytes) : QStringLiteral("—"))
          << QStringLiteral("Executable: %1").arg(orDash(i.path))
          << QStringLiteral("Command line: %1").arg(orDash(i.commandLine));
    return lines.join(QLatin1Char('\n'));
}

} // namespace procpilot

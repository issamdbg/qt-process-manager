#include "ProcessTableModel.h"

#include "Format.h"

#include <QColor>

namespace procpilot {

ProcessTableModel::ProcessTableModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int ProcessTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_snapshot.processes.size());
}

int ProcessTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

const ProcessInfo *ProcessTableModel::infoAt(int row) const
{
    if (row < 0 || row >= m_snapshot.processes.size()) {
        return nullptr;
    }
    return &m_snapshot.processes.at(row);
}

const ProcessInfo *ProcessTableModel::infoForPid(qint64 pid) const
{
    const auto it = m_rowByPid.constFind(pid);
    if (it == m_rowByPid.constEnd()) {
        return nullptr;
    }
    return infoAt(it.value());
}

QVariant ProcessTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return {};
    }
    const ProcessInfo *info = infoAt(index.row());
    if (!info) {
        return {};
    }

    switch (role) {
    case PidRole:          return info->pid;
    case PpidRole:         return info->ppid;
    case NameRole:         return info->name;
    case UserRole:         return info->user;
    case StatusRole:       return statusToString(info->status);
    case StatusTextRole:   return statusToString(info->status);
    case CpuRole:          return info->cpuPercent;
    case MemoryRole:       return static_cast<qulonglong>(info->memoryBytes);
    case VirtualMemoryRole: return static_cast<qulonglong>(info->virtualBytes);
    case ThreadsRole:      return info->threads;
    case PriorityRole:     return info->priority;
    case StartedRole:      return info->startEpochSecs;
    case StartEpochRole:   return info->startEpochSecs;
    case PathRole:         return info->path;
    case CommandLineRole:  return info->commandLine;
    case IoReadRole:       return static_cast<qulonglong>(info->ioReadBytes);
    case IoWriteRole:      return static_cast<qulonglong>(info->ioWriteBytes);
    case SystemRole:       return info->system;
    case CpuSecondsRole:   return info->cpuSeconds;
    default:               break;
    }

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case PidColumn:     return QString::number(info->pid);
        case NameColumn:    return info->name;
        case CpuColumn:     return formatPercent(info->cpuPercent);
        case MemoryColumn:  return formatBytes(info->memoryBytes);
        case ThreadsColumn: return QString::number(info->threads);
        case StatusColumn:  return statusToString(info->status);
        case UserColumn:    return info->user.isEmpty() ? QStringLiteral("—") : info->user;
        case PathColumn:    return info->path.isEmpty() ? QStringLiteral("—") : info->path;
        default:            return {};
        }
    }

    if (role == Qt::TextAlignmentRole) {
        switch (index.column()) {
        case PidColumn:
        case CpuColumn:
        case MemoryColumn:
        case ThreadsColumn:
            return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
        default:
            return static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter);
        }
    }

    if (role == Qt::ForegroundRole && index.column() == StatusColumn) {
        switch (info->status) {
        case ProcessStatus::Suspended: return QColor(0xfb, 0xbf, 0x24);
        case ProcessStatus::Zombie:    return QColor(0xf8, 0x71, 0x71);
        default:                       break;
        }
    }

    if (role == Qt::ToolTipRole) {
        if (index.column() == PathColumn && !info->path.isEmpty()) {
            return info->path;
        }
        if (index.column() == NameColumn || index.column() == PidColumn) {
            QString tip = info->name + QStringLiteral("\nPID ") + QString::number(info->pid);
            if (!info->path.isEmpty()) {
                tip += QLatin1Char('\n') + info->path;
            }
            return tip;
        }
    }

    return {};
}

QVariant ProcessTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal) {
        return {};
    }
    if (role == Qt::DisplayRole) {
        switch (section) {
        case PidColumn:     return QStringLiteral("PID");
        case NameColumn:    return QStringLiteral("Name");
        case CpuColumn:     return QStringLiteral("CPU");
        case MemoryColumn:  return QStringLiteral("Memory");
        case ThreadsColumn: return QStringLiteral("Threads");
        case StatusColumn:  return QStringLiteral("Status");
        case UserColumn:    return QStringLiteral("User");
        case PathColumn:    return QStringLiteral("Path");
        default:            return {};
        }
    }
    if (role == Qt::TextAlignmentRole) {
        switch (section) {
        case PidColumn:
        case CpuColumn:
        case MemoryColumn:
        case ThreadsColumn:
            return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
        default:
            return static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter);
        }
    }
    return {};
}

void ProcessTableModel::setSnapshot(const ProcessSnapshot &snapshot)
{
    beginResetModel();
    m_snapshot = snapshot;
    m_rowByPid.clear();
    m_rowByPid.reserve(m_snapshot.processes.size());
    for (int row = 0; row < m_snapshot.processes.size(); ++row) {
        m_rowByPid.insert(m_snapshot.processes.at(row).pid, row);
    }
    endResetModel();
}

} // namespace procpilot

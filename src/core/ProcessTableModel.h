#pragma once

#include "ProcessInfo.h"

#include <QAbstractTableModel>
#include <QHash>

namespace procpilot {

/** Flat table model exposing the processes of the latest snapshot. */
class ProcessTableModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column {
        PidColumn = 0,
        NameColumn,
        CpuColumn,
        MemoryColumn,
        ThreadsColumn,
        StatusColumn,
        UserColumn,
        PathColumn,
        ColumnCount,
    };

    explicit ProcessTableModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void setSnapshot(const ProcessSnapshot &snapshot);
    const ProcessSnapshot &snapshot() const { return m_snapshot; }

    const ProcessInfo *infoAt(int row) const;
    const ProcessInfo *infoForPid(qint64 pid) const;

private:
    ProcessSnapshot m_snapshot;
    QHash<qint64, int> m_rowByPid;
};

} // namespace procpilot

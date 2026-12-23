#pragma once

#include "core/ProcessInfo.h"

#include <QStyledItemDelegate>

namespace procpilot {

/**
 * Paints CPU % and Memory cells with a subtle rounded bar behind the text.
 * The bar is scaled relative to the largest value in the current snapshot.
 */
class UsageBarDelegate : public QStyledItemDelegate {
public:
    enum class Kind {
        Cpu,
        Memory,
    };

    explicit UsageBarDelegate(Kind kind, QObject *parent = nullptr);

    void setMaxValue(double maxValue);
    double maxValue() const { return m_maxValue; }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;

private:
    Kind m_kind;
    double m_maxValue = 100.0;
};

} // namespace procpilot

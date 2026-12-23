#include "UsageBarDelegate.h"

#include <QApplication>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionViewItem>

namespace procpilot {

UsageBarDelegate::UsageBarDelegate(Kind kind, QObject *parent)
    : QStyledItemDelegate(parent)
    , m_kind(kind)
{
}

void UsageBarDelegate::setMaxValue(double maxValue)
{
    if (maxValue > 0.0) {
        m_maxValue = maxValue;
    }
}

void UsageBarDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                             const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    QStyle *style = opt.widget ? opt.widget->style() : QApplication::style();
    style->drawPrimitive(QStyle::PE_PanelItemViewItem, &opt, painter, opt.widget);

    double value = 0.0;
    QColor barColor;
    if (m_kind == Kind::Cpu) {
        value = index.data(CpuRole).toDouble();
        barColor = QColor(0x38, 0xbd, 0xf8);
    } else {
        value = static_cast<double>(index.data(MemoryRole).toULongLong());
        barColor = QColor(0xa7, 0x8b, 0xfa);
    }

    const double fraction = m_maxValue > 0.0 ? qBound(0.0, value / m_maxValue, 1.0) : 0.0;
    const bool selected = opt.state.testFlag(QStyle::State_Selected);

    if (fraction > 0.004) {
        const int insetX = 8;
        const int barHeight = qMax(6, opt.rect.height() - 16);
        const QRectF track(opt.rect.left() + insetX,
                           opt.rect.top() + (opt.rect.height() - barHeight) / 2.0,
                           qMax(1, opt.rect.width() - insetX * 2),
                           barHeight);
        const QRectF fill(track.left(), track.top(),
                          qMax(4.0, track.width() * fraction), track.height());

        QColor fillColor = barColor;
        fillColor.setAlpha(selected ? 86 : 44);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);
        painter->setBrush(fillColor);
        painter->drawRoundedRect(fill, 4.0, 4.0);
        painter->restore();
    }

    painter->save();
    painter->setFont(opt.font);
    painter->setPen(selected ? QColor(0xff, 0xff, 0xff) : QColor(0xd5, 0xe0, 0xf2));
    painter->drawText(opt.rect.adjusted(8, 0, -10, 0),
                      Qt::AlignRight | Qt::AlignVCenter, opt.text);
    painter->restore();
}

} // namespace procpilot

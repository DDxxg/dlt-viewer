// SPDX-License-Identifier: MPL-2.0
#include "columnfilterheader.h"
#include <QMouseEvent>
#include <QPainter>
#include <QStyleOptionHeader>

namespace {
constexpr int FilterButtonWidth = 22;
}

ColumnFilterHeader::ColumnFilterHeader(QWidget *parent)
    : QHeaderView(Qt::Horizontal, parent)
{
    setSectionsClickable(true);
    setMinimumSectionSize(55);
    setToolTip(tr("Click the column's funnel to filter; right-click a header also opens the filter."));
}

void ColumnFilterHeader::setActiveColumns(const QSet<int> &columns)
{
    activeColumns = columns;
    viewport()->update();
}

QSize ColumnFilterHeader::sectionSizeFromContents(int logicalIndex) const
{
    QSize size = QHeaderView::sectionSizeFromContents(logicalIndex);
    size.rwidth() += FilterButtonWidth + 4;
    return size;
}

void ColumnFilterHeader::paintSection(QPainter *painter, const QRect &rect, int logicalIndex) const
{
    if (!rect.isValid() || !model())
        return;

    QStyleOptionHeader option;
    initStyleOption(&option);
    option.rect = rect;
    option.section = logicalIndex;
    option.text = model()->headerData(logicalIndex, orientation(), Qt::DisplayRole).toString();
    const QVariant alignment = model()->headerData(logicalIndex, orientation(), Qt::TextAlignmentRole);
    option.textAlignment = alignment.isValid() ? Qt::Alignment(alignment.toInt()) : defaultAlignment();
    option.icon = qvariant_cast<QIcon>(model()->headerData(logicalIndex, orientation(), Qt::DecorationRole));
    option.iconAlignment = Qt::AlignVCenter;
    const QVariant foreground = model()->headerData(logicalIndex, orientation(), Qt::ForegroundRole);
    if (foreground.canConvert<QBrush>())
        option.palette.setBrush(QPalette::ButtonText, qvariant_cast<QBrush>(foreground));
    const QVariant background = model()->headerData(logicalIndex, orientation(), Qt::BackgroundRole);
    if (background.canConvert<QBrush>()) {
        option.palette.setBrush(QPalette::Button, qvariant_cast<QBrush>(background));
        option.palette.setBrush(QPalette::Window, qvariant_cast<QBrush>(background));
    }
    const int visual = visualIndex(logicalIndex);
    option.position = count() == 1 ? QStyleOptionHeader::OnlyOneSection :
        visual == 0 ? QStyleOptionHeader::Beginning :
        visual == count() - 1 ? QStyleOptionHeader::End : QStyleOptionHeader::Middle;
    const bool sorted = isSortIndicatorShown() && sortIndicatorSection() == logicalIndex;
    option.sortIndicator = QStyleOptionHeader::None;

    // One full-width native/QSS surface, including the funnel area. Never
    // shrink the section background or fill the button with a palette color.
    painter->save();
    painter->setClipRect(rect, Qt::IntersectClip);
    style()->drawControl(QStyle::CE_HeaderSection, &option, painter, this);
    painter->restore();

    // Native/stylesheet drawing may modify the painter's clip or transform.
    // Isolate each pass so those changes cannot hide or displace the funnel.
    const QRect button = QStyle::visualRect(layoutDirection(), rect,
        QRect(rect.right() - FilterButtonWidth + 1, rect.top(), FilterButtonWidth, rect.height()));
    const int arrowWidth = sorted ? style()->pixelMetric(QStyle::PM_HeaderMarkSize, &option, this) + 4 : 0;
    option.rect = QStyle::visualRect(layoutDirection(), rect,
        rect.adjusted(0, 0, -FilterButtonWidth - arrowWidth, 0));
    painter->save();
    const QVariant fontData = model()->headerData(logicalIndex, orientation(), Qt::FontRole);
    if (fontData.canConvert<QFont>()) painter->setFont(qvariant_cast<QFont>(fontData));
    option.fontMetrics = painter->fontMetrics();
    const int margin = style()->pixelMetric(QStyle::PM_HeaderMargin, &option, this);
    const int iconWidth = option.icon.isNull() ? 0 : iconSize().width() + margin;
    option.text = option.fontMetrics.elidedText(option.text, Qt::ElideRight,
        qMax(0, option.rect.width() - 2 * margin - iconWidth));
    painter->setClipRect(option.rect.intersected(rect), Qt::IntersectClip);
    style()->drawControl(QStyle::CE_HeaderLabel, &option, painter, this);
    painter->restore();
    if (sorted) {
        option.rect = QStyle::visualRect(layoutDirection(), rect,
            QRect(rect.right() - FilterButtonWidth - arrowWidth + 1, rect.top(), arrowWidth, rect.height()));
        option.sortIndicator = sortIndicatorOrder() == Qt::AscendingOrder ?
            QStyleOptionHeader::SortDown : QStyleOptionHeader::SortUp;
        painter->save();
        painter->setClipRect(option.rect.intersected(rect), Qt::IntersectClip);
        style()->drawPrimitive(QStyle::PE_IndicatorHeaderArrow, &option, painter, this);
        painter->restore();
    }
    painter->save();
    painter->setClipRect(button.intersected(rect), Qt::IntersectClip);
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(activeColumns.contains(logicalIndex) ? QColor("#0879c9") : option.palette.buttonText().color());
    const QPoint center = button.center();
    QPolygon funnel;
    funnel << center + QPoint(-6, -5) << center + QPoint(6, -5)
           << center + QPoint(2, 0) << center + QPoint(2, 5)
           << center + QPoint(-2, 7) << center + QPoint(-2, 0);
    painter->drawPolygon(funnel);
    painter->restore();
}

void ColumnFilterHeader::mousePressEvent(QMouseEvent *event)
{
    const int column = logicalIndexAt(event->pos());
    if (column < 0) {
        QHeaderView::mousePressEvent(event);
        return;
    }
    const QRect section(sectionViewportPosition(column), 0, sectionSize(column), height());
    const QRect button = QStyle::visualRect(layoutDirection(), section,
        QRect(section.right() - FilterButtonWidth + 1, section.top(), FilterButtonWidth, section.height()));
        if (event->button() == Qt::RightButton ||
            (event->button() == Qt::LeftButton && button.contains(event->pos()))) {
        emit filterRequested(column);
        event->accept();
        return;
    }
    QHeaderView::mousePressEvent(event);
}

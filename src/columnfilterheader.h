// SPDX-License-Identifier: MPL-2.0
#ifndef COLUMNFILTERHEADER_H
#define COLUMNFILTERHEADER_H
#include <QHeaderView>
#include <QSet>

class ColumnFilterHeader : public QHeaderView
{
    Q_OBJECT
public:
    explicit ColumnFilterHeader(QWidget *parent = nullptr);
    void setActiveColumns(const QSet<int> &columns);
signals:
    void filterRequested(int column);
protected:
    void paintSection(QPainter *painter, const QRect &rect, int logicalIndex) const override;
    void mousePressEvent(QMouseEvent *event) override;
    QSize sectionSizeFromContents(int logicalIndex) const override;
private:
    QSet<int> activeColumns;
};
#endif

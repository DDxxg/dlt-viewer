// SPDX-License-Identifier: MPL-2.0
#ifndef COLUMNFILTERDIALOG_H
#define COLUMNFILTERDIALOG_H
#include <QDialog>
#include "qdltcolumnfilter.h"

class ColumnFilterDialog : public QDialog
{
public:
    ColumnFilterDialog(int column, const QString &title, const QStringList &values,
                       bool truncated, const QDltColumnFilter &current, QWidget *parent = nullptr);
    QDltColumnFilter selection() const { return m_selection; }
private:
    QDltColumnFilter m_selection;
};
#endif

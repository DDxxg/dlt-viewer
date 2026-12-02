// SPDX-License-Identifier: MPL-2.0
#include "columnfilterdialog.h"
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

ColumnFilterDialog::ColumnFilterDialog(int column, const QString &title, const QStringList &values,
                                     bool truncated, const QDltColumnFilter &current, QWidget *parent)
    : QDialog(parent), m_selection(current)
{
    setObjectName("columnFilterDialog");
    setWindowTitle(tr("Filter column: %1").arg(title));
    resize(520, 540);
    auto *layout = new QVBoxLayout(this);
    auto *hint = new QLabel(tr("Select values (OR). Different columns are combined with AND.\n"
                              "IDs use their actual numeric/raw values, not description labels."), this);
    hint->setWordWrap(true);
    layout->addWidget(hint);
    if (truncated) {
        auto *notice = new QLabel(tr("More than 10,000 distinct values: list is incomplete. Use the exact-value field or Clear column."), this);
        notice->setWordWrap(true);
        layout->addWidget(notice);
    }
    auto *search = new QLineEdit(this);
    search->setObjectName("columnValueSearch");
    search->setPlaceholderText(tr("Search value list, then select visible only and Apply"));
    layout->addWidget(search);
    auto *list = new QListWidget(this);
    list->setObjectName("columnValueList");
    const bool active = current.selections.contains(column);
    for (const auto &value : values) {
        auto *item = new QListWidgetItem(value.isEmpty() ? tr("(blank)") : value.left(300), list);
        item->setData(Qt::UserRole, value);
        item->setToolTip(value);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(!active || current.selections.value(column).contains(value) ? Qt::Checked : Qt::Unchecked);
    }
    layout->addWidget(list, 1);
    connect(search, &QLineEdit::textChanged, this, [list](const QString &text) {
        for (int row = 0; row < list->count(); ++row) {
            auto *item = list->item(row);
            item->setHidden(!item->data(Qt::UserRole).toString().contains(text, Qt::CaseInsensitive));
        }
    });
    auto *selectionButtons = new QHBoxLayout;
    auto *visible = new QPushButton(tr("Select visible only"), this);
    visible->setObjectName("columnSelectVisible");
    auto *none = new QPushButton(tr("Deselect all"), this);
    none->setObjectName("columnDeselectAll");
    selectionButtons->addWidget(visible);
    selectionButtons->addWidget(none);
    layout->addLayout(selectionButtons);
    connect(visible, &QPushButton::clicked, this, [list]() {
        for (int row = 0; row < list->count(); ++row)
            list->item(row)->setCheckState(list->item(row)->isHidden() ? Qt::Unchecked : Qt::Checked);
    });
    connect(none, &QPushButton::clicked, this, [list]() {
        for (int row = 0; row < list->count(); ++row) list->item(row)->setCheckState(Qt::Unchecked);
    });
    auto *exact = new QLineEdit(this);
    exact->setObjectName("columnExactValue");
    exact->setPlaceholderText(tr("Exact value, e.g. SessionId 4099"));
    auto *only = new QPushButton(tr("Only this exact value"), this);
    only->setObjectName("columnExactApply");
    layout->addWidget(exact);
    layout->addWidget(only);
    connect(only, &QPushButton::clicked, this, [this, column, exact]() {
        m_selection.selections[column] = {exact->text()}; accept();
    });
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Apply | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Apply)->setObjectName("columnApply");
    auto *clear = buttons->addButton(tr("Clear column"), QDialogButtonBox::ResetRole);
    clear->setObjectName("columnClear");
    auto *clearAll = buttons->addButton(tr("Clear all columns"), QDialogButtonBox::ResetRole);
    clearAll->setObjectName("columnClearAll");
    connect(buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked, this, [this, column, list, truncated]() {
        QSet<QString> selected;
        for (int row = 0; row < list->count(); ++row)
            if (list->item(row)->checkState() == Qt::Checked)
                selected.insert(list->item(row)->data(Qt::UserRole).toString());
        if (!truncated && selected.size() == list->count()) m_selection.selections.remove(column);
        else m_selection.selections[column] = selected;
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(clear, &QPushButton::clicked, this, [this, column]() { m_selection.selections.remove(column); accept(); });
    connect(clearAll, &QPushButton::clicked, this, [this]() { m_selection.selections.clear(); accept(); });
    layout->addWidget(buttons);
}

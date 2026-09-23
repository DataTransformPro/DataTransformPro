#ifndef TABLEHELPER_H
#define TABLEHELPER_H
#include <QTableView>

void selectRange(QTableView* tableView, int startX, int startY, int endX, int endY);

void selectColumn(const QTableView* tableView, int col);

std::vector<QVariant> rowData(const QTableView* tableView, int row);

void checkRowCount(const QAbstractItemModel* model, int expectedRows);

void setCellData(QAbstractItemModel* model, int row, int col, const char* data);
#endif
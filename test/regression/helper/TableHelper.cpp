#include "TableHelper.h"
#include <QStandardItemModel>
#include <QItemSelectionModel>
#include <QTest>
#include <catch2/catch_test_macros.hpp>

void checkRowCount(const QAbstractItemModel* model, int expectedRows) {
    int actualRows = model->rowCount();
    REQUIRE(actualRows == expectedRows);
}

// set model data at single x,y location
void setCellData(QAbstractItemModel* model, int row, int col, const char* data) {
    assert(model->rowCount() > 0);
    assert(model->columnCount() > 0);
    QModelIndex idx = model->index(row, col, QModelIndex());
    model->setData(idx, QVariant(data));
    model->dataChanged(idx, idx);
    QApplication::processEvents();
}

void selectRange(QTableView* tableView, int startX, int startY, int endX, int endY) {
    QModelIndex topLeft = tableView->model()->index(startY, startX);
    QModelIndex bottomRight = tableView->model()->index(endY, endX);

    QItemSelection selection(topLeft, bottomRight);

    tableView->selectionModel()->select(selection, QItemSelectionModel::ClearAndSelect);
    QApplication::processEvents();
}

void selectColumn(const QTableView* tableView, int col) {
    int startY = 0;
    int endY = tableView->model()->rowCount() - 1;
    QModelIndex topLeft = tableView->model()->index(startY, col);
    QModelIndex bottomRight = tableView->model()->index(endY, col);

    QItemSelection selection(topLeft, bottomRight);

    tableView->selectionModel()->select(selection, QItemSelectionModel::ClearAndSelect);
    QApplication::processEvents();
}

// make a copy of the data or empty data if row is beyond end of data
// returned out of order for some reason
std::vector<QVariant> rowData(const QTableView* tableView, int row) {
    std::vector<QVariant> data;
    QAbstractItemModel* model = tableView->model();

    if (row < model->rowCount()) {
        for (int col = 0; col < model->columnCount(); ++col) {
            QModelIndex index = model->index(row, col);
            QVariant cellData = model->data(index);
            data.emplace_back(cellData);
        }
    }
    return data;
}
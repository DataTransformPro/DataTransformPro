#ifndef DTP_DATAFRAMETAB_H
#define DTP_DATAFRAMETAB_H

#include <QLabel>
#include <QWidget>
#include <QtWidgets/QFrame>
#include <QtWidgets/QTableWidget>
#include <map>
#include <optional>
#include <utility>

#include "model/dataframe/ColumnStatistics.h"
#include "core/Global.h"
#include "model/DataFrameQtModel.h"
#include "model/dataframe/DataFrameMessage.h"

QT_BEGIN_NAMESPACE

class QAbstractProxyModel;

namespace Ui {
class DataFrameTab;
}

QT_END_NAMESPACE

namespace dtp {

class DataFrameQtSortModel;

/**
 * This class does not need DF event subscribers. File Controller handles these
 * and creates this object.
 */
class DataFrameTab : public QFrame {
    Q_OBJECT

    Id _id;
    std::string _tabName;
    // selected cells keyed by exact source (dataframe column, row), each holding its parsed numeric
    // value (empty if non-numeric) - parsed once when selected, so a selection change only reads
    // the newly selected cells from the memory map rather than re-reading the whole selection
    std::map<std::pair<size32, size32>, std::optional<double>> _selectedCells;
    size32 _columns = 0;

    Ui::DataFrameTab* _ui;

   public:
    explicit DataFrameTab(const std::string& name, QWidget* parent = nullptr);

    ~DataFrameTab() override;

    QTableView* tableView() const;

    QTableView* filterView() const;

    const Id& id() const;

    void setId(const Id& newId);

    // summary panel labels
    QLabel* rowLabel() const;

    QLabel* columnLabel() const;

    QLabel* sumLabel() const;

    QLabel* minLabel() const;

    QLabel* maxLabel() const;

    QLabel* meanLabel() const;

    QLabel* medianLabel() const;

    // the quick-filter text box above the table
    QLineEdit* quickFilterEdit() const;

    const std::string& name() const;

    void setRows(size32 rows) const;

    void setColumns(size32 cols);

    void saveColumnWidths() const;

    void restoreUserModifiedColumnWidths() const;

    void processModelAdded();

    // cell and column header fonts; recomputes column widths once a model is set
    void applyFonts(const QFont& cellFont, const QFont& headerFont) const;

   public slots:
    void navigateToStart() const;

    void navigateToMiddle();

    void navigateToEnd() const;

    void navigateToRandom();

    void navigateUp() const;

    void navigateDown() const;

    void applyQuickFilter() const;

    void applyQuickFilter(const QString& filter) const;

    void clearRowFilter() const;

    void clearQuickFilter() const;

    void applyRowFilter(const QModelIndex& topLeft, const QModelIndex& bottomRight, const QVector<int>& roles) const;

    void tableSelectionChanged(const QItemSelection& selected, const QItemSelection& deselected);

    void determineColumnWidths() const;

    bool eventFilter(QObject* obj, QEvent* event) override;

   private:
    Id dataframeId() const;

    DataFrameQtModel* dataframeModel() const;

    DataFrameQtSortModel* sortModel() const;

    void calculateSummaryFields();

    void updateSummaryFields(const NumericStatistics& stats) const;

    static void ensureRowLoaded(QAbstractItemModel* model, size32 row);

    static QModelIndex nearestFilteredRow(QAbstractItemModel* source, const QAbstractProxyModel* proxy, size32 sourceRow);

    void handleDataHorizontalScroll(int position) const;

    void resizeAllFilterColumns() const;

    void resizeSingleFilterColumn(int column, int oldSize, int newSize) const;
};

}  // namespace dtp

#endif

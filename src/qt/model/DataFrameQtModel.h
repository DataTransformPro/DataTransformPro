#ifndef DTP_DATAFRAMEMODEL_H
#define DTP_DATAFRAMEMODEL_H

#include <QAbstractTableModel>
#include <QColor>
#include <array>

#include "core/ISubscriber.h"
#include "model/Theme.h"
#include "model/UserPreferenceList.h"
#include "model/dataframe/DataFrame.h"
#include "model/dataframe/DataFrameLoader.h"

namespace dtp {

/**
 * This model draws each column in its type colour, read from the user preferences
 * (PREF_FIELD_COLOUR_*) and adjusted for WCAG contrast against the theme background.
 * We need colors:
 *  1) on creation
 *  2) whenever the preferences or the theme change
 */
class DataFrameQtModel : public QAbstractTableModel, public ISubscriber {
    Q_OBJECT

   public:
    DataFrameQtModel(const DataFramePtr& df, const UserPreferenceListPtr& prefs, const ThemePtr& theme, QObject* parent = nullptr, bool editable = false);

    ~DataFrameQtModel() override;

    int rowCount(const QModelIndex& parent) const override;

    int columnCount(const QModelIndex& parent) const override;

    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

    QVariant data(const QModelIndex& index, int role) const override;

    void fetchMore(const QModelIndex& parent) override;

    bool canFetchMore(const QModelIndex& parent) const override;

    bool removeRows(int row, int count, const QModelIndex& parent) override;

    void handleMessage(Message& msg) override;

    Qt::ItemFlags flags(const QModelIndex& index) const override;

    const DataFramePtr& dataFrame() const {
        return _dataframe;
    }

    DataFrameQtModel(const DataFrameQtModel&) = delete;

    DataFrameQtModel(DataFrameQtModel&&) = delete;

    DataFrameQtModel& operator=(const DataFrameQtModel&) = delete;

    DataFrameQtModel& operator=(DataFrameQtModel&&) = delete;

    void generateColorCache(const UserPreferenceListPtr& prefs, const ThemePtr& theme);

   private:
    void refreshColors();

    DataFramePtr _dataframe;
    UserPreferenceListPtr _preferences;
    ThemePtr _theme;
    size32 _modelRows = 0;
    size32 _rowsToLoad = 20000;
    bool _editable = false;
    mutable std::vector<QVariant> _cachedHeaders;
    // indexed directly by ColumnType (max value NAColumn == 64) - avoids constructing/hashing a
    // std::string on every cell repaint, unlike a map keyed by the PREF_FIELD_COLOUR_* constants.
    std::array<QColor, NAColumn + 1> _cachedColumnColors;
    QColor _rowNumberColor;
};

}  // namespace dtp

#endif

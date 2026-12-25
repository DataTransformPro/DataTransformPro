#include "DataFrameQtModel.h"

#include <QGuiApplication>
#include <QPalette>
#include <QtGui/qcolor.h>
#include <algorithm>
#include <memory>
#include <spdlog/sinks/basic_file_sink.h>

#include "DataFrameQtSortModel.h"
#include "TableUI.h"
#include "core/Preference.h"
#include "core/PubSub.h"
#include "io/Directory.h"
#include "math/Color.h"
#include "model/PreferenceUpdatedMessage.h"
#include "model/ThemeUpdatedMessage.h"
#include "qt/QtUtil.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("DataFrameQtModel", LOG_FILE());

namespace {
// short column type label shown in the column header
QString columnTypeAbbreviation(ColumnType type) {
    switch (type) {
        case booleanColumn:
            return "bool";
        case integerColumn:
            return "int";
        case realColumn:
            return "real";
        case numericColumn:
            return "num";
        case categoryColumn:
            return "cat";
        case characterColumn:
            return "char";
        case dateColumn:
            return "date";
        case mixedColumn:
            return "mix";
        case NAColumn:
            return "na";
        case unknownColumn:
            return "unk";
    }
    return "unk";
}
}  // namespace

DataFrameQtModel::DataFrameQtModel(const DataFramePtr& df, const UserPreferenceListPtr& prefs, const ThemePtr& theme, QObject* parent, bool editable)
    : QAbstractTableModel(parent), _dataframe(df), _preferences(prefs), _theme(theme), _editable(editable) {
    generateColorCache(_preferences, _theme);
    PubSub::instance()->subscribe(PreferenceUpdatedMessage::typeID, this);
    PubSub::instance()->subscribe(ThemeUpdatedMessage::typeID, this);
}

void DataFrameQtModel::generateColorCache(const UserPreferenceListPtr& prefs, const ThemePtr& theme) {
    // a theme without a known background uses what the table shows when the stylesheet doesn't set one
    QColor background = theme ? theme->background() : QColor();
    if (!background.isValid() && qobject_cast<QGuiApplication*>(QCoreApplication::instance()) != nullptr)
        background = QGuiApplication::palette().color(QPalette::Base);
    const Rgb backgroundRgb{background.red(), background.green(), background.blue()};

    // a missing preference (or list) or an unparseable value falls back to the default colour
    auto colour = [&prefs, &background, &backgroundRgb](std::string_view field, std::string_view defaultColour) {
        const UserPreferencePtr pref = prefs ? prefs->preference(PREF_CAT_DISPLAY, field) : nullptr;
        QColor c = pref ? QColor(QString::fromStdString(pref->value())) : QColor();
        if (!c.isValid()) c = QColor(QString::fromUtf8(defaultColour));
        if (!background.isValid()) return c;
        const Rgb adjusted = ensureContrast({c.red(), c.green(), c.blue()}, backgroundRgb);
        return QColor(adjusted.red, adjusted.green, adjusted.blue);
    };

    _cachedColumnColors[booleanColumn] = colour(PREF_FIELD_COLOUR_BOOL, PREF_DEFAULT_COLOUR_BOOL);
    _cachedColumnColors[integerColumn] = colour(PREF_FIELD_COLOUR_INT, PREF_DEFAULT_COLOUR_INT);
    _cachedColumnColors[realColumn] = colour(PREF_FIELD_COLOUR_REAL, PREF_DEFAULT_COLOUR_REAL);
    _cachedColumnColors[characterColumn] = colour(PREF_FIELD_COLOUR_STRING, PREF_DEFAULT_COLOUR_STRING);
    _cachedColumnColors[categoryColumn] = colour(PREF_FIELD_COLOUR_CATEGORY, PREF_DEFAULT_COLOUR_CATEGORY);
    _cachedColumnColors[dateColumn] = colour(PREF_FIELD_COLOUR_DATE, PREF_DEFAULT_COLOUR_DATE);
    _rowNumberColor = colour(PREF_FIELD_COLOUR_ROWNUM, PREF_DEFAULT_COLOUR_ROWNUM);

    logger->debug("color cache created for dataframe {} against background {}", _dataframe->name(), background.name().toStdString());
}

// rebuild the colour cache and repaint the loaded rows with it
void DataFrameQtModel::refreshColors() {
    generateColorCache(_preferences, _theme);
    if (_modelRows > 0) emit dataChanged(index(0, 0), index(_modelRows - 1, columnCount({}) - 1), {Qt::ForegroundRole});
}

DataFrameQtModel::~DataFrameQtModel() {
    PubSub::instance()->unsubscribeAll(this);
}

int DataFrameQtModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return _modelRows;
}

Qt::ItemFlags DataFrameQtModel::flags(const QModelIndex& index) const {
    Qt::ItemFlags flags = QAbstractTableModel::flags(index);
    // only real dataframe cells of an editable model are editable; the UI-only row-number
    // column and the invalid (root) index never are
    if (_editable && index.isValid() && index.column() != dtp::ROWNUMBER_COLUMN) flags |= Qt::ItemIsEditable;
    return flags;
}

int DataFrameQtModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    // +1 for the UI-only row-number column at HEADER_ROWCOUNT - it is not part of the dataframe.
    return _dataframe->columnCount() + 1;
}

const DataFramePtr& DataFrameQtModel::dataFrame() const {
    return _dataframe;
}

QVariant DataFrameQtModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid()) return QVariant();

    // DisplayRole is by far the most frequently requested role (every visible cell, every
    // repaint), so it's checked first.
    if (role == Qt::DisplayRole) {
        if (index.column() == dtp::ROWNUMBER_COLUMN) {
            // 1-based, display only - matches the source row (insertion) order regardless of
            // the proxy's current sort, so it stays stable while sorting/filtering. Formatted
            // with the locale's thousands separator since large files can have millions of rows;
            // DataFrameQtSortModel::lessThan compares the raw source row instead of this text, so
            // formatting doesn't break sorting.
            return thousandsSeparatorInt(static_cast<size32>(index.row() + 1));
        }
        const std::string_view cell = _dataframe->at(index.column() - 1, index.row());
        return QString::fromUtf8(cell.data(), static_cast<int>(cell.size()));
    }

    if (role == Qt::ForegroundRole) {
        if (index.column() == dtp::ROWNUMBER_COLUMN) {
            return _rowNumberColor;
        }

        const QColor& color = _cachedColumnColors[_dataframe->metadata()->columnType(index.column() - 1)];
        return color.isValid() ? QVariant(color) : QVariant();
    }

    // first Row number column center aligned
    if (role == Qt::TextAlignmentRole) {
        if (index.column() == ROWNUMBER_COLUMN) {
            return Qt::AlignCenter;
        }
    }
    return QVariant();
}

// return true if we need to get more data
bool DataFrameQtModel::canFetchMore(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return false;
    }
    return _modelRows < _dataframe->rowCount();
}

void DataFrameQtModel::fetchMore(const QModelIndex& parent) {
    if (parent.isValid()) return;

    const size32 start = _modelRows;
    const size32 remainder = dataFrame()->rowCount() - start;
    const size32 itemsToFetch = (std::min)(_rowsToLoad, remainder);

    if (itemsToFetch == 0) return;

    beginInsertRows(QModelIndex(), start, start + itemsToFetch - 1);
    _modelRows += itemsToFetch;
    endInsertRows();
}

// Headers are currently unchanged through lifetime of dataframe.
// If removeColumns is ever implemented for example, we'll need to update _cachedHeaders
QVariant DataFrameQtModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole) {
        return QVariant();
    }

    // section sometimes is -1...
    if (orientation == Qt::Horizontal) {
        if (section < 0 || section >= static_cast<int>(_dataframe->columnCount()) + 1) {
            return QVariant();
        }

        // row-number column has no dataframe-backed header - it isn't part of the dataframe
        if (section == dtp::ROWNUMBER_COLUMN) {
            return QVariant("");
        }

        if (_cachedHeaders.size() != _dataframe->columnCount()) {
            _cachedHeaders.resize(_dataframe->columnCount());
        }

        const int realCol = section - 1;
        QVariant h = _cachedHeaders[realCol];
        if (h.isValid()) return h;

        // <1-based column index> - <column name> {<type abbreviation>}
        const std::string name = _dataframe->columnName(realCol);
        const ColumnType type = _dataframe->metadata() ? _dataframe->metadata()->columnType(realCol) : unknownColumn;
        QVariant header = QVariant(QString("%1 - %2 {%3}").arg(section).arg(QString::fromStdString(name)).arg(columnTypeAbbreviation(type)));
        _cachedHeaders[realCol] = header;
        return header;
    }

    return QVariant();
}

/**
 * Not implemented - do nothing for now
 * @param row
 * @param count
 * @param parent
 * @return
 */
bool DataFrameQtModel::removeRows(int row, int count, const QModelIndex& parent) {
    // DataFrame::removeRows is not implemented, so nothing can be removed. Signalling
    // begin/endRemoveRows here would make views drop rows that rowCount() still reports.
    Q_UNUSED(row);
    Q_UNUSED(count);
    Q_UNUSED(parent);
    return false;
}

void DataFrameQtModel::handleMessage(Message& msg) {
    switch (msg.id()) {
        case PreferenceUpdatedMessage::typeID: {
            // the preference dialog edits the application list in place, so re-read colours from it
            refreshColors();
            break;
        }
        case ThemeUpdatedMessage::typeID: {
            const ThemeUpdatedMessage& tm = dynamic_cast<const ThemeUpdatedMessage&>(msg);
            _theme = tm.theme();
            refreshColors();
            break;
        }
    }
}

}  // namespace dtp

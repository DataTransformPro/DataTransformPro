#include "MemoryMapModel.h"

#include <spdlog/sinks/basic_file_sink.h>

#include "model/dataframe/FastParser.h"
#include "io/Directory.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("MemoryMapModel", LOG_FILE());

MemoryMapModel::MemoryMapModel(const MemoryMapPtr& map, QObject* parent) : QAbstractTableModel(parent), _map(map) {
}

bool MemoryMapModel::loadFile(const QString& path, bool hasHeader) {
    beginResetModel();
    const bool loaded = _map->loadFile(path, hasHeader);
    endResetModel();
    if (!loaded) {
        logger->error("Failed to load memory map from file: {}", path.toStdString());
        return false;
    }
    logger->debug("Memory map loaded from file: {}", path.toStdString());
    return true;
}

QVariant MemoryMapModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || role != Qt::DisplayRole) return QVariant();

    // extractCell returns QString() for out-of-bounds columns (ragged rows).
    return _map->atQString(static_cast<size32>(index.column()), static_cast<size32>(index.row()));
}

// The MemoryMap's parsed row count is the source of truth for the number of rows.
int MemoryMapModel::rowCount(const QModelIndex& parent) const {
    // The parent.isValid() check exists because QAbstractTableModel supports hierarchical models.
    // Any valid parent means Qt is asking for child rows, which tables do not have.
    if (parent.isValid()) return 0;

    return _map->rowCount();
}

int MemoryMapModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;

    return _map->columnCount();
}

const std::vector<std::string>& MemoryMapModel::columnNames() const {
    return _map->columnNames();
}

}  // namespace dtp

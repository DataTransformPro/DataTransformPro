#include "TransformQtModel.h"

namespace dtp {

static const size32 COLUMN_STEP_NUMBER = 0;
static const size32 COLUMN_STEP_NAME = 1;
static const size32 COLUMN_STEP_STATUS = 2;
static const size32 COLUMN_STEP_DEBUG_STATUS = 3;

TransformQtModel::TransformQtModel(TransformPtr transform) : _transform(transform) {
    if (!transform) {
        throw std::invalid_argument("transform cannot be null");
    }
}

TransformQtModel::~TransformQtModel() {
}

int TransformQtModel::rowCount(const QModelIndex& parent) const {
    return _transform->size();
}

int TransformQtModel::columnCount(const QModelIndex& parent) const {
    return 4;
}

QVariant TransformQtModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole) {
        return QVariant();
    }


    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) {
        return QAbstractTableModel::headerData(section, orientation, role);
    }
    switch (section) {
        case COLUMN_STEP_NUMBER:
            return "Step";
        case COLUMN_STEP_NAME:
            return "Name";
        case COLUMN_STEP_STATUS:
            return "Status";
        case COLUMN_STEP_DEBUG_STATUS:
            return "Debug Status";
        default:
            return QVariant();
    }
}

QVariant TransformQtModel::data(const QModelIndex& index, int role) const {
    if (role == Qt::DisplayRole) {
        switch (index.column()) {
            case COLUMN_STEP_NUMBER:
                return QString::number(index.row());
            case COLUMN_STEP_NAME: {
                FunctionStepPtr step = _transform->step(index.row());
                return QString::fromStdString(step->name());
            }
            case COLUMN_STEP_STATUS:
                return "OK";
            case COLUMN_STEP_DEBUG_STATUS: {
                return "TODO";
            }
        }
    }
    return QVariant();
}
}  // namespace dtp
#include "TransformQtModel.h"

#include "io/Directory.h"
#include "model/transform/MapStep.h"
#include "model/transform/ReorderStep.h"

#include <QDataStream>
#include <QMimeData>
#include <spdlog/sinks/basic_file_sink.h>

namespace dtp {

static auto logger = spdlog::basic_logger_mt("TransformQtModel", LOG_FILE());

static constexpr size32 COLUMN_STEP_NUMBER = 0;
static constexpr size32 COLUMN_STEP_NAME = 1;
static constexpr size32 COLUMN_STEP_STATUS = 2;
static constexpr size32 COLUMN_STEP_DEBUG_STATUS = 3;

namespace {
// a new step reads and writes the fields of the transform's input frame. Null if name is not a step type
TransformStepPtr createStep(const QString& name, const PipelinePtr& pipeline, const DataFramePtr& frame) {
    if (name == REORDER_STEP) {
        // output starts empty: the user chooses the output fields in ReorderStepDialog
        const DataFrameSpec input = makeDataFrameSpec(frame);
        return std::make_shared<ReorderStep>(name.toStdString(), pipeline, input, DataFrameSpec(input.name()));
    }
    if (name == MAP_STEP) {
        return std::make_shared<MapStep>(name.toStdString(), pipeline, makeDataFrameSpec(frame), makeDataFrameSpec(frame));
    }
    return nullptr;
}
}  // namespace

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
                return QString::number(index.row() + 1);
            case COLUMN_STEP_NAME: {
                TransformStepPtr step = _transform->step(index.row());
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

Qt::ItemFlags TransformQtModel::flags(const QModelIndex& index) const {
    return QAbstractTableModel::flags(index) | Qt::ItemIsDropEnabled;
}

Qt::DropActions TransformQtModel::supportedDropActions() const {
    return Qt::CopyAction;
}

bool TransformQtModel::dropMimeData(const QMimeData* data, Qt::DropAction action, int, int, const QModelIndex&) {
    if (!data || action != Qt::CopyAction) {
        return false;
    }
    QByteArray encoded = data->data(mimeTypes().constFirst());
    QDataStream stream(&encoded, QIODevice::ReadOnly);

    bool added = false;
    while (!stream.atEnd()) {
        int sourceRow = 0;
        int sourceColumn = 0;
        QMap<int, QVariant> roles;
        stream >> sourceRow >> sourceColumn >> roles;

        const QString name = roles.value(Qt::DisplayRole).toString();
        try {
            //TODO FIX
            // const TransformStepPtr step = createStep(name, _transform->pipeline(), _transform->inputFrame()); //TODO FIX
            // if (!step) {
            //     logger->warn("Ignored drop of unknown step type: {}", name.toStdString());
            //     continue;
            // }
            // addStep(step);
            added = true;
        } catch (const std::exception& e) {
            // an exception must not cross the Qt event loop
            logger->error("Could not create step {}: {}", name.toStdString(), e.what());
        }
    }
    return added;
}

void TransformQtModel::addStep(const TransformStepPtr& step) {
    if (!step) {
        return;
    }
    const int row = rowCount(QModelIndex());
    beginInsertRows(QModelIndex(), row, row);
    _transform->addStep(step);
    endInsertRows();
}
}  // namespace dtp
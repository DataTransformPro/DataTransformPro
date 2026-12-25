#ifndef DTP_TRANSFORMQTMODEL_H
#define DTP_TRANSFORMQTMODEL_H
#include "model/transform/Transform.h"

#include <QAbstractTableModel>
#include <string_view>

namespace dtp {

// the step types a user can drop on the model
inline constexpr std::string_view REORDER_STEP = "Reorder Fields";
inline constexpr std::string_view TRANSFORM_STEP = "Transform Values";
inline constexpr std::string_view MAP_STEP = "Map Values";

/**
 * Model used in Transform Builder Tab. User defining transform
 */
class TransformQtModel : public QAbstractTableModel {
    TransformPtr _transform;

   public:
    TransformQtModel(TransformPtr _transform);

    ~TransformQtModel() override;

    int rowCount(const QModelIndex& parent) const override;

    int columnCount(const QModelIndex& parent) const override;

    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

    QVariant data(const QModelIndex& index, int role) const override;

    Qt::ItemFlags flags(const QModelIndex& index) const override;

    Qt::DropActions supportedDropActions() const override;

    // each dropped step type name appends a new step to the end of the transform, wherever the drop lands
    bool dropMimeData(const QMimeData* data, Qt::DropAction action, int row, int column, const QModelIndex& parent) override;

    // appends to the end of the transform
    void addStep(const TransformStepPtr& step);

    TransformQtModel(const TransformQtModel&) = delete;

    TransformQtModel(TransformQtModel&&) = delete;

    TransformQtModel& operator=(const TransformQtModel&) = delete;

    TransformQtModel& operator=(TransformQtModel&&) = delete;
};

}  // namespace dtp

#endif

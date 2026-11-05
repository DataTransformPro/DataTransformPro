#ifndef DTP_TRANSFORMQTMODEL_H
#define DTP_TRANSFORMQTMODEL_H
#include "model/transform/Transform.h"

#include <QAbstractTableModel>

namespace dtp {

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

    TransformQtModel(const TransformQtModel&) = delete;

    TransformQtModel(TransformQtModel&&) = delete;

    TransformQtModel& operator=(const TransformQtModel&) = delete;

    TransformQtModel& operator=(TransformQtModel&&) = delete;
};

}  // namespace dtp

#endif

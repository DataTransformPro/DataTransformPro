#ifndef DTP_MEMORYMAPMODEL_H
#define DTP_MEMORYMAPMODEL_H
#include <QAbstractTableModel>
#include "core/Global.h"
#include "core/ISubscriber.h"
#include "model/dataframe/MemoryMap.h"

namespace dtp {

class MemoryMapModel : public QAbstractTableModel {
    Q_OBJECT
    MemoryMapPtr _map;

   public:
    explicit MemoryMapModel(const MemoryMapPtr& map, QObject* parent = nullptr);

    bool loadFile(const QString& path, bool hasHeader = true);

    int rowCount(const QModelIndex& = QModelIndex()) const override;

    int columnCount(const QModelIndex& = QModelIndex()) const override;

    QVariant data(const QModelIndex&, int role) const override;

    const std::vector<std::string>& columnNames() const;

    MemoryMapModel(const MemoryMapModel&) = delete;

    MemoryMapModel(MemoryMapModel&&) = delete;

    MemoryMapModel& operator=(const MemoryMapModel&) = delete;

    MemoryMapModel& operator=(MemoryMapModel&&) = delete;
};

}  // namespace dtp

#endif

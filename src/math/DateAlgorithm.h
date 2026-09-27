#ifndef DTP_DATEALGO_H
#define DTP_DATEALGO_H

#include "ColumnAlgorithm.h"
#include "core/Global.h"
#include <QDateTime>

namespace dtp {

// we need Qt import here - deliberate exception to rules

// this is used on a known date column, after its loaded
// tracks the oldest and newest dates seen
class DateAlgorithm : public ColumnAlgorithm {
    QDateTime _oldest;
    QDateTime _newest;
    size32 _rows = 0;

   public:
    DateAlgorithm();

    void process(const QDateTime& date);

    void calculate() override;

    size32 rows() const;

    const QDateTime& oldest() const;

    const QDateTime& newest() const;

    DateAlgorithm(const DateAlgorithm&) = delete;

    DateAlgorithm(DateAlgorithm&&) = delete;

    DateAlgorithm& operator=(const DateAlgorithm&) = delete;

    DateAlgorithm& operator=(DateAlgorithm&&) = delete;
};

}  // namespace dtp

#endif

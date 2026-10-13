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
    size64 _invalid = 0;
    size32 _rows = 0;

   public:
    DateAlgorithm();

    void process(const QDateTime& date);

    void calculate() override;

    size32 rows() const;

    // false until at least one valid date is processed; oldest()/newest() are invalid QDateTimes until then
    bool valid() const;

    const QDateTime& oldest() const;

    const QDateTime& newest() const;

    size64 invalidCount() const;

    DateAlgorithm(const DateAlgorithm&) = delete;

    DateAlgorithm(DateAlgorithm&&) = delete;

    DateAlgorithm& operator=(const DateAlgorithm&) = delete;

    DateAlgorithm& operator=(DateAlgorithm&&) = delete;
};

}  // namespace dtp

#endif

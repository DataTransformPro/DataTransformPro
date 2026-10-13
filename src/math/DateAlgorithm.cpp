#include "DateAlgorithm.h"

namespace dtp {

// Starting values for the running oldest/newest: every real date is later than EARLIEST_DATE and
// earlier than LATEST_DATE, so the first processed date replaces both.
static const QDateTime EARLIEST_DATE(QDate(-292275056, 1, 1), QTime(0, 0, 0));
static const QDateTime LATEST_DATE(QDate(10000000, 1, 1), QTime(0, 0, 0));

DateAlgorithm::DateAlgorithm() : _oldest(LATEST_DATE), _newest(EARLIEST_DATE) {
}

void DateAlgorithm::process(const QDateTime& date) {
    // invalid dates should be ignored
    if (!date.isValid()) {
        _invalid++;
        return;
    }
    if (date > _newest) _newest = date;
    if (date < _oldest) _oldest = date;
    _rows++;
}

void DateAlgorithm::calculate() {
}

size32 DateAlgorithm::rows() const {
    return _rows;
}

size64 DateAlgorithm::invalid() const {
    return _invalid;
}

const QDateTime& DateAlgorithm::oldest() const {
    return _oldest;
}

const QDateTime& DateAlgorithm::newest() const {
    return _newest;
}

}  // namespace dtp

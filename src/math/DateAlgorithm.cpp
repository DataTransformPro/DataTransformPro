#include "DateAlgorithm.h"

namespace dtp {

DateAlgorithm::DateAlgorithm() = default;

void DateAlgorithm::process(const QDateTime& date) {
    // invalid dates should be ignored
    if (!date.isValid()) {
        _invalid++;
        return;
    }
    // first valid date seeds both bounds - no sentinel dates needed
    if (_rows == 0 || date > _newest) _newest = date;
    if (_rows == 0 || date < _oldest) _oldest = date;
    _rows++;
}

void DateAlgorithm::calculate() {
}

size64 DateAlgorithm::rows() const {
    return _rows;
}

size64 DateAlgorithm::invalidCount() const {
    return _invalid;
}

bool DateAlgorithm::valid() const {
    return _rows > 0;
}

const QDateTime& DateAlgorithm::oldest() const {
    return _oldest;
}

const QDateTime& DateAlgorithm::newest() const {
    return _newest;
}

}  // namespace dtp

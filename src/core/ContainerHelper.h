#ifndef DTP_CONTAINERHELPER_H
#define DTP_CONTAINERHELPER_H

#include <vector>
#include <algorithm>
#include <set>

namespace dtp {

template <class T>
bool setContains(const std::set<T>& v, const T& t) {
    return v.contains(t);
}

template <class T>
bool vectorContains(const std::vector<T>& v, const T& t) {
    return std::find(v.begin(), v.end(), t) != v.end();
}

template <typename T>
void addUnique(std::vector<T>& vec, const T& value) {
    if (std::find(vec.begin(), vec.end(), value) == vec.end()) {
        vec.emplace_back(value);
    }
}

}  // namespace dtp

#endif
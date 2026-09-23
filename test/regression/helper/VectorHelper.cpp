#include "../full/helper/VectorHelper.h"

std::string toStringList(const std::vector<std::string>& items) {
    std::string list;
    for (size_t i = 0; i < items.size(); ++i) {
        list += items[i];
        if (i < items.size() - 1) {
            list += ",";
        }
    }
    return list;
}
#ifndef DTP_TABUTIL_H
#define DTP_TABUTIL_H
#include "qt/DataFrameTab.h"

namespace dtp {

DataFrameTab* findTabByName(const QTabWidget* tab, const std::string& name);

void selectTabByName(QTabWidget* tab, const std::string& name);

}  // namespace dtp

#endif

#ifndef DTP_TABUTIL_H
#define DTP_TABUTIL_H
#include "qt/DataFrameTab.h"

namespace dtp {

DataFrameTab* findTabByName(const QTabWidget* tab, const std::string& name);

DataFrameTab* findTabById(const QTabWidget* tab, const Id& id);

void selectTabByName(QTabWidget* tab, const std::string& name);

void selectTabById(QTabWidget* tab, const Id& id);

}  // namespace dtp

#endif

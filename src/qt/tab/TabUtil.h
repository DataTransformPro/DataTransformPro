#ifndef DTP_TABUTIL_H
#define DTP_TABUTIL_H
#include "qt/DataFrameTab.h"

DataFrameTab* findTabByName(const QTabWidget* tab, const std::string& name);

#endif
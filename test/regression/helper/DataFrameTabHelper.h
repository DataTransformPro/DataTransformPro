#ifndef DATAFRAMETABHELPER_H
#define DATAFRAMETABHELPER_H
#include "model/dataframe/DataFrame.h"
#include "qt/DataFrameTab.h"

dtp::DataFrameTab* createDataFrameTab(const char* tabTitle, const dtp::DataFramePtr& df);

dtp::DataFrameTab* createDataFrameTab(const std::string& tabTitle, const dtp::DataFramePtr& df);

#endif
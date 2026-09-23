#ifndef DATAFRAMETABHELPER_H
#define DATAFRAMETABHELPER_H
#include "model/dataframe/DataFrame.h"
#include "qt/DataFrameTab.h"

DataFrameTab* createDataFrameTab(const char* tabTitle, const DataFramePtr& df);

DataFrameTab* createDataFrameTab(const std::string& tabTitle, const DataFramePtr& df);

#endif
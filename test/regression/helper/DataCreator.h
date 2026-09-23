#ifndef DATAHELPER_H
#define DATAHELPER_H
#include "model/dataframe/DataFrame.h"

// create test data frames
DataFramePtr createDataFrame1(const std::string& name);

DataFramePtr createDataFrame1(const char* name);

#endif
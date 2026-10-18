#ifndef SAMPLEDATA_H
#define SAMPLEDATA_H
#include <initializer_list>
#include <vector>

#include "math/Math.h"

double calculateStandardDeviation(const std::vector<double>& data, bool isSample = true);

double calculateMean(const std::initializer_list<double>& doubles);

double calculateMean(const std::initializer_list<int>& ints);

double calculateMedian(std::vector<double>& data);

double calculateMedian(const std::initializer_list<double>& doubles);

class SampleDouble {
   public:
    std::vector<double> data;
    int n = 4;
    double min = dtp::DTP_DOUBLE_MAX;
    double max = dtp::DTP_DOUBLE_MIN;
    double sum = 0;
    double mean = 0;
    double median = 0;
    double stddev = 0;
    double variance = 0;

    SampleDouble(const std::initializer_list<double>& d);

    // Operator overloading for array-like access
    double& operator[](size_t index) {
        return data[index];
    }

    const double& operator[](size_t index) const {
        return data[index];
    }
};

class SampleInt {
   public:
    std::vector<int> data;
    int n = 4;
    int min = INT_MAX;
    int max = INT_MIN;
    int sum = 0;
    double mean = 0;
    double median = 0;
    double stddev = 0;
    double variance = 0;

    SampleInt(const std::initializer_list<int>& d);

    // Operator overloading for array-like access
    int& operator[](size_t index) {
        return data[index];
    }

    const int& operator[](size_t index) const {
        return data[index];
    }
};

#endif
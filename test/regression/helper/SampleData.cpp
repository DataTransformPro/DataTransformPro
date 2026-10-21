#include "SampleData.h"

#include <algorithm>
#include <cmath>
#include <numeric>

double calculateStandardDeviation(const std::vector<double>& data, bool isSample) {
    if (data.empty()) {
        return 0.0;  // Or handle error appropriately
    }

    double sum = std::accumulate(data.begin(), data.end(), 0.0);
    double mean = sum / data.size();

    double sumSquaredDifferences = 0.0;
    for (double value : data) {
        sumSquaredDifferences += std::pow(value - mean, 2);
    }

    if (isSample && data.size() > 1) {
        return std::sqrt(sumSquaredDifferences / (data.size() - 1));
    }
    if (!isSample) {
        return std::sqrt(sumSquaredDifferences / data.size());
    }
    // Handle single element case for sample or empty case
    return 0.0;
}

double calculateMedian(std::vector<double>& data) {
    if (data.empty()) {
        return 0.0;  // Or handle error appropriately
    }

    // make a copy so sort does not screw up data order
    std::vector copy(data);
    std::ranges::sort(copy);
    int size = copy.size();

    if (size % 2 == 1) {
        // Odd
        return copy[size / 2];
    }
    // Even
    return (copy[size / 2 - 1] + copy[size / 2]) / 2.0;
}

double calculateMedian(const std::initializer_list<double>& doubles) {
    std::vector<double> data(doubles.begin(), doubles.end());
    return calculateMedian(data);
}

double calculateMean(const std::initializer_list<double>& doubles) {
    double sum = 0;
    for (auto d : doubles) {
        sum += d;
    }
    return sum / doubles.size();
}

double calculateMean(const std::initializer_list<int>& ints) {
    double sum = 0;
    for (auto d : ints) {
        sum += d;
    }
    return sum / ints.size();
}

SampleDouble::SampleDouble(const std::initializer_list<double>& doubles) {
    for (auto d : doubles) {
        data.push_back(d);
        sum += d;
        if (d < min) {
            min = d;
        }
        if (d > max) {
            max = d;
        }
    }

    n = data.size();
    mean = sum / n;
    median = calculateMedian(data);
    stddev = calculateStandardDeviation(data);
    variance = stddev * stddev;
}

SampleInt::SampleInt(const std::initializer_list<int>& doubles) {
    for (auto d : doubles) {
        data.push_back(d);
        sum += d;
        if (d < min) {
            min = d;
        }
        if (d > max) {
            max = d;
        }
    }

    n = data.size();
    mean = sum / n;
    std::vector<double> doubleData(data.begin(), data.end());
    median = calculateMedian(doubleData);
    stddev = calculateStandardDeviation(doubleData);
    variance = stddev * stddev;
}
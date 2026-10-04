#include "Summary.h"

#include "math/MaxAlgorithm.h"
#include "math/MeanAlgorithm.h"
#include "math/MedianAlgorithm.h"
#include "math/MinAlgorithm.h"
#include "math/SumAlgorithm.h"

namespace dtp {

// atom -> numeric value
void processItem(VectorAlgorithm& algo, double value) {
    algo.process(value);
}

// items are assumed to be numeric
void selectedCellSummary(NumericStatistics& statistics, const std::vector<double>& items) {
    MeanAlgorithm meanAlgorithm;
    MinAlgorithm minAlgorithm;
    MaxAlgorithm maxAlgorithm;
    MedianAlgorithm medianAlgorithm;
    SumAlgorithm sumAlgorithm;

    size32 i = 0;
    for (const auto& item : items) {
        meanAlgorithm.process(item);
        minAlgorithm.process(item);
        maxAlgorithm.process(item);
        medianAlgorithm.process(item);
        sumAlgorithm.process(item);
        i++;
    }
    while (medianAlgorithm.nextPass())
        for (const auto& item : items) medianAlgorithm.process(item);
    meanAlgorithm.calculate();
    minAlgorithm.calculate();
    maxAlgorithm.calculate();
    medianAlgorithm.calculate();
    sumAlgorithm.calculate();

    statistics.n = i;
    if (sumAlgorithm.valid()) statistics.sum = sumAlgorithm.result();
    if (minAlgorithm.valid()) statistics.min = minAlgorithm.result();
    if (maxAlgorithm.valid()) statistics.max = maxAlgorithm.result();
    if (meanAlgorithm.valid()) statistics.mean = meanAlgorithm.result();
    if (medianAlgorithm.valid()) statistics.median = medianAlgorithm.result();
}

}  // namespace dtp

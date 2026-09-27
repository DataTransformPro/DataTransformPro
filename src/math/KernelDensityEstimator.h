#ifndef DTP_KERNELDENSITYESTIMATOR_H
#define DTP_KERNELDENSITYESTIMATOR_H
#include "KdePoint.h"
#include "core/Global.h"

#include <optional>
#include <vector>

namespace dtp {

enum class BandwidthSelector { Scott, SheatherJones };

class KernelDensityEstimator {
   public:

    static constexpr size32 GRID_POINTS = 512;

    // Fills `densities` with GRID_POINTS points; left empty for a null-safe no-op or fewer than two finite values.
    // Non-finite values in `data` are ignored. Throws std::runtime_error if bandwidth selection fails.
    static void estimateDensityFunction(BandwidthSelector selector, const std::vector<double>& data, DensityVectorPtr& densities);

    KernelDensityEstimator() = delete;

    KernelDensityEstimator(const KernelDensityEstimator&) = delete;

    KernelDensityEstimator(KernelDensityEstimator&&) = delete;

    KernelDensityEstimator& operator=(const KernelDensityEstimator&) = delete;

    KernelDensityEstimator& operator=(KernelDensityEstimator&&) = delete;

   private:
    // Samples larger than this are binned into BINS bins (as R's bw.SJ does) for the Sheather-Jones functionals.
    static constexpr std::size_t BINNED_SAMPLE_THRESHOLD = 1000;
    static constexpr std::size_t BINS = 1000;

    // Points with multiplicities: `w[i]` observations located at `x[i]`; `total` is their sum.
    struct WeightedSample {
        std::vector<double> x;
        std::vector<double> w;
        double total = 0.0;
    };

    static WeightedSample makeWeightedSample(const std::vector<double>& data);

    static double dnorm(double u);

    static double phi4(double u);

    static double phi6(double u);

    static double quantileType7(const std::vector<double>& sorted, double p);

    static double interquartileRange(const std::vector<double>& data);

    static double functionalEstimator(const WeightedSample& sample, double h, double (*derivative)(double));

    static double roughnessFunctional4(const WeightedSample& sample, double h);

    static double roughnessFunctional6(const WeightedSample& sample, double h);
    template <typename F>
    static std::optional<double> findRootBrent(F f, double a, double b, double tol);

    static double bandwidthSheatherJones(const std::vector<double>& data);

    static double bandwidthScott(const std::vector<double>& data);
};

}  // namespace dtp

#endif

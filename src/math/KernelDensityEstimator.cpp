#include "KernelDensityEstimator.h"

#include "MathException.h"
#include "ext/kdepp/kde.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iterator>
#include <limits>
#include <optional>
#include <vector>

namespace dtp {

namespace {

// Robust spread of `data` for the normal-reference and plug-in bandwidth rules: min(sd, IQR / iqrDivisor).
// Falls back like R's bw.nrd0 when that is zero or not finite (e.g. many tied values): sd, then |data[0]|, then 1,
// so the returned scale is always positive.
double robustScale(double sd, double iqr, double iqrDivisor, const std::vector<double>& data) {
    const double scale = std::min(sd, iqr / iqrDivisor);
    if (std::isfinite(scale) && scale > 0.0) return scale;
    if (std::isfinite(sd) && sd > 0.0) return sd;
    if (!data.empty() && data.front() != 0.0) return std::fabs(data.front());
    return 1.0;
}

}  // namespace

// Public entry point: picks a bandwidth using `selector`, then returns GRID_POINTS estimated density points
// for `data`.
//
// Implementation: non-finite values (NaN/inf, e.g. missing CSV cells) are dropped first. With fewer than two
// finite values there is nothing to estimate and an empty vector is returned. Constant data has no spread to
// select a bandwidth from, so it always uses Scott's rule (with its scale fallback), whatever the selector.
DensityVector KernelDensityEstimator::estimateDensityFunction(BandwidthSelector selector, const std::vector<double>& data) {
    DensityVector densities;

    const std::vector<double>* samples = &data;
    std::vector<double> finiteData;
    if (!std::ranges::all_of(data, [](double v) { return std::isfinite(v); })) {
        std::ranges::copy_if(data, std::back_inserter(finiteData), [](double v) { return std::isfinite(v); });
        samples = &finiteData;
    }
    const std::vector<double>& sample = *samples;
    if (sample.size() < 2) return densities;

    constexpr std::size_t gridPoints = GRID_POINTS;
    constexpr double cut = 3.0;  // extend range by cut * bandwidth

    const auto [min_it, max_it] = std::ranges::minmax_element(sample);

    double bandwidth = 0.0;
    if (*min_it == *max_it) {
        bandwidth = bandwidthScott(sample);
    } else {
        switch (selector) {
            case BandwidthSelector::Scott:
                bandwidth = bandwidthScott(sample);
                break;
            case BandwidthSelector::SheatherJones:
                bandwidth = bandwidthSheatherJones(sample);
                break;
        }
    }
    if (!std::isfinite(bandwidth) || bandwidth <= 0.0) throw MathException("estimateDensityFunction: bandwidth selection failed");

    const double from = *min_it - cut * bandwidth;
    const double to = *max_it + cut * bandwidth;
    const double dx = (to - from) / static_cast<double>(gridPoints - 1);
    densities.reserve(gridPoints);

    // kdepp's Kde1d rejects constant data; every observation sits at one point, so the estimate is a single kernel
    if (*min_it == *max_it) {
        for (std::size_t i = 0; i < gridPoints; ++i) {
            const double x = from + static_cast<double>(i) * dx;
            densities.emplace_back(x, dnorm((x - *min_it) / bandwidth) / bandwidth);
        }
        return densities;
    }

    // kdepp's Kde1d stores bandwidth as the kernel variance (h = sigma^2), not sigma itself -
    // set_bandwidth() must be given bw^2
    kdepp::Kde1d kernel(sample);
    kernel.set_bandwidth(bandwidth * bandwidth);

    for (std::size_t i = 0; i < gridPoints; ++i) {
        const double x = from + static_cast<double>(i) * dx;
        densities.emplace_back(x, kernel.eval(x));
    }
    return densities;
}

// Standard normal density.
//
// Implementation: evaluates exp(-u^2/2)/sqrt(2*pi) directly. This is the kernel building block
// the higher-derivative helpers below multiply their polynomials by. Pure function, no state.
double KernelDensityEstimator::dnorm(double u) {
    return std::exp(-0.5 * u * u) / std::sqrt(2.0 * kdepp::kdemath::pi<double>());
}

// 4th derivative of normal density
//
// Implementation: computes the closed-form polynomial (u^4 - 6u^2 + 3) once and multiplies it by
// dnorm(u). Used as the "derivative" callback for functionalEstimator() when estimating roughnessFunctional4().
double KernelDensityEstimator::phi4(double u) {
    const double u2 = u * u;
    return (u2 * u2 - 6.0 * u2 + 3.0) * dnorm(u);
}

// 6th derivative of normal density
//
// Implementation: same approach as phi4 but with the degree-6 polynomial. Used as the
// "derivative" callback for functionalEstimator() when estimating roughnessFunctional6().
double KernelDensityEstimator::phi6(double u) {
    const double u2 = u * u;
    return (u2 * u2 * u2 - 15.0 * u2 * u2 + 45.0 * u2 - 15.0) * dnorm(u);
}

// Type-7 sample quantile (Hyndman & Fan, 1996; also the default in NumPy and Excel's PERCENTILE.INC):
// linear interpolation between order statistics.
//
// Implementation: requires a non-empty `sorted` in ascending order (the caller guarantees this; only asserted, to
// keep the hot path free of an extra O(n) scan). Converts probability p into a fractional index, takes the element
// at the floor and linearly blends it with the next element. Guards against reading past the end when p == 1 by
// returning the last element.
double KernelDensityEstimator::quantileType7(const std::vector<double>& sorted, double p) {
    assert(!sorted.empty() && std::ranges::is_sorted(sorted));

    const double h = (static_cast<double>(sorted.size()) - 1.0) * p;
    const auto lo = static_cast<std::size_t>(h);
    const double gamma = h - static_cast<double>(lo);
    if (lo + 1 >= sorted.size()) return sorted[lo];
    return sorted[lo] + gamma * (sorted[lo + 1] - sorted[lo]);
}

// Interquartile range (Q3 - Q1) of `data`, using type-7 quantiles.
//
// Implementation: quantiles need sorted input. If `data` is already sorted (an O(n) check) it is
// used as-is; otherwise a sorted copy is made (O(n log n)), so the caller's vector is never
// modified and already-sorted input avoids the copy and sort entirely.
double KernelDensityEstimator::interquartileRange(const std::vector<double>& data) {
    if (std::ranges::is_sorted(data)) return quantileType7(data, 0.75) - quantileType7(data, 0.25);

    std::vector<double> sorted = data;
    std::ranges::sort(sorted);
    return quantileType7(sorted, 0.75) - quantileType7(sorted, 0.25);
}

// Builds the weighted point set the SJ functionals are evaluated on.
//
// Implementation: up to BINNED_SAMPLE_THRESHOLD points are used exactly (weight 1 each). Larger samples are
// binned the way R's bw.SJ does (BINS bins spanning 1.01 * range): each non-empty bin becomes one point at its
// left edge weighted by its count. This makes every functional evaluation cost O(BINS^2) instead of O(n^2), at the
// price of an approximation error of the order of the bin width.
KernelDensityEstimator::WeightedSample KernelDensityEstimator::makeWeightedSample(const std::vector<double>& data) {
    WeightedSample sample;
    sample.total = static_cast<double>(data.size());

    const auto [min_it, max_it] = std::ranges::minmax_element(data);
    const double binWidth = (*max_it - *min_it) * 1.01 / static_cast<double>(BINS);
    if (data.size() <= BINNED_SAMPLE_THRESHOLD || !(binWidth > 0.0) || !std::isfinite(binWidth)) {
        sample.x = data;
        sample.w.assign(data.size(), 1.0);
        return sample;
    }

    const double firstBin = std::floor(*min_it / binWidth);
    const auto binCount = static_cast<std::size_t>(std::floor(*max_it / binWidth) - firstBin) + 1;
    std::vector<double> counts(binCount, 0.0);
    for (const double v : data) counts[static_cast<std::size_t>(std::floor(v / binWidth) - firstBin)] += 1.0;

    for (std::size_t i = 0; i < binCount; ++i) {
        if (counts[i] == 0.0) continue;
        sample.x.push_back((firstBin + static_cast<double>(i)) * binWidth);
        sample.w.push_back(counts[i]);
    }
    return sample;
}

// pairwise functional estimator (includes the i == j diagonal, as R's bw.SJ does):
// phiHat_r(h) = (1/(n(n-1) h^(r+1))) * sum_i sum_j phi^(r)((x_i - x_j)/h)
//
// Implementation: works on a weighted point set, where a point of weight w stands for w coincident observations.
// The derivative kernels are even, so the double sum over all observations is
// sum_a w_a^2 * phi(0) (the diagonal, and pairs sharing a point) plus twice the sum over pairs a < b of
// w_a * w_b * phi((x_a - x_b)/h). With unit weights that is the plain pairwise sum over i < j. Cost is quadratic in
// the number of points (at most BINS after binning). Note the extra 1/h^(r+1) factor is applied by the callers
// (roughnessFunctional4 and roughnessFunctional6), not here.
double KernelDensityEstimator::functionalEstimator(const WeightedSample& sample, double h, double (*derivative)(double)) {
    const std::size_t m = sample.x.size();
    double diagonalWeight = 0.0;
    double pairSum = 0.0;
    for (std::size_t a = 0; a < m; ++a) {
        diagonalWeight += sample.w[a] * sample.w[a];
        double inner = 0.0;
        for (std::size_t b = a + 1; b < m; ++b) inner += sample.w[b] * derivative((sample.x[a] - sample.x[b]) / h);
        pairSum += sample.w[a] * inner;
    }
    return (diagonalWeight * derivative(0.0) + 2.0 * pairSum) / (sample.total * (sample.total - 1.0));
}

// Estimates the roughness functional of the density's second derivative (the integral of f''(x)^2),
// using the 4th-derivative kernel at pilot bandwidth h. Thin wrapper: runs functionalEstimator()
// with phi4 and applies the 1/h^5 scaling.
double KernelDensityEstimator::roughnessFunctional4(const WeightedSample& sample, double h) {
    return functionalEstimator(sample, h, phi4) / std::pow(h, 5.0);
}

// Estimates the roughness functional of the density's third derivative (the integral of f'''(x)^2),
// using the 6th-derivative kernel at pilot bandwidth h. Thin wrapper: runs functionalEstimator()
// with phi6 and applies the 1/h^7 scaling.
double KernelDensityEstimator::roughnessFunctional6(const WeightedSample& sample, double h) {
    return functionalEstimator(sample, h, phi6) / std::pow(h, 7.0);
}

// Brent-Dekker root finder (the Forsythe/Malcolm/Moler "zeroin" algorithm).
// Needed because the bandwidth residual is not always monotonic on its bracket -
// e.g. for very small/degenerate samples it can cross zero more than once - and plain bisection
// then converges to an arbitrary root instead of the root a standard bracketing solver would find.
//
// Implementation: generic over any callable F (double -> double). Each iteration tries an interpolation
// step (secant or inverse quadratic) and falls back to bisection when that step is unsafe. Returns
// std::nullopt when f(a) and f(b) are not finite with opposite signs, when f returns a non-finite value,
// or when the 100-iteration cap is hit without converging.
template <typename F>
std::optional<double> KernelDensityEstimator::findRootBrent(F f, double a, double b, double tol) {
    double fa = f(a);
    double fb = f(b);
    if (!std::isfinite(fa) || !std::isfinite(fb) || (fa > 0.0) == (fb > 0.0)) return std::nullopt;
    double c = a, fc = fa;

    for (int it = 0; it < 100; ++it) {
        const double prevStep = b - a;

        if (std::fabs(fc) < std::fabs(fb)) {
            a = b;
            b = c;
            c = a;
            fa = fb;
            fb = fc;
            fc = fa;
        }

        const double tolAct = 2.0 * std::numeric_limits<double>::epsilon() * std::fabs(b) + tol / 2.0;
        double newStep = (c - b) / 2.0;

        if (std::fabs(newStep) <= tolAct || fb == 0.0) return b;

        if (std::fabs(prevStep) >= tolAct && std::fabs(fa) > std::fabs(fb)) {
            const double cb = c - b;
            double p, q;
            if (a == c) {
                const double t1 = fb / fa;
                p = cb * t1;
                q = 1.0 - t1;
            } else {
                const double q1 = fa / fc;
                const double t1 = fb / fc;
                const double t2 = fb / fa;
                p = t2 * (cb * q1 * (q1 - t1) - (b - a) * (t1 - 1.0));
                q = (q1 - 1.0) * (t1 - 1.0) * (t2 - 1.0);
            }
            if (p > 0.0)
                q = -q;
            else
                p = -p;

            if (p < (0.75 * cb * q - std::fabs(tolAct * q) / 2.0) && p < std::fabs(prevStep * q / 2.0)) newStep = p / q;
        }

        if (std::fabs(newStep) < tolAct) newStep = (newStep > 0.0) ? tolAct : -tolAct;

        a = b;
        fa = fb;
        b += newStep;
        fb = f(b);
        if (!std::isfinite(fb)) return std::nullopt;

        if ((fb > 0.0 && fc > 0.0) || (fb < 0.0 && fc < 0.0)) {
            c = a;
            fc = fa;
        }
    }
    return std::nullopt;
}

// Sheather-Jones "solve-the-equation" plug-in bandwidth rule (Sheather & Jones, 1991).
//
// Implementation: (1) computes a robust scale = min(stddev, IQR/1.349); (2) derives pilot
// bandwidths (pilotBandwidth4/6) and uses them to estimate the roughness functionals; (3) defines
// bandwidthResidual(h), whose root is the desired bandwidth; (4) brackets that root, widening the interval by 1.2x
// alternately at the top and bottom until the signs differ (throws MathException after 99
// attempts, or as soon as a residual is not finite); only the bound that moved is re-evaluated each attempt;
// (5) solves with findRootBrent, throwing if it fails.
// Cost is dominated by the functionalEstimator() calls: O(n^2) for small samples, O(BINS^2) once the data is
// binned (see makeWeightedSample()).
double KernelDensityEstimator::bandwidthSheatherJones(const std::vector<double>& data) {
    const double n = static_cast<double>(data.size());
    const double sd = kdepp::kdemath::std_dev(data);
    const double iqr = interquartileRange(data);
    const double scale = robustScale(sd, iqr, 1.349, data);

    // pilot bandwidths for estimating the 4th- and 6th-derivative roughness functionals
    const double pilotBandwidth4 = 1.24 * scale * std::pow(n, -1.0 / 7.0);
    const double pilotBandwidth6 = 1.23 * scale * std::pow(n, -1.0 / 9.0);
    const double kernelConstant = 1.0 / (2.0 * std::sqrt(kdepp::kdemath::pi<double>()) * n);

    // the 6th-derivative functional is negative, so negate it to get a positive ratio below
    const WeightedSample sample = makeWeightedSample(data);
    const double roughness4 = roughnessFunctional4(sample, pilotBandwidth4);
    const double negatedRoughness6 = -roughnessFunctional6(sample, pilotBandwidth6);
    if (!(roughness4 > 0.0) || !(negatedRoughness6 > 0.0)) throw MathException("bwSJ: pilot roughness estimate is not positive");
    const double pilotScaleFactor = 1.357 * std::pow(roughness4 / negatedRoughness6, 1.0 / 7.0);

    // residual of the solve-the-equation fixed point: zero when `bandwidth` satisfies the SJ equation
    auto bandwidthResidual = [&](double bandwidth) {
        const double pilotBandwidth = pilotScaleFactor * std::pow(bandwidth, 5.0 / 7.0);
        return std::pow(kernelConstant / roughnessFunctional4(sample, pilotBandwidth), 1.0 / 5.0) - bandwidth;
    };

    const double maxBandwidth = 1.144 * scale * std::pow(n, -1.0 / 5.0);
    double lowerBound = 0.1 * maxBandwidth;
    double upperBound = maxBandwidth;

    // each residual costs an O(BINS^2) functional, so only the bound that moved is re-evaluated
    double residualLower = bandwidthResidual(lowerBound);
    double residualUpper = bandwidthResidual(upperBound);
    for (int bracketAttempt = 1;; ++bracketAttempt) {
        if (!std::isfinite(residualLower) || !std::isfinite(residualUpper)) throw MathException("bwSJ: bandwidth equation is not finite");
        if (residualLower * residualUpper <= 0.0) break;
        if (bracketAttempt > 99) throw MathException("bwSJ: no solution in the specified range of bandwidths");
        if (bracketAttempt % 2 == 1) {
            upperBound *= 1.2;
            residualUpper = bandwidthResidual(upperBound);
        } else {
            lowerBound /= 1.2;
            residualLower = bandwidthResidual(lowerBound);
        }
    }

    // root find of bandwidthResidual on [lowerBound, upperBound], with tolerance 0.1 * lowerBound
    const double tolerance = 0.1 * lowerBound;
    const std::optional<double> root = findRootBrent(bandwidthResidual, lowerBound, upperBound, tolerance);
    if (!root) throw MathException("bwSJ: root finding did not converge");
    return *root;
}

// Scott's rule-of-thumb bandwidth (normal reference rule):
// h = 1.06 * min(stddev, IQR / 1.34) * n^(-1/5)
// Using the smaller of the two spread measures keeps outliers from inflating the bandwidth; see robustScale()
// for the fallback when that spread is zero.
double KernelDensityEstimator::bandwidthScott(const std::vector<double>& data) {
    const double n = static_cast<double>(data.size());
    const double sd = kdepp::kdemath::std_dev(data);
    const double iqr = interquartileRange(data);
    return 1.06 * robustScale(sd, iqr, 1.34, data) * std::pow(n, -1.0 / 5.0);
}

}  // namespace dtp

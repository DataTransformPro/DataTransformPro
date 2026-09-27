#include "core/Global.h"
#include "ext/kdepp/kde.h"
#include "math/KernelDensityEstimator.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace dtp;

/*

exact match to R:
data = c(-0.1, 0, 0.1, 0.1, 0.2)

# nrd is common variation given by Scott for r choosing the bandwidth of a Gaussian kernel density estimator.
kde_scott <- density(data, na.rm =T, bw="nrd")
kde_sj <- density(data, na.rm =T, bw="SJ")

print("\n------- Scott ----------")
print(paste0("bw=", kde_scott$bw))
print(round(kde_scott$x[1:10], 5))
print(round(kde_scott$y[1:10], 5))

print("\n------- Sheather Jones ----------")
print(paste0("bw=", kde_sj$bw))
print(round(kde_sj$x[1:10], 5))
print(round(kde_sj$y[1:10], 5))

# Plot density
par(mfrow=c(1,2))
plot(main="Scott", kde_scott)
plot(main="Sheather", kde_sj)
*/

static const int N = 10;

// R's type-7 (default) sample quantile: linear interpolation between order statistics.
double quantileType7(const std::vector<double>& sorted, double p) {
    const double h = (static_cast<double>(sorted.size()) - 1.0) * p;
    const auto lo = static_cast<std::size_t>(h);
    const double gamma = h - static_cast<double>(lo);
    if (lo + 1 >= sorted.size()) return sorted[lo];
    return sorted[lo] + gamma * (sorted[lo + 1] - sorted[lo]);
}

// R's bw.nrd(): the bandwidth rule used by density(x, bw = "nrd").
double bandwidthScott(std::vector<double> data) {
    std::ranges::sort(data);
    const double n = static_cast<double>(data.size());
    const double sd = kdepp::kdemath::std_dev(data);
    const double iqr = quantileType7(data, 0.75) - quantileType7(data, 0.25);
    return 1.06 * std::min(sd, iqr / 1.34) * std::pow(n, -1.0 / 5.0);
}

// standard normal density and its 4th/6th derivatives, as used by the Sheather-Jones functional
// estimators below (phi^(4)(u) = (u^4 - 6u^2 + 3) phi(u), phi^(6)(u) = (u^6 - 15u^4 + 45u^2 - 15) phi(u)).
namespace sj_detail {
double dnorm(double u) {
    return std::exp(-0.5 * u * u) / std::sqrt(2.0 * kdepp::kdemath::pi<double>());
}

double phi4(double u) {
    const double u2 = u * u;
    return (u2 * u2 - 6.0 * u2 + 3.0) * dnorm(u);
}

double phi6(double u) {
    const double u2 = u * u;
    return (u2 * u2 * u2 - 15.0 * u2 * u2 + 45.0 * u2 - 15.0) * dnorm(u);
}

// pairwise functional estimator (includes the i == j diagonal, as R's implementation does):
// phiHat_r(h) = (1/(n(n-1) h^(r+1))) * sum_i sum_j phi^(r)((x_i - x_j)/h)
double functional(const std::vector<double>& x, double h, double (*derivative)(double)) {
    const double n = static_cast<double>(x.size());
    double sum = 0.0;
    for (const double xi : x)
        for (const double xj : x) sum += derivative((xi - xj) / h);
    return sum / (n * (n - 1.0));
}

double SDh(const std::vector<double>& x, double h) {
    return functional(x, h, phi4) / std::pow(h, 5.0);
}

double TDh(const std::vector<double>& x, double h) {
    return functional(x, h, phi6) / std::pow(h, 7.0);
}

// Brent-Dekker root finder (the classic Forsythe/Malcolm/Moler "zeroin" algorithm that R's
// uniroot() is built on). Needed because fSD (below) is not always monotonic on its bracket -
// e.g. for very small/degenerate samples it can cross zero more than once - and plain bisection
// then converges to an arbitrary root instead of the one R's uniroot finds.
template <typename F>
double brentRoot(F f, double a, double b, double tol) {
    double fa = f(a);
    double fb = f(b);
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

        if ((fb > 0.0 && fc > 0.0) || (fb < 0.0 && fc < 0.0)) {
            c = a;
            fc = fa;
        }
    }
    return b;
}
}  // namespace sj_detail

// R's bw.SJ(x, method = "ste"): the Sheather-Jones "solve-the-equation" plug-in bandwidth rule
// (Sheather & Jones, 1991), matching R's default density(x, bw = "SJ") selector.
double bandwidthSheatherJones(const std::vector<double>& data) {
    using namespace sj_detail;

    const double n = static_cast<double>(data.size());
    const double sd = kdepp::kdemath::std_dev(data);
    std::vector<double> sorted = data;
    std::ranges::sort(sorted);
    const double iqr = quantileType7(sorted, 0.75) - quantileType7(sorted, 0.25);
    const double scale = std::min(sd, iqr / 1.349);

    const double a = 1.24 * scale * std::pow(n, -1.0 / 7.0);
    const double b = 1.23 * scale * std::pow(n, -1.0 / 9.0);
    const double c1 = 1.0 / (2.0 * std::sqrt(kdepp::kdemath::pi<double>()) * n);

    const double TD = -TDh(data, b);
    const double alph2 = 1.357 * std::pow(SDh(data, a) / TD, 1.0 / 7.0);

    auto fSD = [&](double h) { return std::pow(c1 / SDh(data, alph2 * std::pow(h, 5.0 / 7.0)), 1.0 / 5.0) - h; };

    const double hmax = 1.144 * scale * std::pow(n, -1.0 / 5.0);
    double lower = 0.1 * hmax;
    double upper = hmax;

    for (int itry = 1; fSD(lower) * fSD(upper) > 0.0; ++itry) {
        if (itry > 99) throw std::runtime_error("bwSJ: no solution in the specified range of bandwidths");
        if (itry % 2 == 1)
            upper *= 1.2;
        else
            lower /= 1.2;
    }

    // root find of fSD on [lower, upper], matching R's uniroot(..., tol = 0.1 * lower)
    const double tol = 0.1 * lower;
    return brentRoot(fSD, lower, upper, tol);
}

// Evaluates a Gaussian KDE with the given (std-deviation-scale) bandwidth over R density()'s
// default grid (n = 512 points, extended cut = 3 bandwidths past the data range) and prints the
// first 10 x/y values in R-like format, labelled with the given bandwidth rule's name.
void printKdeSample(const std::string& label, const std::vector<double>& data, double bw) {
    constexpr std::size_t n = 512;  // R density() default: n grid points
    constexpr double cut = 3.0;     // R density() default: extend range by cut * bw

    // kdepp's Kde1d stores bandwidth as the kernel variance (h = sigma^2), not sigma itself -
    // set_bandwidth() must be given bw^2 to match R's std-deviation-scale bandwidth.
    kdepp::Kde1d<double> kernel(data);
    kernel.set_bandwidth(bw * bw);

    const auto [min_it, max_it] = std::ranges::minmax_element(data);

    const double from = *min_it - cut * bw;
    const double to = *max_it + cut * bw;

    const double dx = (to - from) / static_cast<double>(n - 1);

    std::vector<double> x(n);
    std::vector<double> y(n);

    for (std::size_t i = 0; i < n; ++i) {
        x[i] = from + static_cast<double>(i) * dx;
        y[i] = kernel.eval(x[i]);
    }

    std::cout << label << " (bw = " << bw << ")\n";

    std::cout << "[x] " << std::fixed << std::setprecision(7);
    for (std::size_t i = 0; i < 10; ++i) {
        if (i != 0) std::cout << ' ';
        std::cout << x[i];
    }
    std::cout << '\n';

    std::cout << "[y] " << std::setprecision(8);
    for (std::size_t i = 0; i < N; ++i) {
        if (i != 0) std::cout << ' ';
        std::cout << y[i];
    }
    std::cout << '\n';
}

// Prints the first N points of an already-computed density function in the same layout as
// printKdeSample: a label line, then an "[x]" row and a "[y]" row. Unlike printKdeSample the
// bandwidth is not known here (the estimator chose it), so the label line omits "(bw = ...)".
void printKdeSample2(const char* label, const std::vector<KdePoint>& kde) {
    const std::size_t count = std::min<std::size_t>(N, kde.size());

    std::cout << label << " - TNG" << "\n";

    std::cout << "[x] " << std::fixed << std::setprecision(7);
    for (std::size_t i = 0; i < count; ++i) {
        if (i != 0) std::cout << ' ';
        std::cout << kde[i].x;
    }
    std::cout << '\n';

    std::cout << "[y] " << std::setprecision(8);
    for (std::size_t i = 0; i < count; ++i) {
        if (i != 0) std::cout << ' ';
        std::cout << kde[i].estimate;
    }
    std::cout << '\n';
}

int main() {
    const std::vector<double> data = {//-0.1, 0.0, 0.1, 0.1, 0.2
                                      89, 90, 95, 99, 100, 101, 102, 110, 120};

    printKdeSample("bw.nrd", data, bandwidthScott(data));
    printKdeSample("bw.SJ", data, bandwidthSheatherJones(data));

    auto kde = std::make_shared<DensityVector>();
    KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::Scott, data, kde);
    printKdeSample2("Scott", *kde);
    KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::SheatherJones, data, kde);
    printKdeSample2("Sheather", *kde);

    return 0;
}

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <random>
#include <span>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "math/KernelDensityEstimator.h"

using namespace dtp;

constexpr std::array MIXED_SAMPLE = {1.0,  1.0, 1.0,  1.0,  1.0,  1.0,  1.0,  1.0,  1.0, 1.0,  2.0,  2.4,  3.1,  1.02, 2.02, 2.44,
                                 3.12, 2.7, 1.64, 2.61, 1.76, 2.13, 2.32, 2.49, 4.1, 4.11, 4.02, 4.02, 4.02, 4.02, 4.03, 4.109};

constexpr std::array WOUND_HEALING = {
    0.1500,  -0.1660, 0.0200,  -0.0170, 0.1380,  0.2675,  0.0860, 0.0245, 0.3735,  0.4635,  0.2345,  0.2595,  0.2240, 0.2085,  0.2690,  0.2445,  0.1060,
    0.1835,  0.3025,  0.0180,  0.3340,  0.2985,  0.2840,  0.1815, 0.2050, 0.0665,  0.1595,  -0.0400, 0.1895,  0.0525, -0.0370, -0.0540, 0.1830,  0.2755,
    0.3115,  0.2215,  0.3630,  -0.1585, 0.6040,  0.6125,  0.4560, 0.5770, 0.3980,  0.1730,  0.2305,  0.3675,  0.5820, 0.4940,  -0.1665, 0.0925,  -0.0720,
    -0.1635, 0.0595,  -0.4050, -0.0475, -0.0815, -0.0135, 0.0060, 0.1160, 0.2060,  0.4190,  0.1985,  0.1390,  0.3350, 0.3090,  0.3955,  0.5110,  0.4620,
    0.1045,  0.0365,  -0.0010, 0.0505,  0.1895,  0.1170,  0.4465, 0.2945, -0.0290, 0.1850,  -0.2645, -0.0490, 0.1000, 0.2605,  0.0520,  0.1675,  0.4160,
    0.1185,  -0.1190, -0.1530, 0.0315,  0.0310,  0.0905,  0.0975, 0.0070, 0.3250,  0.0605,  0.3635,  -0.1535, 0.3560, -0.1710, -0.1865, -0.0200, 0.0765,
    0.4005,  -0.1675, 0.2475,  0.0980,  0.0675,  0.0820,  0.3355, 0.3235, 0.0000,  -0.0460, 0.6010,  0.1410,  0.5305, 0.1840,  0.0490};

constexpr double CUT = 3.0;

namespace {
std::vector<double> toVector(std::span<const double> values) {
    return {values.begin(), values.end()};
}
}  // namespace

constexpr std::array SAMPLE_FRACTION = {-0.1, 0.0, 0.1, 0.1, 0.2};
constexpr std::array SAMPLE_IQ = {89.0, 90.0, 95.0, 99.0, 100.0, 101.0, 102.0, 110.0, 120.0};
constexpr std::array SAMPLE_SMALL = {1.0, 2.0, 2.4, 3.1, 4.4, 4.6, 5.2};

// Compares the first 5 grid points against values produced by R (density(x, bw = "nrd" / "SJ", n = 512, cut = 3)).
// Scott's rule is closed-form, so x agrees with R to floating-point precision; bw.SJ in R uses a binned approximation,
// so its grid agrees only to ~0.5%. R evaluates y with a binned FFT, so y gets 1% relative error, or 0.2% of max(y)
// where the density is tiny (the tails). I can live with this.
namespace {
void checkFirstFive(BandwidthSelector selector, std::span<const double> data, const std::array<double, 5>& expectedX, const std::array<double, 5>& expectedY,
                    double yMax) {
    const double xTolerance = selector == BandwidthSelector::Scott ? 1e-9 : 5e-3;

    DensityVectorPtr result = std::make_shared<DensityVector>();
    KernelDensityEstimator::estimateDensityFunction(selector, toVector(data), result);

    REQUIRE(result->size() == KernelDensityEstimator::GRID_POINTS);
    for (std::size_t i = 0; i < expectedX.size(); ++i) {
        CAPTURE(i);
        REQUIRE_THAT((*result)[i].x, Catch::Matchers::WithinRel(expectedX[i], xTolerance));
        REQUIRE_THAT((*result)[i].estimate, Catch::Matchers::WithinAbs(expectedY[i], std::max(1e-2 * std::fabs(expectedY[i]), 2e-3 * yMax)));
    }
}
}  // namespace

TEST_CASE("Scott bandwidth matches hand calculation", "[KernelDensityEstimator2]") {
    // sd = 1.58114, IQR = 2 -> min(sd, IQR/1.34) = 1.49254; h = 1.06 * 1.49254 * 5^(-1/5) = 1.14631
    const std::vector<double> sample = {1.0, 2.0, 3.0, 4.0, 5.0};

    DensityVectorPtr result = std::make_shared<DensityVector>();
    KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::Scott, sample, result);

    REQUIRE(result->size() == KernelDensityEstimator::GRID_POINTS);
    const double expectedBandwidth = 1.06 * std::min(std::sqrt(2.5), 2.0 / 1.34) * std::pow(5.0, -0.2);
    REQUIRE_THAT(result->front().x, Catch::Matchers::WithinRel(1.0 - CUT * expectedBandwidth, 1e-9));
    REQUIRE_THAT(result->back().x, Catch::Matchers::WithinRel(5.0 + CUT * expectedBandwidth, 1e-9));
}

TEST_CASE("Scott density result", "[KernelDensityEstimator2]") {
    DensityVectorPtr result = std::make_shared<DensityVector>();
    KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::Scott, toVector(MIXED_SAMPLE), result);

    REQUIRE(result->size() == KernelDensityEstimator::GRID_POINTS);
    REQUIRE(std::ranges::is_sorted(*result, {}, &KdePoint::x));
    REQUIRE(std::ranges::all_of(*result, [](const KdePoint& p) { return p.estimate > 0.0; }));
}

TEST_CASE("SheatherJones density result", "[KernelDensityEstimator2]") {
    DensityVectorPtr result = std::make_shared<DensityVector>();
    KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::SheatherJones, toVector(MIXED_SAMPLE), result);

    REQUIRE(result->size() == KernelDensityEstimator::GRID_POINTS);
    REQUIRE(std::ranges::is_sorted(*result, {}, &KdePoint::x));
    REQUIRE(std::ranges::all_of(*result, [](const KdePoint& p) { return p.estimate > 0.0; }));

    // grid extends 3 bandwidths past the data range, so the ends sit outside [1.0, 4.11]
    REQUIRE(result->front().x < 1.0);
    REQUIRE(result->back().x > 4.11);
}

TEST_CASE("SheatherJones WoundHealing", "[KernelDensityEstimator2]") {
    DensityVectorPtr result = std::make_shared<DensityVector>();
    KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::SheatherJones, toVector(WOUND_HEALING), result);

    REQUIRE(result->size() == KernelDensityEstimator::GRID_POINTS);

    // unimodal data centred near 0.17: the density peak must lie inside the bulk of the sample
    const auto peak = std::ranges::max_element(*result, {}, &KdePoint::estimate);
    REQUIRE(peak->x > 0.05);
    REQUIRE(peak->x < 0.30);
}

TEST_CASE("SheatherJones symmetric data gives symmetric density", "[KernelDensityEstimator2]") {
    const std::vector sample = {-3.0, -2.0, -1.0, -0.5, 0.0, 0.5, 1.0, 2.0, 3.0};

    DensityVectorPtr result = std::make_shared<DensityVector>();
    KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::SheatherJones, sample, result);

    for (std::size_t i = 0; i < result->size() / 2; ++i) {
        const KdePoint& left = (*result)[i];
        const KdePoint& right = (*result)[result->size() - 1 - i];
        REQUIRE_THAT(left.x, Catch::Matchers::WithinAbs(-right.x, 1e-9));
        REQUIRE_THAT(left.estimate, Catch::Matchers::WithinAbs(right.estimate, 1e-9));
    }
}

TEST_CASE("input order does not change the result", "[KernelDensityEstimator2]") {
    std::vector<double> sorted = toVector(MIXED_SAMPLE);
    std::ranges::sort(sorted);
    std::vector reversed(sorted.rbegin(), sorted.rend());

    for (const auto selector : {BandwidthSelector::Scott, BandwidthSelector::SheatherJones}) {
        DensityVectorPtr fromSorted = std::make_shared<DensityVector>();
        DensityVectorPtr fromReversed = std::make_shared<DensityVector>();
        KernelDensityEstimator::estimateDensityFunction(selector, sorted, fromSorted);
        KernelDensityEstimator::estimateDensityFunction(selector, reversed, fromReversed);

        REQUIRE(fromSorted->size() == fromReversed->size());
        for (std::size_t i = 0; i < fromSorted->size(); ++i) {
            REQUIRE_THAT((*fromSorted)[i].x, Catch::Matchers::WithinRel((*fromReversed)[i].x, 1e-9));
            REQUIRE_THAT((*fromSorted)[i].estimate, Catch::Matchers::WithinRel((*fromReversed)[i].estimate, 1e-9));
        }
    }
}

TEST_CASE("input data is not modified", "[KernelDensityEstimator2]") {
    const std::vector<double> original = toVector(MIXED_SAMPLE);
    std::vector<double> sample = original;

    DensityVectorPtr result = std::make_shared<DensityVector>();
    KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::SheatherJones, sample, result);
    KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::Scott, sample, result);

    REQUIRE(sample == original);
}

TEST_CASE("result is replaced, not appended to", "[KernelDensityEstimator2]") {
    DensityVectorPtr result = std::make_shared<DensityVector>();
    KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::Scott, toVector(MIXED_SAMPLE), result);
    KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::Scott, toVector(MIXED_SAMPLE), result);

    REQUIRE(result->size() == KernelDensityEstimator::GRID_POINTS);
}

TEST_CASE("Scott first 5 points match R: five", "[KernelDensityEstimator2][R]") {
    checkFirstFive(BandwidthSelector::Scott, SAMPLE_FRACTION, {-0.271999950036946, -0.270739676259893, -0.26947940248284, -0.268219128705788, -0.266958854928735},
                   {0.0154970885362098, 0.0165418936810534, 0.017670071577821, 0.0188301425609246, 0.0201026137671331}, 3.39400740220404);
}

TEST_CASE("Sheather-Jones first 5 points match R: five", "[KernelDensityEstimator2][R]") {
    checkFirstFive(BandwidthSelector::SheatherJones, SAMPLE_FRACTION, {-0.17189569983195, -0.171027223511669, -0.170158747191387, -0.169290270871105, -0.168421794550824},
                   {0.0370563177005213, 0.0413233930354623, 0.0460126673671673, 0.0510720227457996, 0.056651081291382}, 6.65587603837292);
}

TEST_CASE("Scott first 5 points match R: hundreds", "[KernelDensityEstimator2][R]") {
    checkFirstFive(BandwidthSelector::Scott, SAMPLE_IQ, {78.2953650944823, 78.3979272663239, 78.5004894381654, 78.603051610007, 78.7056137818485},
                   {0.0001958650603814, 0.000214104728449501, 0.000233744925656286, 0.000254464892717737, 0.000277639680836439}, 0.0521790091909145);
}

TEST_CASE("Sheather-Jones first 5 points match R: hundreds", "[KernelDensityEstimator2][R]") {
    checkFirstFive(BandwidthSelector::SheatherJones, SAMPLE_IQ, {83.2577602124892, 83.3409000942408, 83.4240399759923, 83.5071798577438, 83.5903197394953},
                   {0.000306117791288211, 0.00034973963103287, 0.000398044034307747, 0.000452583501170287, 0.00051497104058922}, 0.0791870957047876);
}

TEST_CASE("Scott first 5 points match R: small", "[KernelDensityEstimator2][R]") {
    checkFirstFive(BandwidthSelector::Scott, SAMPLE_SMALL, {-2.32858817495194, -2.30734125450203, -2.28609433405212, -2.26484741360221, -2.2436004931523},
                   {0.000602750541086363, 0.000639484005987832, 0.00067684752727165, 0.000717701607374407, 0.000759468989020346}, 0.188483529778029);
}

TEST_CASE("Sheather-Jones first 5 points match R: small", "[KernelDensityEstimator2][R]") {
    checkFirstFive(BandwidthSelector::SheatherJones, SAMPLE_SMALL, {-2.16607996282055, -2.14546908233985, -2.12485820185914, -2.10424732137843, -2.08363644089773},
                   {0.000627967102578846, 0.000666200367854768, 0.000706528753843377, 0.000749366479083877, 0.000793685488964616}, 0.189057086051272);
}

TEST_CASE("Scott first 5 points match R: mixed", "[KernelDensityEstimator2][R]") {
    checkFirstFive(BandwidthSelector::Scott, MIXED_SAMPLE, {-0.930564775625565, -0.916922643431336, -0.903280511237107, -0.889638379042878, -0.875996246848648},
                   {0.00236348717505866, 0.00251646097755998, 0.00268194142922097, 0.00285499046217377, 0.00303722981463906}, 0.275525103906767);
}

TEST_CASE("Sheather-Jones first 5 points match R: mixed", "[KernelDensityEstimator2][R]") {
    checkFirstFive(BandwidthSelector::SheatherJones, MIXED_SAMPLE, {0.467331266689594, 0.475502181497071, 0.483673096304548, 0.491844011112025, 0.500014925919502},
                   {0.00839975145234263, 0.00965133693015677, 0.0110449704764449, 0.0125900937788951, 0.0143574781617178}, 0.771301828259212);
}

TEST_CASE("Scott first 5 points match R: wound", "[KernelDensityEstimator2][R]") {
    checkFirstFive(BandwidthSelector::Scott, WOUND_HEALING, {-0.657639888665198, -0.654659889100951, -0.651679889536704, -0.648699889972456, -0.645719890408209},
                   {0.000452231517760939, 0.000501672399695445, 0.000557530126286807, 0.000618450631467485, 0.000683932078282758}, 1.77877639981878);
}

TEST_CASE("Sheather-Jones first 5 points match R: wound", "[KernelDensityEstimator2][R]") {
    checkFirstFive(BandwidthSelector::SheatherJones, WOUND_HEALING, {-0.680419605071242, -0.677350448104231, -0.67428129113722, -0.671212134170209, -0.668142977203199},
                   {0.00041591881451667, 0.000459110221288027, 0.000506643096911188, 0.000559215842898981, 0.000615440098126098}, 1.75372030275704);
}

// Deterministic bimodal sample (2/3 N(0, 1), 1/3 N(5, 0.5)): mt19937's output sequence is fixed by the standard, and the
// normal deviates come from Box-Muller rather than std::normal_distribution, whose algorithm is implementation-defined.
namespace {
std::vector<double> makeBimodalSample(std::size_t n) {
    std::mt19937 engine(12345);
    const auto uniform = [&engine] { return (static_cast<double>(engine()) + 0.5) / 4294967296.0; };
    std::vector<double> data;
    data.reserve(n);
    while (data.size() < n) {
        const double radius = std::sqrt(-2.0 * std::log(uniform()));
        const double angle = 2.0 * std::numbers::pi * uniform();
        for (const double z : {radius * std::cos(angle), radius * std::sin(angle)}) {
            if (data.size() == n) break;
            data.push_back(data.size() % 3 == 2 ? 5.0 + 0.5 * z : z);
        }
    }
    return data;
}
}  // namespace

// Samples above 1000 points take the binned path (1000 bins, as in R's bw.SJ). Reference bandwidths are R's
// bw.SJ() on the sample above; the binned approximations differ from R's by up to ~0.6% (observed), so allow 1%.
// The bandwidth is recovered from the grid: it extends 3 bandwidths past the data range on each side.
TEST_CASE("Sheather-Jones binned path matches R bw.SJ", "[KernelDensityEstimator2][R]") {
    struct Case {
        std::size_t n;
        double bandwidth;
    };
    for (const auto& [n, expectedBandwidth] : {Case{1001, 0.234997728738306}, Case{5000, 0.159072734818741}, Case{50000, 0.0942636868895495}}) {
        CAPTURE(n);
        const std::vector<double> data = makeBimodalSample(n);

        DensityVectorPtr result = std::make_shared<DensityVector>();
        KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::SheatherJones, data, result);

        REQUIRE(result->size() == KernelDensityEstimator::GRID_POINTS);
        const auto [minIt, maxIt] = std::ranges::minmax_element(data);
        const double bandwidth = ((result->back().x - result->front().x) - (*maxIt - *minIt)) / 6.0;
        REQUIRE_THAT(bandwidth, Catch::Matchers::WithinRel(expectedBandwidth, 1e-2));
    }
}

// Generates the synthetic CSV files benchmarked by LoadBenchmark (see perf_combined.md).
//
// Usage: PerfDataGenerator --out-dir <dir> [--large] [--force]
//   --large  also generate the 2/5/10 GB tiers (1 GB is always generated)
//   --force  regenerate every file even if its sidecar stamp is current
//
// Content is deterministic on every platform: a hand-written splitmix64 generator (std::
// distributions differ between standard libraries) and std::to_chars number formatting (locale
// independent). Each shape uses one seed, so smaller tiers are byte-for-byte prefixes of larger ones.
#include <array>
#include <charconv>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

#include "PerfCommon.h"
#include "model/dataframe/Column.h"

using namespace dtp;
using namespace dtp::perf;

namespace fs = std::filesystem;

namespace {

constexpr size64 KB = 1000ULL;
constexpr size64 MB = 1000ULL * KB;
constexpr size64 GB = 1000ULL * MB;
constexpr size64 WRITE_BUFFER_BYTES = 8 * 1024 * 1024;
constexpr size64 FREE_SPACE_MARGIN = 1 * GB;
constexpr size64 NO_LIMIT = ~0ULL;

// splitmix64 - output fully defined by this code, so identical on every platform
class Rng {
    size64 _state;

   public:
    explicit Rng(size64 seed) : _state(seed) {}

    size64 next() {
        size64 z = (_state += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

    // [0, n) - modulo bias is irrelevant for test data
    size64 below(size64 n) {
        return next() % n;
    }

    // [0, 1)
    double unit() {
        return static_cast<double>(next() >> 11) * 0x1.0p-53;
    }

    double range(double lo, double hi) {
        return lo + (hi - lo) * unit();
    }
};

void appendReal(std::string& out, double value) {
    std::array<char, 32> buf{};
    const auto [end, ec] = std::to_chars(buf.data(), buf.data() + buf.size(), value);
    out.append(buf.data(), end);
}

void appendInt(std::string& out, long long value) {
    std::array<char, 24> buf{};
    const auto [end, ec] = std::to_chars(buf.data(), buf.data() + buf.size(), value);
    out.append(buf.data(), end);
}

// m.mmme-NN with mantissa in [1, 10) - built from parts rather than std::pow, whose rounding
// isn't guaranteed identical across libms
void appendSmallReal(std::string& out, Rng& rng, size32 minExp, size32 maxExp) {
    appendReal(out, rng.range(1.0, 10.0));
    out += "e-";
    appendInt(out, static_cast<long long>(minExp + rng.below(maxExp - minExp + 1)));
}

void appendQuoted(std::string& out, std::string_view value) {
    out += '"';
    out += value;
    out += '"';
}

// yyyy-MM-dd for days since 1970-01-01 (Howard Hinnant's civil_from_days)
void appendDate(std::string& out, long long days) {
    days += 719468;
    const long long era = days / 146097;
    const long long doe = days - era * 146097;
    const long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const long long mp = (5 * doy + 2) / 153;
    const long long d = doy - (153 * mp + 2) / 5 + 1;
    const long long m = mp < 10 ? mp + 3 : mp - 9;
    const long long y = yoe + era * 400 + (m <= 2 ? 1 : 0);
    appendInt(out, y);
    out += m < 10 ? "-0" : "-";
    appendInt(out, m);
    out += d < 10 ? "-0" : "-";
    appendInt(out, d);
}

// cardinality pools matching data/gene_cancer_sig_neg.csv
constexpr std::array<std::string_view, 33> CANCERS = {"ACC",  "BLCA", "BRCA", "CESC", "CHOL", "COAD", "DLBC", "ESCA", "GBM",  "HNSC", "KICH",
                                                     "KIRC", "KIRP", "LAML", "LGG",  "LIHC", "LUAD", "LUSC", "MESO", "OV",   "PAAD", "PCPG",
                                                     "PRAD", "READ", "SARC", "SKCM", "STAD", "TGCT", "THCA", "THYM", "UCEC", "UCS",  "UVM"};
constexpr std::array<std::string_view, 2> GENE_TYPES = {"tsg", "oncogene"};
constexpr std::array<std::string_view, 2> CNV_TYPES = {"Deletion", "Amplification"};
constexpr size64 GENE_POOL = 2000;

void appendGeneName(std::string& out, Rng& rng) {
    // deterministic synthetic symbol, e.g. "GQX1234"
    const size64 id = rng.below(GENE_POOL);
    out += '"';
    out += 'G';
    out += static_cast<char>('A' + id % 26);
    out += static_cast<char>('A' + (id / 26) % 26);
    appendInt(out, static_cast<long long>(id));
    out += '"';
}

template <size_t N>
void appendPick(std::string& out, Rng& rng, const std::array<std::string_view, N>& pool) {
    appendQuoted(out, pool[rng.below(N)]);
}

struct Shape {
    std::string_view name;
    std::string_view header;  // without line terminator
    std::vector<ColumnType> types;
    std::vector<std::pair<size32, std::string_view>> dateFormats;
    std::string_view eol = "\n";
    void (*row)(std::string& out, Rng& rng) = nullptr;
};

// data/gene_cancer_sig_neg.csv: 16 columns
void geneRow(std::string& out, Rng& rng) {
    appendGeneName(out, rng);
    out += ',';
    appendPick(out, rng, CANCERS);
    out += ',';
    appendPick(out, rng, GENE_TYPES);
    out += ',';
    appendReal(out, rng.range(-2.0, 2.0));  // CNV
    out += ',';
    appendReal(out, rng.range(0.1, 1.0));  // purity
    out += ',';
    appendReal(out, rng.range(1.5, 5.0));  // ploidy
    out += ',';
    appendReal(out, rng.range(0.0, 200.0));  // t_alt_count
    out += ',';
    appendReal(out, rng.range(0.0, 400.0));  // t_ref_count
    out += ',';
    appendReal(out, rng.range(0.0, 600.0));  // t_depth
    out += ',';
    appendReal(out, rng.unit());  // dna_vaf
    out += ',';
    appendSmallReal(out, rng, 1, 20);  // p_value_raw
    out += ',';
    appendReal(out, rng.range(-0.5, 0.5));  // slope
    out += ',';
    appendReal(out, rng.unit());  // p_cnv
    out += ',';
    appendInt(out, static_cast<long long>(rng.below(1000)));  // mutation_count
    out += ',';
    appendSmallReal(out, rng, 1, 18);  // p_value
    out += ',';
    appendPick(out, rng, CNV_TYPES);
}

void narrowRow(std::string& out, Rng& rng) {
    appendInt(out, static_cast<long long>(rng.below(1000000)));
    out += ',';
    appendReal(out, rng.range(-1000.0, 1000.0));
    out += ',';
    appendGeneName(out, rng);
}

constexpr size32 WIDE_COLUMNS = 1000;

void wideRow(std::string& out, Rng& rng) {
    for (size32 c = 0; c < WIDE_COLUMNS; c++) {
        if (c > 0) out += ',';
        appendReal(out, rng.range(0.0, 100.0));
    }
}

std::string wideHeader() {
    std::string header;
    for (size32 c = 0; c < WIDE_COLUMNS; c++) {
        if (c > 0) header += ',';
        header += "c";
        appendInt(header, c);
    }
    return header;
}

void mixedRow(std::string& out, Rng& rng) {
    appendDate(out, static_cast<long long>(rng.below(20000)));  // 1970..2024
    out += ',';
    out += rng.below(2) == 0 ? "true" : "false";
    out += ',';
    appendPick(out, rng, CANCERS);
    out += ',';
    appendGeneName(out, rng);
    out += ',';
    appendInt(out, static_cast<long long>(rng.below(100000)) - 50000);
    out += ',';
    appendReal(out, rng.range(-1.0e6, 1.0e6));
}

// fields with embedded delimiters, doubled quotes and newlines - FastParser's slow path
void quotedRow(std::string& out, Rng& rng) {
    appendInt(out, static_cast<long long>(rng.below(1000000)));
    out += ",\"";
    out += CANCERS[rng.below(CANCERS.size())];
    out += ", stage ";
    appendInt(out, static_cast<long long>(rng.below(4) + 1));
    out += "\",\"note says \"\"";
    out += GENE_TYPES[rng.below(GENE_TYPES.size())];
    out += "\"\"\",\"line one\nline ";
    appendInt(out, static_cast<long long>(rng.below(100)));
    out += "\",";
    appendReal(out, rng.unit());
}

const std::string WIDE_HEADER = wideHeader();

std::vector<Shape> shapes() {
    const std::vector<ColumnType> geneTypes = {characterColumn, categoryColumn, categoryColumn, realColumn, realColumn, realColumn,
                                               realColumn,      realColumn,     realColumn,     realColumn, realColumn, realColumn,
                                               realColumn,      integerColumn,  realColumn,     categoryColumn};
    constexpr std::string_view geneHeader =
        "\"gene\",\"cancer\",\"gene_type\",\"CNV\",\"purity\",\"ploidy\",\"t_alt_count\",\"t_ref_count\",\"t_depth\",\"dna_vaf\",\"p_value_raw\","
        "\"slope\",\"p_cnv\",\"mutation_count\",\"p_value\",\"cnv_type\"";
    return {
        {"gene", geneHeader, geneTypes, {}, "\n", geneRow},
        {"gene_crlf", geneHeader, geneTypes, {}, "\r\n", geneRow},
        {"narrow", "id,value,name", {integerColumn, realColumn, characterColumn}, {}, "\n", narrowRow},
        {"wide", WIDE_HEADER, std::vector<ColumnType>(WIDE_COLUMNS, realColumn), {}, "\n", wideRow},
        {"mixed",
         "date,flag,cancer,gene,count,amount",
         {dateColumn, booleanColumn, categoryColumn, characterColumn, integerColumn, realColumn},
         {{0, "yyyy-MM-dd"}},
         "\n",
         mixedRow},
        {"quoted", "id,location,note,text,score", {integerColumn, characterColumn, characterColumn, characterColumn, realColumn}, {}, "\n", quotedRow},
    };
}

struct Tier {
    std::string name;
    std::string_view shape;
    size64 targetBytes = NO_LIMIT;  // stop once the file reaches this size
    size64 maxRows = NO_LIMIT;      // or this many data rows
    bool header = true;
};

std::vector<Tier> tiers(bool large) {
    std::vector<Tier> result = {
        {"gene_empty", "gene", 0, 0, false},
        {"gene_header_only", "gene", NO_LIMIT, 0},
        {"gene_1row", "gene", NO_LIMIT, 1},
        {"gene_1KB", "gene", 1 * KB},
        {"gene_1MB", "gene", 1 * MB},
        {"gene_100MB", "gene", 100 * MB},
        {"gene_crlf_100MB", "gene_crlf", 100 * MB},
        {"narrow_100MB", "narrow", 100 * MB},
        {"wide_100MB", "wide", 100 * MB},
        {"mixed_100MB", "mixed", 100 * MB},
        {"quoted_100MB", "quoted", 100 * MB},
        {"gene_1GB", "gene", 1 * GB},
    };
    if (large) {
        result.push_back({"gene_2GB", "gene", 2 * GB});
        result.push_back({"gene_5GB", "gene", 5 * GB});
        result.push_back({"gene_10GB", "gene", 10 * GB});
    }
    return result;
}

const Shape& findShape(const std::vector<Shape>& all, std::string_view name) {
    for (const Shape& s : all)
        if (s.name == name) return s;
    throw std::runtime_error("unknown shape " + std::string(name));
}

size64 shapeSeed(std::string_view shape) {
    // FNV-1a of the shape name, so every shape gets its own stable seed
    size64 h = 1469598103934665603ULL;
    for (const char c : shape) h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
    return GENERATOR_SEED ^ h;
}

fs::path sidecarPath(const fs::path& csv) {
    return fs::path(csv.string() + std::string(SIDECAR_SUFFIX));
}

std::optional<nlohmann::json> readSidecar(const fs::path& csv) {
    try {
        std::ifstream in(sidecarPath(csv));
        if (!in) return std::nullopt;
        return nlohmann::json::parse(in);
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

// current if the stamp matches this generator and the csv still has the size it was written with
bool isCurrent(const fs::path& csv, const Tier& tier) {
    const std::optional<nlohmann::json> stamp = readSidecar(csv);
    if (!stamp) return false;
    std::error_code ec;
    const size64 size = fs::file_size(csv, ec);
    if (ec) return false;
    const nlohmann::json& s = *stamp;
    return s.value(KEY_VERSION, 0U) == GENERATOR_VERSION && s.value(KEY_SEED, 0ULL) == shapeSeed(tier.shape) &&
           s.value(KEY_SHAPE, std::string()) == tier.shape && s.value(KEY_TARGET_BYTES, 0ULL) == tier.targetBytes && s.value(KEY_BYTES, 0ULL) == size;
}

struct Written {
    size64 bytes = 0;
    size64 rows = 0;
};

Written writeCsv(const fs::path& tmp, const Shape& shape, const Tier& tier) {
    std::unique_ptr<std::FILE, decltype(&std::fclose)> file(std::fopen(tmp.string().c_str(), "wb"), &std::fclose);
    if (!file) throw std::runtime_error("cannot open " + tmp.string());

    Rng rng(shapeSeed(tier.shape));
    Written w;
    std::string buffer;
    buffer.reserve(WRITE_BUFFER_BYTES + 64 * KB);

    auto flush = [&] {
        if (buffer.empty()) return;
        if (std::fwrite(buffer.data(), 1, buffer.size(), file.get()) != buffer.size()) throw std::runtime_error("write failed for " + tmp.string());
        w.bytes += buffer.size();
        buffer.clear();
    };

    if (tier.header) {
        buffer += shape.header;
        buffer += shape.eol;
    }
    while (w.rows < tier.maxRows && w.bytes + buffer.size() < tier.targetBytes) {
        shape.row(buffer, rng);
        buffer += shape.eol;
        w.rows++;
        if (buffer.size() >= WRITE_BUFFER_BYTES) flush();
    }
    flush();
    if (std::fflush(file.get()) != 0) throw std::runtime_error("flush failed for " + tmp.string());
    return w;
}

void writeSidecar(const fs::path& csv, const Shape& shape, const Tier& tier, const Written& w) {
    nlohmann::ordered_json j;
    j[KEY_VERSION] = GENERATOR_VERSION;
    j[KEY_SEED] = shapeSeed(tier.shape);
    j[KEY_SHAPE] = tier.shape;
    j[KEY_TARGET_BYTES] = tier.targetBytes;
    j[KEY_BYTES] = w.bytes;
    j[KEY_ROWS] = w.rows;
    j[KEY_DELIMITER] = ",";
    j[KEY_HAS_HEADER] = tier.header;
    nlohmann::ordered_json types = nlohmann::ordered_json::array();
    for (const ColumnType t : shape.types) types.push_back(static_cast<int>(t));
    j[KEY_COLUMN_TYPES] = types;
    nlohmann::ordered_json formats = nlohmann::ordered_json::object();
    for (const auto& [col, fmt] : shape.dateFormats) formats[std::to_string(col)] = fmt;
    j[KEY_DATE_FORMATS] = formats;

    std::ofstream out(sidecarPath(csv));
    out << j.dump(2) << '\n';
    if (!out) throw std::runtime_error("cannot write " + sidecarPath(csv).string());
}

// true if the file is ready to benchmark
bool generate(const fs::path& outDir, const std::vector<Shape>& allShapes, const Tier& tier, bool force) {
    const fs::path csv = outDir / (tier.name + ".csv");
    if (!force && isCurrent(csv, tier)) {
        std::cout << "  up to date  " << csv.filename().string() << '\n';
        return true;
    }

    const fs::space_info space = fs::space(outDir);
    if (tier.targetBytes != NO_LIMIT && space.available < tier.targetBytes + FREE_SPACE_MARGIN) {
        std::cerr << "  SKIPPED     " << csv.filename().string() << ": needs " << (tier.targetBytes + FREE_SPACE_MARGIN) / MB << " MB free, only "
                  << space.available / MB << " MB available\n";
        return false;
    }

    // remove the stamp first so an interrupted run can never pair an old stamp with a new file
    std::error_code ec;
    fs::remove(sidecarPath(csv), ec);
    fs::remove(csv, ec);

    const Shape& shape = findShape(allShapes, tier.shape);
    const fs::path tmp = fs::path(csv.string() + ".tmp");
    std::cout << "  generating  " << csv.filename().string() << " ..." << std::flush;
    const Written w = writeCsv(tmp, shape, tier);
    fs::rename(tmp, csv);
    writeSidecar(csv, shape, tier, w);
    std::cout << ' ' << w.bytes / MB << " MB, " << w.rows << " rows\n";
    return true;
}

}  // namespace

int main(int argc, char* argv[]) {
    fs::path outDir;
    bool large = false;
    bool force = false;
    for (int i = 1; i < argc; i++) {
        const std::string_view arg = argv[i];
        if (arg == "--out-dir" && i + 1 < argc)
            outDir = argv[++i];
        else if (arg == "--large")
            large = true;
        else if (arg == "--force")
            force = true;
        else {
            std::cerr << "Usage: PerfDataGenerator --out-dir <dir> [--large] [--force]\n";
            return 2;
        }
    }
    if (outDir.empty()) {
        std::cerr << "PerfDataGenerator: --out-dir is required\n";
        return 2;
    }

    try {
        fs::create_directories(outDir);
        std::cout << "PerfDataGenerator: writing to " << outDir.string() << '\n';
        const std::vector<Shape> allShapes = shapes();
        std::vector<fs::path> ready;
        for (const Tier& tier : tiers(large))
            if (generate(outDir, allShapes, tier, force)) ready.push_back(outDir / (tier.name + ".csv"));

        std::ofstream manifest(outDir / MANIFEST_FILE);
        for (const fs::path& p : ready) manifest << p.string() << '\n';
        if (!manifest) throw std::runtime_error("cannot write manifest");
    } catch (const std::exception& e) {
        std::cerr << "PerfDataGenerator failed: " << e.what() << '\n';
        return 1;
    }
    return 0;
}

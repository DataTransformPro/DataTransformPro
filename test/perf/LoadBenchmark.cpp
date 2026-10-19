// Headless load benchmark: times DataFrameLoader on one CSV file and samples process memory.
// Run one process per file (cmake/RunPerf.cmake does this) so every file starts with a fresh heap.
//
// Usage: LoadBenchmark <file.csv> --json <out.json> [--iterations N] [--name NAME]
//                      [--timeout-sec S] [--evict-cache] [--no-phases]
//
// Metadata comes from <file>.csv.meta.json when PerfDataGenerator wrote one, otherwise from
// DelimiterAnalyzer (the same analysis FileController runs before showing FieldAnalyzerDialog,
// accepted with its defaults).
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <QCoreApplication>
#include <QDateTime>
#include <QDeadlineTimer>
#include <QSysInfo>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include "MemoryProbe.h"
#include "PerfCommon.h"
#include "controller/DelimiterAnalyzer.h"
#include "core/Id.h"
#include "helper/PreferenceHelper.h"
#include "io/Directory.h"
#include "model/convert/InputConversion.h"
#include "model/dataframe/DataFrameLoader.h"
#include "model/dataframe/DataFrameMetadata.h"
#include "model/dataframe/MemoryMap.h"

#if defined(DTP_OSX)
#include <sys/sysctl.h>
#elif defined(DTP_LINUX)
#include <fcntl.h>
#include <unistd.h>
#elif defined(DTP_WINDOWS)
#include <windows.h>
#endif

#ifndef DTP_PERF_BUILD_TYPE
#define DTP_PERF_BUILD_TYPE "unknown"
#endif

using namespace dtp;
using namespace dtp::perf;

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

namespace {

double msSince(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

// ---- build / machine description -------------------------------------------------------------

bool builtWithAsan() {
#if defined(__SANITIZE_ADDRESS__)
    return true;
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
    return true;
#else
    return false;
#endif
#else
    return false;
#endif
}

bool builtOptimized() {
#if defined(__OPTIMIZE__) || (defined(_MSC_VER) && defined(NDEBUG))
    return true;
#else
    return false;
#endif
}

std::string compilerName() {
#if defined(__VERSION__)
    return __VERSION__;
#elif defined(_MSC_VER)
    return "MSVC " + std::to_string(_MSC_VER);
#else
    return "unknown";
#endif
}

std::string cpuName() {
#if defined(DTP_OSX)
    char buf[256] = {};
    size_t len = sizeof(buf);
    if (sysctlbyname("machdep.cpu.brand_string", buf, &len, nullptr, 0) == 0) return buf;
#elif defined(DTP_LINUX)
    std::ifstream in("/proc/cpuinfo");
    std::string line;
    while (std::getline(in, line))
        if (line.starts_with("model name")) {
            const auto colon = line.find(':');
            if (colon != std::string::npos) return line.substr(colon + 2);
        }
#endif
    return QSysInfo::currentCpuArchitecture().toStdString();
}

size64 physicalMemory() {
#if defined(DTP_OSX)
    size64 mem = 0;
    size_t len = sizeof(mem);
    if (sysctlbyname("hw.memsize", &mem, &len, nullptr, 0) == 0) return mem;
#elif defined(DTP_LINUX)
    return static_cast<size64>(sysconf(_SC_PHYS_PAGES)) * static_cast<size64>(sysconf(_SC_PAGESIZE));
#elif defined(DTP_WINDOWS)
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status)) return status.ullTotalPhys;
#endif
    return 0;
}

nlohmann::ordered_json machineJson() {
    nlohmann::ordered_json m;
    m["os"] = QSysInfo::prettyProductName().toStdString();
    m["cpu"] = cpuName();
    m["ramBytes"] = physicalMemory();
    m["compiler"] = compilerName();
    m["buildType"] = DTP_PERF_BUILD_TYPE;
    m["asan"] = builtWithAsan();
    m["optimized"] = builtOptimized();
    return m;
}

// ---- metadata --------------------------------------------------------------------------------

struct FileSpec {
    std::string source;  // "sidecar" or "analyzer"
    std::string delimiter = ",";
    bool hasHeader = true;
    std::vector<ColumnType> types;
    std::map<size32, std::string> dateFormats;
};

std::optional<FileSpec> readSidecar(const fs::path& csv) {
    const fs::path sidecar(csv.string() + std::string(SIDECAR_SUFFIX));
    std::ifstream in(sidecar);
    if (!in) return std::nullopt;
    const nlohmann::json j = nlohmann::json::parse(in);
    FileSpec spec;
    spec.source = "sidecar";
    spec.delimiter = j.at(KEY_DELIMITER).get<std::string>();
    spec.hasHeader = j.at(KEY_HAS_HEADER).get<bool>();
    for (const auto& t : j.at(KEY_COLUMN_TYPES)) spec.types.push_back(static_cast<ColumnType>(t.get<int>()));
    for (const auto& [col, fmt] : j.at(KEY_DATE_FORMATS).items()) spec.dateFormats[static_cast<size32>(std::stoul(col))] = fmt.get<std::string>();
    return spec;
}

FileSpec analyzeFile(const fs::path& csv) {
    DelimiterAnalyzer analyzer(sampleFile(csv, 60));
    analyzer.analyzeFully();
    if (analyzer.isEmptyFile()) throw std::runtime_error("empty file - the app refuses to load it");
    FileSpec spec;
    spec.source = "analyzer";
    spec.delimiter = analyzer.chosenDelimiter();
    spec.types = analyzer.columns();
    for (size32 col = 0; col < spec.types.size(); col++)
        if (analyzer.isDateColumn(col)) spec.dateFormats[col] = analyzer.columnDateFormats(col).front();
    return spec;
}

// fresh per load: DataFrameDataThread writes converters into the metadata and marks it ready
DataFrameMetadataPtr makeMetadata(const FileSpec& spec) {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(static_cast<size32>(spec.types.size()));
    for (size32 col = 0; col < spec.types.size(); col++) meta->setColumnType(col, spec.types[col]);
    meta->setDelimiter(spec.delimiter);
    meta->setHeader(spec.hasHeader);
    return meta;
}

// what FieldAnalyzerDialog::results() returns when accepted unchanged: date mappings only
InputConversionPtr makeConversion(const FileSpec& spec) {
    InputConversionPtr conv = std::make_shared<InputConversion>();
    for (const auto& [col, fmt] : spec.dateFormats) conv->addMapping(col, dateColumn, dateColumn, fmt);
    return conv;
}

// ---- page cache ------------------------------------------------------------------------------

// best effort; returns what happened so the report can say whether the first run was really cold
std::string evictFromPageCache(const fs::path& csv) {
#if defined(DTP_LINUX)
    const int fd = open(csv.c_str(), O_RDONLY);
    if (fd < 0) return "failed to open";
    fdatasync(fd);
    const int rc = posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED);
    close(fd);
    return rc == 0 ? "posix_fadvise" : "posix_fadvise failed";
#else
    (void)csv;
    return "unsupported - run 'sudo purge' before the benchmark (DTP_PERF_PURGE=ON)";
#endif
}

// ---- measurement -----------------------------------------------------------------------------

nlohmann::ordered_json memoryJson(const MemorySample& s) {
    return {{"footprint", s.footprint}, {"rss", s.rss}, {"peakRss", s.peakRss}};
}

struct LoadResult {
    bool ok = false;
    std::string error;
    double loadMs = 0;
    double firstRowMs = 0;
    size64 rows = 0;
    size64 columns = 0;
    MemorySample after;
};

LoadResult timeLoad(const fs::path& csv, const FileSpec& spec, std::chrono::seconds timeout) {
    LoadResult r;
    DataFrameLoader loader(csv, makeMetadata(spec), stripQuotesPref(), makeConversion(spec));

    const Clock::time_point start = Clock::now();
    loader.spawn(NO_ID);
    // QThread::wait rather than polling hasCompleted(): no sleep granularity in small-file timings.
    // A failed load never emits complete(), so a finished thread is checked with loadFailed().
    const bool finished = loader.dataThread()->wait(QDeadlineTimer(std::chrono::duration_cast<std::chrono::milliseconds>(timeout)));
    // deliver the queued complete() slot so the whole completion chain is timed
    QCoreApplication::processEvents();
    r.loadMs = msSince(start);

    if (!finished || !loader.hasCompleted()) {
        r.error = "timed out after " + std::to_string(timeout.count()) + " s";
        return r;  // ~DataFrameLoader cancels the thread
    }
    if (loader.loadFailed()) {
        r.error = "load failed (see log/)";
        return r;
    }

    const DataFramePtr df = loader.dataFrame();
    r.rows = df->rowCount();
    r.columns = df->columnCount();
    if (r.rows > 0) {
        std::vector<std::string_view> row;
        const Clock::time_point rowStart = Clock::now();
        df->row(0, row);
        r.firstRowMs = msSince(rowStart);
    }
    QCoreApplication::processEvents();
    r.after = sampleMemory();
    r.ok = true;
    return r;
}

// one direct MemoryMap pass, splitting the load into its phases without touching src/
nlohmann::ordered_json timePhases(const fs::path& csv, const FileSpec& spec) {
    const DataFrameMetadataPtr meta = makeMetadata(spec);
    MemoryMap map(stripQuotesPref(), meta);

    Clock::time_point start = Clock::now();
    const bool loaded = map.loadFile(QString::fromStdString(csv.string()), meta->hasHeader());
    const double mapMs = msSince(start);
    if (!loaded) return {{"ok", false}};

    start = Clock::now();
    meta->addMetadataConverters(makeConversion(spec));
    const double convertersMs = msSince(start);

    double firstRowMs = 0;
    if (map.rowCount() > 0) {
        std::vector<std::string_view> row;
        start = Clock::now();
        map.row(row, 0);
        firstRowMs = msSince(start);
    }
    return {{"ok", true}, {"mapAndIndexMs", mapMs}, {"convertersMs", convertersMs}, {"firstRowMs", firstRowMs}, {"rowStride", map.rowStride()}};
}

struct Options {
    fs::path file;
    fs::path json;
    std::string name;
    size32 iterations = 5;
    std::chrono::seconds timeout{1800};
    bool evict = false;
    bool phases = true;
};

std::optional<Options> parseArgs(const QStringList& args) {
    Options o;
    for (qsizetype i = 1; i < args.size(); i++) {
        const QString& a = args[i];
        const bool hasValue = i + 1 < args.size();
        if (a == "--json" && hasValue)
            o.json = args[++i].toStdString();
        else if (a == "--iterations" && hasValue)
            o.iterations = std::max(1U, args[++i].toUInt());
        else if (a == "--name" && hasValue)
            o.name = args[++i].toStdString();
        else if (a == "--timeout-sec" && hasValue)
            o.timeout = std::chrono::seconds(args[++i].toLongLong());
        else if (a == "--evict-cache")
            o.evict = true;
        else if (a == "--no-phases")
            o.phases = false;
        else if (!a.startsWith("--") && o.file.empty())
            o.file = a.toStdString();
        else
            return std::nullopt;
    }
    if (o.file.empty() || o.json.empty()) return std::nullopt;
    if (o.name.empty()) o.name = o.file.stem().string();
    return o;
}

}  // namespace

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    // loaders log at info/debug to log/ during load - keep that I/O out of the timings
    spdlog::set_level(spdlog::level::warn);

    const std::optional<Options> opts = parseArgs(QCoreApplication::arguments());
    if (!opts) {
        std::cerr << "Usage: LoadBenchmark <file.csv> --json <out.json> [--iterations N] [--name NAME] "
                     "[--timeout-sec S] [--evict-cache] [--no-phases]\n";
        return 2;
    }

    nlohmann::ordered_json out;
    out["name"] = opts->name;
    out["file"] = opts->file.string();
    out["timestamp"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toStdString();
    out["machine"] = machineJson();
    if (builtWithAsan() || !builtOptimized())
        std::cerr << "WARNING: LoadBenchmark was built " << (builtWithAsan() ? "with AddressSanitizer" : "without optimization")
                  << " - timings and memory are not representative. Use build-profile (RelWithDebInfo).\n";

    const MemorySample baseline = sampleMemory();
    out["baseline"] = memoryJson(baseline);

    try {
        std::error_code ec;
        const size64 bytes = fs::file_size(opts->file, ec);
        if (ec) throw std::runtime_error("cannot stat file: " + ec.message());
        out["bytes"] = bytes;

        const std::optional<FileSpec> sidecar = readSidecar(opts->file);
        const FileSpec spec = sidecar ? *sidecar : analyzeFile(opts->file);
        out["metadataSource"] = spec.source;

        if (opts->evict) out["cacheEviction"] = evictFromPageCache(opts->file);

        nlohmann::ordered_json iterations = nlohmann::ordered_json::array();
        std::string error;
        for (size32 i = 0; i < opts->iterations; i++) {
            const LoadResult r = timeLoad(opts->file, spec, opts->timeout);
            if (!r.ok) {
                error = r.error;
                break;
            }
            out["rows"] = r.rows;
            out["columns"] = r.columns;
            iterations.push_back({{"loadMs", r.loadMs}, {"firstRowMs", r.firstRowMs}, {"memory", memoryJson(r.after)}});
            std::cout << opts->name << " #" << (i + 1) << ": " << r.loadMs << " ms\n";
        }
        out["iterations"] = iterations;
        if (!error.empty()) out["error"] = error;
        if (opts->phases && error.empty()) out["phases"] = timePhases(opts->file, spec);
    } catch (const std::exception& e) {
        out["error"] = e.what();
    }

    std::ofstream json(opts->json);
    json << out.dump(2) << '\n';
    if (!json) {
        std::cerr << "LoadBenchmark: cannot write " << opts->json.string() << '\n';
        return 1;
    }
    if (out.contains("error")) {
        std::cerr << opts->name << ": " << out["error"].get<std::string>() << '\n';
        return 3;  // recorded in the json; RunPerf.cmake keeps going
    }
    return 0;
}

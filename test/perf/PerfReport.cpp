// Turns the per-file JSON written by LoadBenchmark into one self-contained HTML report
// (inline CSS + SVG, no external resources). History is kept by committing the report to git.
//
// Usage: PerfReport --results <dir> --out <report.html> [--sha <git sha>]
//                   [--commit-date <date>]
//                   [--total-sec <seconds>] [--cache <description>]
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "PerfCommon.h"

using namespace dtp;
using namespace dtp::perf;

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace {

constexpr double MiB = 1024.0 * 1024.0;

struct FileResult {
    std::string name;
    size64 bytes = 0;
    size64 rows = 0;
    size64 columns = 0;
    std::string error;
    std::vector<double> loadMs;  // all iterations; [0] ran first (cold if the cache was purged)
    double firstRowMs = 0;
    size64 baselineFootprint = 0;
    size64 footprint = 0;  // after the first load - the only one measured on a fresh heap
    size64 rss = 0;
    size64 peakRss = 0;
    std::optional<json> phases;

    bool ok() const {
        return error.empty() && !loadMs.empty();
    }

    // later iterations run with a warm page cache; fall back to the only run there is
    std::vector<double> warm() const {
        return loadMs.size() > 1 ? std::vector<double>(loadMs.begin() + 1, loadMs.end()) : loadMs;
    }

    size64 footprintDelta() const {
        return footprint > baselineFootprint ? footprint - baselineFootprint : 0;
    }
};

double percentile(std::vector<double> v, double p) {
    if (v.empty()) return 0;
    std::ranges::sort(v);
    const double idx = p * static_cast<double>(v.size() - 1);
    const size_t lo = static_cast<size_t>(std::floor(idx));
    const size_t hi = static_cast<size_t>(std::ceil(idx));
    return v[lo] + (v[hi] - v[lo]) * (idx - static_cast<double>(lo));
}

double median(const std::vector<double>& v) {
    return percentile(v, 0.5);
}

FileResult parseResult(const json& j) {
    FileResult r;
    r.name = j.value("name", std::string("?"));
    r.bytes = j.value("bytes", 0ULL);
    r.rows = j.value("rows", 0ULL);
    r.columns = j.value("columns", 0ULL);
    r.error = j.value("error", std::string());
    r.baselineFootprint = j.contains("baseline") ? j["baseline"].value("footprint", 0ULL) : 0;
    if (j.contains("iterations")) {
        for (const json& it : j["iterations"]) {
            r.loadMs.push_back(it.value("loadMs", 0.0));
            r.peakRss = std::max(r.peakRss, it["memory"].value("peakRss", 0ULL));
        }
        if (!j["iterations"].empty()) {
            const json& first = j["iterations"][0];
            r.firstRowMs = first.value("firstRowMs", 0.0);
            r.footprint = first["memory"].value("footprint", 0ULL);
            r.rss = first["memory"].value("rss", 0ULL);
        }
    }
    if (j.contains("phases") && j["phases"].value("ok", false)) r.phases = j["phases"];
    return r;
}

// ---- formatting ------------------------------------------------------------------------------

std::string escape(std::string_view s) {
    std::string out;
    for (const char c : s) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            default: out += c;
        }
    }
    return out;
}

std::string fixed(double v, int decimals) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(decimals) << v;
    return os.str();
}

std::string formatBytes(double bytes) {
    if (bytes >= 1e9) return fixed(bytes / 1e9, 2) + " GB";
    if (bytes >= 1e6) return fixed(bytes / 1e6, 1) + " MB";
    if (bytes >= 1e3) return fixed(bytes / 1e3, 1) + " KB";
    return fixed(bytes, 0) + " B";
}

std::string formatMs(double ms) {
    if (ms >= 10000) return fixed(ms / 1000, 1) + " s";
    if (ms >= 100) return fixed(ms, 0) + " ms";
    if (ms >= 1) return fixed(ms, 1) + " ms";
    return fixed(ms, 3) + " ms";
}

std::string formatMemory(size64 bytes) {
    return fixed(static_cast<double>(bytes) / MiB, 1) + " MiB";
}

std::string formatCount(double v) {
    if (v >= 1e9) return fixed(v / 1e9, 2) + " G";
    if (v >= 1e6) return fixed(v / 1e6, 2) + " M";
    if (v >= 1e3) return fixed(v / 1e3, 1) + " K";
    return fixed(v, 0);
}

// ---- svg -------------------------------------------------------------------------------------

struct Point {
    double x;
    double y;
    std::string label;
    std::string tip;
    bool large;
};

std::string memTick(double v);

// log-log scatter; points with non-positive values can't be placed and are skipped
std::string logLogChart(const std::string& title, const std::string& yLabel, const std::vector<Point>& all, std::string (*yFormat)(double)) {
    std::vector<Point> pts;
    for (const Point& p : all)
        if (p.x > 0 && p.y > 0) pts.push_back(p);
    if (pts.empty()) return "";

    constexpr double W = 640, H = 360, L = 72, R = 24, T = 16, B = 48;
    auto decade = [](double v, bool up) { return up ? std::ceil(std::log10(v)) : std::floor(std::log10(v)); };
    double x0 = 1e300, x1 = 0, y0 = 1e300, y1 = 0;
    for (const Point& p : pts) {
        x0 = std::min(x0, p.x);
        x1 = std::max(x1, p.x);
        y0 = std::min(y0, p.y);
        y1 = std::max(y1, p.y);
    }
    const double lx0 = decade(x0, false), lx1 = std::max(decade(x1, true), lx0 + 1);
    const double ly0 = decade(y0, false), ly1 = std::max(decade(y1, true), ly0 + 1);
    auto sx = [&](double v) { return L + (W - L - R) * (std::log10(v) - lx0) / (lx1 - lx0); };
    auto sy = [&](double v) { return H - B - (H - T - B) * (std::log10(v) - ly0) / (ly1 - ly0); };

    std::ostringstream os;
    os << "<figure class=\"chart\"><figcaption>" << escape(title) << "</figcaption>"
       << "<svg viewBox=\"0 0 " << W << ' ' << H << "\" role=\"img\" aria-label=\"" << escape(title) << "\">";
    for (double d = lx0; d <= lx1; d++) {
        const double x = sx(std::pow(10, d));
        os << "<line class=\"grid\" x1=\"" << fixed(x, 1) << "\" y1=\"" << T << "\" x2=\"" << fixed(x, 1) << "\" y2=\"" << H - B << "\"/>"
           << "<text class=\"tick\" x=\"" << fixed(x, 1) << "\" y=\"" << H - B + 18 << "\" text-anchor=\"middle\">" << escape(memTick(std::pow(10, d))) << "</text>";
    }
    for (double d = ly0; d <= ly1; d++) {
        const double y = sy(std::pow(10, d));
        os << "<line class=\"grid\" x1=\"" << L << "\" y1=\"" << fixed(y, 1) << "\" x2=\"" << W - R << "\" y2=\"" << fixed(y, 1) << "\"/>"
           << "<text class=\"tick\" x=\"" << L - 8 << "\" y=\"" << fixed(y + 4, 1) << "\" text-anchor=\"end\">" << escape(yFormat(std::pow(10, d))) << "</text>";
    }
    os << "<line class=\"axis\" x1=\"" << L << "\" y1=\"" << H - B << "\" x2=\"" << W - R << "\" y2=\"" << H - B << "\"/>"
       << "<text class=\"axis-label\" x=\"" << (L + W - R) / 2 << "\" y=\"" << H - 8 << "\" text-anchor=\"middle\">File size (log)</text>"
       << "<text class=\"axis-label\" transform=\"translate(16 " << (T + H - B) / 2 << ") rotate(-90)\" text-anchor=\"middle\">" << escape(yLabel) << "</text>";
    for (const Point& p : pts) {
        os << "<g class=\"pt\" tabindex=\"0\"><title>" << escape(p.tip) << "</title>"
           << "<circle class=\"hit\" cx=\"" << fixed(sx(p.x), 1) << "\" cy=\"" << fixed(sy(p.y), 1) << "\" r=\"12\"/>"
           << "<circle class=\"dot " << (p.large ? "s2" : "s1") << "\" cx=\"" << fixed(sx(p.x), 1) << "\" cy=\"" << fixed(sy(p.y), 1) << "\" r=\"5\"/></g>";
    }
    os << "</svg><div class=\"legend\"><span><i class=\"s1\"></i>Small files (&lt; 1 GB)</span><span><i class=\"s2\"></i>Large files (&ge; 1 GB)</span></div></figure>";
    return os.str();
}

std::string msTick(double v) {
    if (v >= 1000) return fixed(v / 1000, 0) + " s";
    if (v >= 1) return fixed(v, 0) + " ms";
    return fixed(v, v >= 0.1 ? 1 : (v >= 0.01 ? 2 : 3)) + " ms";
}

// axis ticks sit on exact powers of ten, so no decimals
std::string memTick(double v) {
    if (v >= 1e9) return fixed(v / 1e9, 0) + " GB";
    if (v >= 1e6) return fixed(v / 1e6, 0) + " MB";
    if (v >= 1e3) return fixed(v / 1e3, 0) + " KB";
    return fixed(v, 0) + " B";
}

// ---- html ------------------------------------------------------------------------------------

constexpr std::string_view CSS = R"CSS(
:root{color-scheme:light;--surface:#fcfcfb;--surface-2:#f2f1ee;--ink:#0b0b0b;--ink-2:#52514e;--ink-3:#8a8984;--rule:#e2e1dc;
--s1:#2a78d6;--s2:#eb6834;--bad:#c42b2b}
@media (prefers-color-scheme:dark){:root:not([data-theme="light"]){color-scheme:dark;--surface:#1a1a19;--surface-2:#242423;--ink:#f0efec;
--ink-2:#c3c2b7;--ink-3:#8f8e86;--rule:#33332f;--s1:#3987e5;--s2:#d95926;--bad:#ef6b6b}}
:root[data-theme="dark"]{color-scheme:dark;--surface:#1a1a19;--surface-2:#242423;--ink:#f0efec;--ink-2:#c3c2b7;--ink-3:#8f8e86;--rule:#33332f;
--s1:#3987e5;--s2:#d95926;--bad:#ef6b6b}
*{box-sizing:border-box}
body{margin:0;background:var(--surface);color:var(--ink);font:14px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif}
main{max-width:1400px;margin:0 auto;padding:24px 16px 48px}
h1{font-size:22px;margin:0 0 4px}h2{font-size:17px;margin:32px 0 8px}
.sub{color:var(--ink-2);margin:0 0 4px}
.commit{margin:0 0 20px}.commit code{font-size:15px;font-weight:600}
.meta{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:8px 24px;margin:0 0 16px;padding:12px 16px;background:var(--surface-2);border-radius:8px}
.meta div{min-width:0}.meta dt{color:var(--ink-3);font-size:12px}.meta dd{margin:0;overflow-wrap:anywhere}
.tiles{display:grid;grid-template-columns:repeat(auto-fit,minmax(180px,1fr));gap:12px;margin:0 0 8px}
.tile{padding:12px 16px;border:1px solid var(--rule);border-radius:8px}.tile b{display:block;font-size:20px}.tile span{color:var(--ink-2);font-size:12px}
.note{color:var(--ink-2);font-size:13px;max-width:900px}
.warn{color:var(--bad);font-weight:600}
.scroll{overflow-x:auto;border:1px solid var(--rule);border-radius:8px}
table{border-collapse:collapse;width:100%;font-variant-numeric:tabular-nums}
th,td{padding:6px 10px;border-bottom:1px solid var(--rule);text-align:right;white-space:nowrap}
th{position:sticky;top:0;background:var(--surface-2);font-weight:600;font-size:12px;color:var(--ink-2)}
td:first-child,th:first-child{text-align:left}
tr:last-child td{border-bottom:0}
td.fail{color:var(--bad);text-align:left;white-space:normal}
.charts{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,520px),1fr));gap:16px}
.chart{margin:0;padding:12px;border:1px solid var(--rule);border-radius:8px}
.chart figcaption{font-weight:600;margin-bottom:4px}
.chart svg{width:100%;height:auto;display:block}
.grid{stroke:var(--rule);stroke-width:1}.axis{stroke:var(--ink-3);stroke-width:1}
.tick{fill:var(--ink-3);font-size:11px}.axis-label{fill:var(--ink-2);font-size:12px}
.hit{fill:transparent}.dot{stroke:var(--surface);stroke-width:2}.dot.s1{fill:var(--s1)}.dot.s2{fill:var(--s2)}
.pt:hover .dot,.pt:focus .dot{stroke:var(--ink);stroke-width:2}.pt:focus{outline:none}
.legend{display:flex;gap:16px;color:var(--ink-2);font-size:12px;margin-top:4px}
.legend i{display:inline-block;width:10px;height:10px;border-radius:50%;margin-right:6px;vertical-align:-1px}
.legend i.s1{background:var(--s1)}.legend i.s2{background:var(--s2)}
)CSS";

std::string tableSection(const std::string& title, const std::vector<FileResult>& files) {
    if (files.empty()) return "";
    std::ostringstream os;
    os << "<h2>" << escape(title) << "</h2><div class=\"scroll\"><table><thead><tr>"
       << "<th>File</th><th>Size</th><th>Rows</th><th>Cols</th><th>Runs</th><th>First run</th><th>Median</th><th>Min</th><th>p95</th>"
       << "<th>MB/s</th><th>Rows/s</th><th>Map + index</th><th>Converters</th><th>First row</th>"
       << "<th>Baseline</th><th>Footprint &Delta;</th><th>RSS</th><th>Peak RSS</th><th>&Delta; / MB input</th></tr></thead><tbody>";
    for (const FileResult& f : files) {
        os << "<tr><td>" << escape(f.name) << "</td><td>" << formatBytes(static_cast<double>(f.bytes)) << "</td>";
        if (!f.ok()) {
            os << "<td colspan=\"17\" class=\"fail\">FAILED: " << escape(f.error) << "</td></tr>";
            continue;
        }
        const std::vector<double> warm = f.warm();
        const double med = median(warm);
        const double seconds = med / 1000.0;
        const double mb = static_cast<double>(f.bytes) / 1e6;
        os << "<td>" << formatCount(static_cast<double>(f.rows)) << "</td><td>" << f.columns << "</td><td>" << f.loadMs.size() << "</td>"
           << "<td>" << formatMs(f.loadMs.front()) << "</td><td>" << formatMs(med) << "</td><td>" << formatMs(*std::ranges::min_element(warm)) << "</td>"
           << "<td>" << formatMs(percentile(warm, 0.95)) << "</td>"
           << "<td>" << (seconds > 0 ? fixed(mb / seconds, 0) : "-") << "</td>"
           << "<td>" << (seconds > 0 ? formatCount(static_cast<double>(f.rows) / seconds) : "-") << "</td>";
        if (f.phases)
            os << "<td>" << formatMs((*f.phases).value("mapAndIndexMs", 0.0)) << "</td><td>" << formatMs((*f.phases).value("convertersMs", 0.0)) << "</td>";
        else
            os << "<td>-</td><td>-</td>";
        os << "<td>" << formatMs(f.firstRowMs) << "</td>"
           << "<td>" << formatMemory(f.baselineFootprint) << "</td><td>" << formatMemory(f.footprintDelta()) << "</td>"
           << "<td>" << formatMemory(f.rss) << "</td><td>" << formatMemory(f.peakRss) << "</td>"
           << "<td>" << (mb > 0 ? fixed(static_cast<double>(f.footprintDelta()) / MiB / mb, 3) + " MiB" : "-") << "</td></tr>";
    }
    os << "</tbody></table></div>";
    return os.str();
}

struct Options {
    fs::path results;
    fs::path out;
    std::string sha = "unknown";  // RunPerf.cmake appends "-dirty" for uncommitted changes
    std::string commitDate;
    std::string cache = "warm - page cache not purged; 'First run' may be cold or warm";
    double totalSec = 0;
};

std::optional<Options> parseArgs(int argc, char* argv[]) {
    Options o;
    for (int i = 1; i < argc; i++) {
        const std::string_view a = argv[i];
        const bool hasValue = i + 1 < argc;
        if (a == "--results" && hasValue)
            o.results = argv[++i];
        else if (a == "--out" && hasValue)
            o.out = argv[++i];
        else if (a == "--sha" && hasValue)
            o.sha = argv[++i];
        else if (a == "--commit-date" && hasValue)
            o.commitDate = argv[++i];
        else if (a == "--cache" && hasValue)
            o.cache = argv[++i];
        else if (a == "--total-sec" && hasValue)
            o.totalSec = std::stod(argv[++i]);
        else
            return std::nullopt;
    }
    if (o.results.empty() || o.out.empty()) return std::nullopt;
    return o;
}

}  // namespace

int main(int argc, char* argv[]) {
    const std::optional<Options> opts = parseArgs(argc, argv);
    if (!opts) {
        std::cerr << "Usage: PerfReport --results <dir> --out <report.html> [--sha SHA] [--commit-date DATE] [--total-sec S] [--cache TEXT]\n";
        return 2;
    }

    std::vector<FileResult> results;
    json machine;
    std::string timestamp;
    for (const auto& entry : fs::directory_iterator(opts->results)) {
        if (entry.path().extension() != ".json") continue;
        try {
            std::ifstream in(entry.path());
            const json j = json::parse(in);
            results.push_back(parseResult(j));
            if (machine.is_null() && j.contains("machine")) machine = j["machine"];
            timestamp = std::max(timestamp, j.value("timestamp", std::string()));
        } catch (const std::exception& e) {
            std::cerr << "PerfReport: skipping " << entry.path().string() << ": " << e.what() << '\n';
        }
    }
    if (results.empty()) {
        std::cerr << "PerfReport: no results in " << opts->results.string() << '\n';
        return 1;
    }
    std::ranges::sort(results, {}, &FileResult::bytes);

    std::vector<FileResult> small, large, failed;
    std::vector<Point> timePoints, memPoints;
    const FileResult* fastest = nullptr;
    const FileResult* slowest = nullptr;
    for (const FileResult& r : results) {
        (r.bytes >= LARGE_FILE_BYTES ? large : small).push_back(r);
        if (!r.ok()) {
            failed.push_back(r);
            continue;
        }
        const double med = median(r.warm());
        if (!fastest || med < median(fastest->warm())) fastest = &r;
        if (!slowest || med > median(slowest->warm())) slowest = &r;
        const bool isLarge = r.bytes >= LARGE_FILE_BYTES;
        const std::string sz = formatBytes(static_cast<double>(r.bytes));
        timePoints.push_back({static_cast<double>(r.bytes), med, r.name, formatMs(med) + " median - " + r.name + " (" + sz + ")", isLarge});
        memPoints.push_back({static_cast<double>(r.bytes), static_cast<double>(r.footprintDelta()), r.name,
                             formatMemory(r.footprintDelta()) + " footprint delta - " + r.name + " (" + sz + ")", isLarge});
    }

    const bool badBuild = machine.value("asan", false) || !machine.value("optimized", true);
    std::ostringstream html;
    html << "<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
         << "<title>Load Performance Report</title><style>" << CSS << "</style></head><body><main>"
         << "<h1>Load performance</h1><p class=\"sub\">DataFrameLoader time and process memory per file &middot; " << escape(timestamp) << "</p>";

    constexpr std::string_view DIRTY = "-dirty";
    const bool dirty = opts->sha.ends_with(DIRTY);
    const std::string hash = dirty ? opts->sha.substr(0, opts->sha.size() - DIRTY.size()) : opts->sha;
    html << "<p class=\"commit\">Commit <code>" << escape(hash) << "</code>";
    if (!opts->commitDate.empty()) html << " &middot; committed " << escape(opts->commitDate);
    if (dirty) html << " &middot; <span class=\"warn\">plus uncommitted changes</span>";
    html << "</p>";
    if (badBuild) html << "<p class=\"warn\">This build has AddressSanitizer or no optimization - timings and memory are not representative.</p>";

    html << "<dl class=\"meta\">";
    auto meta = [&](const std::string& k, const std::string& v) { html << "<div><dt>" << escape(k) << "</dt><dd>" << escape(v) << "</dd></div>"; };
    meta("Build type", machine.value("buildType", std::string("?")) + (machine.value("asan", false) ? " + ASan" : ""));
    meta("Compiler", machine.value("compiler", std::string("?")));
    meta("OS", machine.value("os", std::string("?")));
    meta("CPU", machine.value("cpu", std::string("?")));
    meta("RAM", formatBytes(static_cast<double>(machine.value("ramBytes", 0ULL))));
    meta("Page cache", opts->cache);
    html << "</dl>";

    html << "<div class=\"tiles\">"
         << "<div class=\"tile\"><b>" << results.size() << "</b><span>files benchmarked</span></div>"
         << "<div class=\"tile\"><b>" << (opts->totalSec > 0 ? fixed(opts->totalSec, 0) + " s" : "-") << "</b><span>total run time</span></div>";
    if (fastest) html << "<div class=\"tile\"><b>" << formatMs(median(fastest->warm())) << "</b><span>fastest: " << escape(fastest->name) << "</span></div>";
    if (slowest) html << "<div class=\"tile\"><b>" << formatMs(median(slowest->warm())) << "</b><span>slowest: " << escape(slowest->name) << "</span></div>";
    html << "<div class=\"tile\"><b" << (failed.empty() ? "" : " class=\"warn\"") << ">" << failed.size() << "</b><span>failed loads";
    for (size_t i = 0; i < failed.size(); i++) html << (i == 0 ? ": " : ", ") << escape(failed[i].name);
    html << "</span></div></div>";

    html << "<p class=\"note\">Times run from <code>DataFrameLoader::spawn()</code> until the load thread finishes and its completion slot has run. "
            "<em>First run</em> is the first iteration in a fresh process; Median/Min/p95 cover the remaining (warm-cache) iterations. "
            "Memory is sampled after the first load, the only one on a fresh heap. <em>Footprint</em> (phys_footprint on macOS) is memory the app owns; "
            "<em>RSS</em> also counts touched pages of the memory-mapped CSV, which the OS can drop at any time, so a large RSS is not a leak. "
            "Map + index, Converters and First row come from a separate direct <code>MemoryMap</code> pass. Sizes are decimal (1 GB = 10<sup>9</sup> bytes).</p>";

    html << "<div class=\"charts\">" << logLogChart("Load time vs file size", "Median load time (log)", timePoints, msTick)
         << logLogChart("Memory vs file size", "Footprint delta after load (log)", memPoints, memTick) << "</div>";

    html << tableSection("Small files (< 1 GB)", small) << tableSection("Large files (≥ 1 GB)", large);
    html << "</main></body></html>\n";

    if (opts->out.has_parent_path()) fs::create_directories(opts->out.parent_path());
    std::ofstream out(opts->out);
    out << html.str();
    if (!out) {
        std::cerr << "PerfReport: cannot write " << opts->out.string() << '\n';
        return 1;
    }
    std::cout << "PerfReport: wrote " << opts->out.string() << '\n';

    return 0;
}

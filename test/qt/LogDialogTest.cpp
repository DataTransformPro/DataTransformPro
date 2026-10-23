#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <string>

#include "qt/LogDialog.h"

using namespace dtp;

namespace {
// writes content to a fresh file in the system temp dir and returns its path
std::filesystem::path writeLog(const std::string& name, const std::string& content) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / name;
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file << content;
    return path;
}
}  // namespace

TEST_CASE("parseLogFile splits spdlog lines into fields", "[LogDialog]") {
    const auto path = writeLog("dtp_log_spdlog.log",
                               "[2026-09-13 12:00:40.868] [PluginLibrary] [info] loaded 3 plugins\n"
                               "[2026-09-13 12:00:41.001] [MemoryMap] [error] Failed: [bad] value\n");
    const auto entries = parseLogFile(path, 1000);

    REQUIRE(entries.size() == 2);
    REQUIRE(entries[0].date == "2026-09-13 12:00:40.868");
    REQUIRE(entries[0].module == "PluginLibrary");
    REQUIRE(entries[0].severity == "info");
    REQUIRE(entries[0].message == "loaded 3 plugins");
    REQUIRE(entries[1].module == "MemoryMap");
    REQUIRE(entries[1].severity == "error");
    REQUIRE(entries[1].message == "Failed: [bad] value");
}

TEST_CASE("parseLogFile skips lines not in the spdlog pattern", "[LogDialog]") {
    const auto path = writeLog("dtp_log_skip.log",
                               "stray line\n"
                               "meDataThread] [error] interleaved write\n"
                               "[2026-09-13 12:00:40.868] [Directory] missing severity\n"
                               "[2026-09-13 12:00:40.868 unterminated\n"
                               "\n"
                               "[2026-09-13 12:00:41.000] [Workspace] [warning] kept\n"
                               "#0 0x0000000100001234 in foo()\n");
    const auto entries = parseLogFile(path, 1000);

    REQUIRE(entries.size() == 1);
    REQUIRE(entries[0].module == "Workspace");
    REQUIRE(entries[0].message == "kept");
}

TEST_CASE("parseLogFile joins a crash report and its stack trace", "[LogDialog]") {
    const auto path = writeLog("dtp_log_crash.log",
                               "[2026-10-01 10:00:00.001] [FatalError] [critical] Uncaught exception\n"
                               "[2026-10-02 11:00:00] signal SIGSEGV\n"
                               "Stack trace (most recent call first):\n"
                               "#0 0x0000000100001234 in foo() at a.cpp:12\n"
                               "\n"
                               "#1 0x0000000100005678 in main\n"
                               "[2026-10-03 12:00:00] signal SIGABRT\n"
                               "(no stack trace: this platform's cpptrace build has no signal-safe unwinder)\n"
                               "[2026-10-04 09:00:00.500] [FatalError] [critical] second\n"
                               "trailing junk\n");
    const auto entries = parseLogFile(path, 1000);

    REQUIRE(entries.size() == 4);
    REQUIRE(entries[0].severity == "critical");
    REQUIRE(entries[0].module == "FatalError");

    REQUIRE(entries[1].date == "2026-10-02 11:00:00");
    REQUIRE(entries[1].severity == "crash");
    REQUIRE(entries[1].module == "CrashReporter");
    REQUIRE(entries[1].message ==
            "signal SIGSEGV\n"
            "Stack trace (most recent call first):\n"
            "#0 0x0000000100001234 in foo() at a.cpp:12\n"
            "#1 0x0000000100005678 in main");

    REQUIRE(entries[2].message ==
            "signal SIGABRT\n"
            "(no stack trace: this platform's cpptrace build has no signal-safe unwinder)");

    // a line after a normal entry is not appended to it
    REQUIRE(entries[3].message == "second");
}

TEST_CASE("parseLogFile reads only the last maxLines lines", "[LogDialog]") {
    std::string content;
    for (int i = 0; i < 10; i++) {
        content += "[2026-09-13 12:00:0" + std::to_string(i) + ".000] [Test] [info] line " + std::to_string(i) + "\n";
    }
    const auto path = writeLog("dtp_log_tail.log", content);

    const auto entries = parseLogFile(path, 3);
    REQUIRE(entries.size() == 3);
    REQUIRE(entries[0].message == "line 7");
    REQUIRE(entries[2].message == "line 9");

    REQUIRE(parseLogFile(path, 1000).size() == 10);
}

TEST_CASE("parseLogFile tail cut inside a crash trace skips it", "[LogDialog]") {
    const auto path = writeLog("dtp_log_cut.log",
                               "[2026-10-02 11:00:00] signal SIGSEGV\n"
                               "#0 0x0000000100001234 in foo()\n"
                               "#1 0x0000000100005678 in main\n"
                               "[2026-10-03 12:00:00.000] [FatalError] [critical] after\n");
    const auto entries = parseLogFile(path, 2);

    REQUIRE(entries.size() == 1);
    REQUIRE(entries[0].message == "after");
}

TEST_CASE("parseLogFile handles missing, empty, no-newline files", "[LogDialog]") {
    REQUIRE(parseLogFile(std::filesystem::temp_directory_path() / "dtp_log_does_not_exist.log", 1000).empty());
    REQUIRE(parseLogFile(writeLog("dtp_log_empty.log", ""), 1000).empty());

    const auto entries = parseLogFile(writeLog("dtp_log_no_newline.log", "[2026-09-13 12:00:40.868] [Test] [info] last"), 1);
    REQUIRE(entries.size() == 1);
    REQUIRE(entries[0].message == "last");
}

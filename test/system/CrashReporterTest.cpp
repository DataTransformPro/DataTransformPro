#include <catch2/catch_test_macros.hpp>
#include "system/CrashReporter.h"

using namespace dtp;

TEST_CASE("CrashReporter - lastCrashEntry keeps only the most recent entry", "[CrashReporter]") {
    const QString log = "[2026-10-01 10:00:00] signal SIGSEGV (Segmentation fault)\nframe a\n"
                        "[2026-10-02 11:00:00] signal SIGABRT (Abort)\nframe b\n";
    REQUIRE(lastCrashEntry(log) == "[2026-10-02 11:00:00] signal SIGABRT (Abort)\nframe b\n");
}

TEST_CASE("CrashReporter - lastCrashEntry without a header returns the whole log", "[CrashReporter]") {
    const QString log = "no crash header here\n";
    REQUIRE(lastCrashEntry(log) == log);
    REQUIRE(lastCrashEntry(QString()).isEmpty());
}

TEST_CASE("CrashReporter - computerFingerprint is stable", "[CrashReporter]") {
    REQUIRE(computerFingerprint() == computerFingerprint());
}

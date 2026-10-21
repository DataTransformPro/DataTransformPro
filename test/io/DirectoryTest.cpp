#include <cstdlib>
#include <iostream>
#include <catch2/catch_test_macros.hpp>
#include "io/Directory.h"
#ifndef DTP_WINDOWS
#include <pwd.h>
#include <unistd.h>
#endif

using namespace dtp;

namespace {
const std::vector<std::string>& expectedCnv60HeadRows() {
    static const std::vector<std::string> rows = {
        "\"gene\",\"Locus.ID\",\"Cytoband\",\"Col_4\",\"Col_5\",\"Col_6\",\"Col_7\",\"Col_8\",\"Col_9\",\"Col_10\",\"Col_11\",\"Col_"
        "12\",\"Col_13\",\"Col_14\",\"Col_15\",\"Col_16\",\"Col_17\",\"Col_18\",\"Col_19\",\"Col_20\",\"Col_21\",\"Col_22\",\"Col_23\","
        "\"Col_24\",\"Col_25\",\"Col_26\",\"Col_27\",\"Col_28\",\"Col_29\",\"Col_30\",\"Col_31\",\"Col_32\",\"Col_33\",\"Col_34\","
        "\"Col_35\",\"Col_36\",\"Col_37\",\"Col_38\",\"Col_39\",\"Col_40\",\"Col_41\",\"Col_42\",\"Col_43\",\"Col_44\",\"Col_45\","
        "\"Col_46\",\"Col_47\",\"Col_48\",\"Col_49\",\"Col_50\",\"Col_51\",\"Col_52\",\"Col_53\",\"Col_54\",\"Col_55\",\"Col_56\","
        "\"Col_57\",\"Col_58\",\"Col_59\",\"Col_60\"",
        "\"RPL22\",6146,\"1p36.31\",0,-2,0,0,0,0,-1,0,-1,0,2,-1,-1,-1,0,0,-1,-1,-2,-1,0,-1,0,-1,-1,0,-1,0,0,-1,-1,-1,-1,0,0,0,-1,0,0,-"
        "1,-1,0,-1,1,0,0,0,0,0,0,0,0,-1,0,-1,0,-1",
        "\"MTOR\",2475,\"1p36.22\",0,-2,0,-1,0,0,-1,0,0,0,2,-1,-1,-1,0,0,-1,-1,-2,-1,0,-1,0,-1,-1,0,-1,0,0,-1,-1,-1,-1,0,0,0,0,0,0,-1,-"
        "1,0,-1,1,0,0,0,0,0,0,0,0,-1,0,-1,0,-1",
        "\"EPHA2\",1969,\"1p36.13\",0,0,0,0,0,0,-1,0,0,0,0,-1,-1,0,0,0,-1,-1,0,-1,0,-1,0,-1,-1,0,-1,0,0,-1,-1,-1,-1,0,0,0,0,0,0,-1,-1,"
        "0,-1,1,0,0,0,0,0,0,0,0,-1,0,-1,0,-1"};
    return rows;
}
}  // namespace

TEST_CASE("OSX sampleFile", "[sampleFile]") {
    std::filesystem::path file = std::filesystem::path(REPO_DIR) / "data" / "cnv_60.csv";
    const std::vector<std::string> sample = sampleFile(file, 4);

    const std::vector<std::string>& expected = expectedCnv60HeadRows();
    REQUIRE(sample.size() == 4);
    for (size_t i = 0; i < expected.size(); i++) {
        REQUIRE(sample[i] == expected[i]);
    }
}

TEST_CASE("OSX sampleFile too many rows", "[sampleFile]") {
    std::filesystem::path file = std::filesystem::path(REPO_DIR) / "data" / "cnv_60.csv";
    const std::vector<std::string> sample = sampleFile(file, 2000);

    const std::vector<std::string>& expected = expectedCnv60HeadRows();
    REQUIRE(sample.size() == 21);
    for (size_t i = 0; i < expected.size(); i++) {
        REQUIRE(sample[i] == expected[i]);
    }
}

TEST_CASE("OSX sampleFile small", "[sampleFile]") {
    std::filesystem::path file = std::filesystem::path(REPO_DIR) / "data" / "small.csv";
    const std::vector<std::string> sample = sampleFile(file, 4);

    REQUIRE(sample.size() == 4);
    REQUIRE(sample[0] == "\"name\",\"age\",\"value\"");
    REQUIRE(sample[1] == "\"serge\",58,45.2");
    REQUIRE(sample[2] == "\"kathy\",57,11");
    REQUIRE(sample[3] == "\"paul\",25,431.123");
}

TEST_CASE("OSX sampleFile header only", "[sampleFile]") {
    std::filesystem::path file = std::filesystem::path(REPO_DIR) / "data" / "empty.csv";
    const std::vector<std::string> sample = sampleFile(file, 4);

    REQUIRE(sample.size() == 1);
    REQUIRE(sample[0] == "\"name\",\"age\",\"value\"");
}

TEST_CASE("homeDirectory matches HOME env var when set", "[homeDirectory]") {
#ifdef DTP_WINDOWS
    // Windows has no HOME by convention - homeDirectory() reads USERPROFILE instead
    const char* home = getenv("USERPROFILE");
#else
    const char* home = getenv("HOME");
#endif
    REQUIRE(home != nullptr);

    REQUIRE(homeDirectory() == std::string(home));
}

#ifndef DTP_WINDOWS
TEST_CASE("homeDirectory falls back to passwd entry when HOME unset", "[homeDirectory]") {
    const char* originalHome = getenv("HOME");
    REQUIRE(originalHome != nullptr);
    const std::string savedHome(originalHome);

    unsetenv("HOME");
    const std::string fallback = homeDirectory();
    setenv("HOME", savedHome.c_str(), 1);

    const passwd* pwd = getpwuid(getuid());
    REQUIRE(pwd != nullptr);
    REQUIRE(fallback == std::string(pwd->pw_dir));
}
#endif

TEST_CASE("LOG_FILE is stable and under a log directory", "[Directory]") {
    const std::string& path1 = LOG_FILE();
    const std::string& path2 = LOG_FILE();

    REQUIRE(&path1 == &path2);
    REQUIRE(std::filesystem::path(path1).filename() == "application.log");
    REQUIRE(std::filesystem::path(path1).parent_path().filename() == "log");
}

TEST_CASE("FATAL_ERROR_LOG_FILE is stable and under a log directory", "[Directory]") {
    const std::string& path1 = FATAL_ERROR_LOG_FILE();
    const std::string& path2 = FATAL_ERROR_LOG_FILE();

    REQUIRE(&path1 == &path2);
    REQUIRE(std::filesystem::path(path1).filename() == "fatal_error.log");
    REQUIRE(std::filesystem::path(path1).parent_path().filename() == "log");
}

TEST_CASE("CRASH_RAW_DUMP_FILE appends .raw to FATAL_ERROR_LOG_FILE", "[Directory]") {
    const std::string& path1 = CRASH_RAW_DUMP_FILE();
    const std::string& path2 = CRASH_RAW_DUMP_FILE();

    REQUIRE(&path1 == &path2);
    REQUIRE(path1 == FATAL_ERROR_LOG_FILE() + ".raw");
}

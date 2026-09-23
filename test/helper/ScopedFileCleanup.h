#ifndef SCOPEDFILECLEANUP_H
#define SCOPEDFILECLEANUP_H
#include <filesystem>
#include <system_error>

// removes the file when it goes out of scope, so a failed REQUIRE doesn't leave temp files behind
struct ScopedFileCleanup {
    std::filesystem::path filepath;

    ~ScopedFileCleanup() {
        std::error_code ec;
        std::filesystem::remove(filepath, ec);
    }
};

#endif

#ifndef SCOPEDFILECLEANUP_H
#define SCOPEDFILECLEANUP_H
#include <filesystem>
#include <system_error>
#include <utility>

namespace dtp {

// removes the file when it goes out of scope, so a failed REQUIRE doesn't leave temp files behind.
// non-copyable/non-movable: a copy would remove the file as soon as either object died.
class ScopedFileCleanup {
   public:
    explicit ScopedFileCleanup(std::filesystem::path filepath) : _filepath(std::move(filepath)) {
    }

    ~ScopedFileCleanup() {
        std::error_code ec;
        std::filesystem::remove(_filepath, ec);
    }

    ScopedFileCleanup(const ScopedFileCleanup&) = delete;
    ScopedFileCleanup& operator=(const ScopedFileCleanup&) = delete;
    ScopedFileCleanup(ScopedFileCleanup&&) = delete;
    ScopedFileCleanup& operator=(ScopedFileCleanup&&) = delete;

   private:
    std::filesystem::path _filepath;
};

}  // namespace dtp

#endif

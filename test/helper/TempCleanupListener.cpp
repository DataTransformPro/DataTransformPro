#include <catch2/interfaces/catch_interfaces_config.hpp>
#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>
#include <filesystem>
#include <string>
#include <system_error>

namespace dtp {

namespace {

// removes the files in dir and its sub-directories. Directories are kept, because tests need them
// to exist (e.g. temp/themes)
void removeFiles(const std::filesystem::path& dir) {
    std::error_code ec;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(dir, ec)) {
        if (entry.is_regular_file(ec)) {
            std::filesystem::remove(entry.path(), ec);
        }
    }
}

// removes the files directly in dir whose name starts with prefix. Used for the system temp
// directory, which other programs share, so only files with a test prefix are removed
void removeFilesWithPrefix(const std::filesystem::path& dir, const std::string& prefix) {
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (entry.is_regular_file(ec) && entry.path().filename().string().starts_with(prefix)) {
            std::filesystem::remove(entry.path(), ec);
        }
    }
}

}  // namespace

// after a full, successful UnitTests run, removes the files tests wrote to the 2 temp directories,
// and the log files LogDialogTest wrote to the system temp directory.
// files are kept after a failure, for debugging, and after a filtered run: ctest runs each test case
// in its own process with a filter, and a parallel process can still need its files
class TempCleanupListener : public Catch::EventListenerBase {
   public:
    using Catch::EventListenerBase::EventListenerBase;

    void testRunEnded(const Catch::TestRunStats& stats) override {
        if (stats.aborting || !stats.totals.testCases.allOk()) {
            return;
        }
        if (m_config->hasTestFilters()) {
            return;
        }
        removeFiles(std::filesystem::path(REPO_DIR) / "temp");
        removeFiles(std::filesystem::current_path() / "temp");

        std::error_code ec;
        const std::filesystem::path systemTemp = std::filesystem::temp_directory_path(ec);
        if (!ec) {
            // prefix of every file LogDialogTest writes
            removeFilesWithPrefix(systemTemp, "dtp_log_");
        }
    }
};

CATCH_REGISTER_LISTENER(TempCleanupListener)

}  // namespace dtp

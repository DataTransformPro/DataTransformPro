#include "Directory.h"

#include "spdlog/sinks/basic_file_sink.h"
#include <fstream>
#include <filesystem>
#include <utility>
#ifdef DTP_WINDOWS
#include <windows.h>
#else
#include <pwd.h>
#include <unistd.h>
#endif
#ifdef DTP_OSX
#include <climits>
#include <mach-o/dyld.h>
#endif

namespace dtp {

namespace fs = std::filesystem;

static auto logger = spdlog::basic_logger_mt("Directory", LOG_FILE());

// assumes may have header
std::vector<std::string> sampleFile(const std::filesystem::path& path, size32 linesToRead) {
    std::vector<std::string> lines;
    std::ifstream infile(fs::absolute(path));

    if (!infile.is_open()) {
        logger->error("Failed to open file to sample it: {}", path.string());
        return lines;
    }

    size32 i = 0;
    std::string line;
    // assume first line is a header - we keep it
    while (i < linesToRead && std::getline(infile, line)) {
        if (line.size() > 0) {
            lines.push_back(std::move(line));
            i++;  // only count valid lines
        }
    }
    return lines;
}

#ifdef DTP_WINDOWS
std::string homeDirectory() {
    // Windows has no HOME by convention - USERPROFILE is the standard per-user directory.
    if (const char* userProfile = getenv("USERPROFILE")) return std::string(userProfile);

    // Fall back to HOMEDRIVE+HOMEPATH (set on domain-joined machines even when
    // USERPROFILE is missing).
    const char* homeDrive = getenv("HOMEDRIVE");
    const char* homePath = getenv("HOMEPATH");
    if (homeDrive && homePath) return std::string(homeDrive) + std::string(homePath);

    // Nothing set - use current directory as a last resort
    return std::filesystem::current_path().string();
}
#else
std::string homeDirectory() {
    const char* homeDir = getenv("HOME");
    if (homeDir) return std::string(homeDir);

    if (const passwd* pwd = getpwuid(getuid())) {
        return std::string(pwd->pw_dir);
    }
    // getpwuid returned NULL - use current directory as a last resort
    return std::filesystem::current_path().string();
}
#endif

// <cwd>/log, except in an installed application, whose working directory is not writable: Finder starts
// a macOS .app bundle in "/", and Windows starts the app in its folder under Program Files. Those use the
// standard per-user log folder. The Windows installer adds installed.marker (cmake/MakeMsi.cmake).
static fs::path logDirectory() {
#ifdef DTP_OSX
    char exePath[PATH_MAX];
    uint32_t exePathSize = sizeof(exePath);
    if (_NSGetExecutablePath(exePath, &exePathSize) == 0 && std::string_view(exePath).find(".app/Contents/MacOS/") != std::string_view::npos) {
        return fs::path(homeDirectory()) / "Library" / "Logs" / "DataTransformPro";
    }
#elif defined(DTP_WINDOWS)
    wchar_t exePath[MAX_PATH];
    const DWORD exePathLen = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::error_code ec;
    if (exePathLen > 0 && exePathLen < MAX_PATH && fs::exists(fs::path(exePath).parent_path() / "installed.marker", ec)) {
        return fs::path(homeDirectory()) / "AppData" / "Local" / "DataTransformPro" / "log";
    }
#endif
    return fs::current_path() / "log";
}

const std::string& LOG_FILE() {
    static const std::string path = (logDirectory() / "application.log").string();
    return path;
}

const std::string& FATAL_ERROR_LOG_FILE() {
    static const std::string path = (logDirectory() / "fatal_error.log").string();
    return path;
}

const std::string& CRASH_RAW_DUMP_FILE() {
    static const std::string path = FATAL_ERROR_LOG_FILE() + ".raw";
    return path;
}

}  // namespace dtp

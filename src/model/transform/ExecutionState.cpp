#include "ExecutionState.h"

namespace dtp {

ExecutionState::ExecutionState(const std::filesystem::path& transformRuntimeDir) {
    _runtimeFileDirectory = transformRuntimeDir;
    _singleRuntimeDirectory = transformRuntimeDir;
}

std::filesystem::path ExecutionState::runtimeFileDirectory() const {
    return _runtimeFileDirectory;
}

std::filesystem::path ExecutionState::runtimeInstanceDirectory() const {
    return _singleRuntimeDirectory;
}

std::filesystem::path ExecutionState::createSingleRuntimeDirectory(const Id& runtimeId) {
    _singleRuntimeDirectory = _runtimeFileDirectory / runtimeId;
    return _singleRuntimeDirectory;
}

}  // namespace dtp
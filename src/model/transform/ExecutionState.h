#ifndef DTP_EXECUTIONSTATE_H
#define DTP_EXECUTIONSTATE_H
#include "core/Id.h"

#include <filesystem>
#include <memory>

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

static auto logger = spdlog::basic_logger_mt("ExecutionState", dtp::LOG_FILE());
namespace dtp {

// A transform runtime config and parameters. can be shared amongst many transforms
class ExecutionState {
    std::filesystem::path _runtimeFileDirectory; //MMs created here - one for each transform
    std::filesystem::path _singleRuntimeDirectory;
   public:
    ExecutionState(const std::filesystem::path& transformRuntimeDir);

    std::filesystem::path runtimeFileDirectory() const;

    std::filesystem::path runtimeInstanceDirectory() const;

    std::filesystem::path  createSingleRuntimeDirectory(const Id& runtimeId);

    ~ExecutionState() = default;

    ExecutionState(const ExecutionState&) = delete;

    ExecutionState(ExecutionState&&) = delete;

    ExecutionState& operator=(const ExecutionState&) = delete;

    ExecutionState& operator=(ExecutionState&&) = delete;
};


using ExecutionStatePtr = std::shared_ptr<ExecutionState>;

}  // namespace dtp

#endif

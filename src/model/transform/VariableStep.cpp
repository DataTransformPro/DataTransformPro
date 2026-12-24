#include "VariableStep.h"

#include <utility>

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

static auto logger = spdlog::basic_logger_mt("VariableStep", dtp::LOG_FILE());

namespace dtp {

VariableStep::VariableStep(const std::string& name, PipelinePtr pipeline) : TransformStep(name, std::move(pipeline)) {
}

bool VariableStep::addVariable(FieldSpecPtr var) const {
    return _pipeline->addVariable(std::move(var));
}

TransformResultPtr VariableStep::execute(const ExecutionStatePtr& config, std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) {
    if (_allVariablesCreated) return nullptr;  // does nothing per row.
    createVariables(config);
    return nullptr;
}

void VariableStep::createVariables(const ExecutionStatePtr& config) {
    try {
        logger->info("Creating variables once for step {}", name());
        _pipeline->createRuntime(config);
        _allVariablesCreated = true;
    }
    catch (std::exception& e) {
        logger->error("Error creating variables for step {}: {}", name(), e.what());
        _allVariablesCreated = true; //avoid failing for each row processed
    }
}
}  // namespace dtp

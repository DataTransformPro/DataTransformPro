#include "Transform.h"

#include "TransformException.h"

#include <array>
#include <fstream>

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("Transform", LOG_FILE());

namespace {

constexpr char* RUNTIME_DIR = "runtime";
constexpr char* TRANSFORM_RUNTIME_DIR = "transform";

// Writes one CSV field (RFC 4180). A field already wrapped in quotes (a raw input cell keeps its
// quotes) is written as-is, so the output keeps the input's quoting. Otherwise a field containing a
// comma, quote or line break is wrapped in quotes, and each quote inside it is doubled.
void writeCsvField(std::ostream& out, std::string_view field) {
    const bool alreadyQuoted = field.size() >= 2 && field.front() == '"' && field.back() == '"';
    if (alreadyQuoted || field.find_first_of(",\"\r\n") == std::string_view::npos) {
        out << field;
        return;
    }
    out << '"';
    for (const char c : field) {
        if (c == '"') {
            out << '"';
        }
        out << c;
    }
    out << '"';
}
}  // namespace

Transform::Transform(const std::string& name, const UserPreferenceListPtr& userPreferenceList)
    : _id(generateId("tr")), _name(name), _pipeline(std::make_shared<Pipeline>(userPreferenceList)) {
    std::filesystem::path transformRuntimeDir = std::filesystem::path(dtp::homeDirectory()) / RUNTIME_DIR / TRANSFORM_RUNTIME_DIR;
    create_directories(transformRuntimeDir);

    _config = std::make_shared<ExecutionState>(transformRuntimeDir);
}

TransformStepPtr Transform::step(size32 index) {
    if (index >= _steps.size()) {
        throw std::runtime_error("Transform step index out of bounds");
    }
    return _steps.at(index);
}

const Id& Transform::id() const {
    return _id;
}

const std::string& Transform::name() const {
    return _name;
}

const StartStep& Transform::start() const {
    return _start;
}

const PipelinePtr& Transform::pipeline() const {
    return _pipeline;
}

void Transform::setName(const std::string& name) {
    _name = name;
}

const std::string& Transform::description() const {
    return _description;
}

void Transform::setDescription(const std::string& description) {
    _description = description;
}

void Transform::addStep(TransformStepPtr step) {
    if (!step) {
        return;
    }
    _steps.push_back(std::move(step));
}

void Transform::removeStep(const Id& step) {
    std::erase_if(_steps, [&step](const TransformStepPtr& s) { return s->id() == step; });
}

size32 Transform::size() const {
    return _steps.size();
}

/**
 *
 * @return Collect all output dataframes in all steps and write them to CSV
 */
TransformResultPtr Transform::execute() const {

    Id runtimeId = dtp::generateUuid();

    std::filesystem::path runtimeDir = _config->createSingleRuntimeDirectory(runtimeId);

    logger->info("Generated single instance runtime directory: {}", runtimeDir);

    // for each output Dataframe
    /*
    TransformResultPtr result = std::make_shared<TransformResult>();

    std::ofstream transformed(_outputFrame.string(), std::ios::out);

    try {
        const size64 rows = _inputFrame->rowCount();

        std::vector<std::string_view> row;
        // a step reads views into one buffer while writing the other, so it never overwrites its own input
        std::array<std::vector<std::string>, 2> outputRows;

        // process 1 row at a time through the steps, stopping at the first failed step.
        // each step's output is the next step's input
        for (size64 i = 0; i < rows; i++) {
            _inputFrame->row(i, row);
            for (size32 s = 0; s < _steps.size(); s++) {
                std::vector<std::string>& outputRow = outputRows[s % 2];
                TransformResultPtr stepResult = _steps[s]->execute(row, outputRow);
                // a step returns nullptr on success
                if (stepResult) {
                    stepResult->transformId = _id;
                    stepResult->transformName = _name;
                    stepResult->row = i + 1;
                    return stepResult;
                }
                // safe to overwrite: the step has finished reading row
                row.assign(outputRow.begin(), outputRow.end());
            }

            // save the last step's output row to file; row holds views into it
            for (size32 f = 0; f < row.size(); f++) {
                if (f > 0) {
                    transformed << ',';
                }
                writeCsvField(transformed, row[f]);
            }
            transformed << '\n';
            row.clear();
        }
        result->success = true;
    } catch (TransformException& e) {
        result->success = false;
        result->message = e.error();
    } catch (std::exception& e) {
        result->success = false;
        result->message = e.what();
    } catch (...) {
        result->success = false;
    }
    transformed.close();
    return result;
    */
    return nullptr;
}
}  // namespace dtp

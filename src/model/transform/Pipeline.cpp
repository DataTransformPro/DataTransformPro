#include "Pipeline.h"

#include "io/Directory.h"
#include "model/LoadException.h"
#include "model/dataframe/CsvWriter.h"

#include <filesystem>
#include <ranges>
#include <stdexcept>
#include <string>
#include <utility>

namespace dtp {

namespace {
bool matchesType(const VariableValue& value, ColumnType type) {
    // any variable can have no value
    if (std::holds_alternative<std::monostate>(value)) return true;
    switch (type) {
        case booleanColumn:
            return std::holds_alternative<bool>(value);
        case integerColumn:
            return std::holds_alternative<int64>(value);
        case realColumn:
            return std::holds_alternative<double>(value);
        case numericColumn:
            return std::holds_alternative<int64>(value) || std::holds_alternative<double>(value);
        case categoryColumn:
        case characterColumn:
        case dateColumn:
            return std::holds_alternative<std::string>(value);
        case unknownColumn:
        case mixedColumn:
            return true;
        case NAColumn:
            return false;
    }
    return false;
}

// creates a CSV file which has only a header, with the names of the spec's fields
void writeHeader(const std::filesystem::path& path, const DataFrameSpec& spec) {
    // never truncate an existing file: a loaded DataFrame could have it memory mapped
    if (std::filesystem::exists(path)) throw LoadException("Runtime file already exists: " + path.string());

    CsvWriter writer(path);
    writer.writeRow(spec.fieldNames());
    writer.close();
}
}  // namespace

Pipeline::Pipeline(const UserPreferenceListPtr& userPreferenceList) : _userPreferenceList(userPreferenceList) {
}

const UserPreferenceListPtr& Pipeline::userPreferenceList() const {
    return _userPreferenceList;
}

/**
 * adding a variable with the same id again replaces it, and clears its value
 *
 * @param var its name must be unique among the variables
 * @return false if var is null, or a different variable with that name exists
 */
bool Pipeline::addVariable(FieldSpecPtr var) {
    if (!var) return false;
    const Id specId = var->id();
    const FieldSpecPtr sameName = variableByName(var->name());
    if (sameName && sameName->id() != specId) return false;
    _variables.insert_or_assign(specId, Variable{std::move(var), {}});
    return true;
}

/**
 * adding a dataframe with the same id again replaces it, and clears its value
 *
 * @param df its name must be unique among the dataframes
 * @return false if df is null, or a different dataframe with that name exists
 */
bool Pipeline::addDataframe(DataFrameSpecPtr df) {
    if (!df) return false;
    const Id specId = df->id();
    const DataFrameSpecPtr sameName = dataframeByName(df->name());
    if (sameName && sameName->id() != specId) return false;
    _dataframeVariables.insert_or_assign(specId, DataFrameVariable{std::move(df), nullptr});
    return true;
}

const std::unordered_map<Id, Variable>& Pipeline::variables() const {
    return _variables;
}

const std::unordered_map<Id, DataFrameVariable>& Pipeline::dataframes() const {
    return _dataframeVariables;
}

FieldSpecPtr Pipeline::variable(const Id& specId) const {
    const auto it = _variables.find(specId);
    return it == _variables.end() ? nullptr : it->second.spec;
}

FieldSpecPtr Pipeline::variableByName(const std::string& name) const {
    for (const auto& var : _variables | std::views::values) {
        if (var.spec->name() == name) return var.spec;
    }
    return nullptr;
}

DataFrameSpecPtr Pipeline::dataframe(const Id& specId) const {
    const auto it = _dataframeVariables.find(specId);
    return it == _dataframeVariables.end() ? nullptr : it->second.spec;
}

DataFrameSpecPtr Pipeline::dataframeByName(const std::string& name) const {
    for (const auto& df : _dataframeVariables | std::views::values) {
        if (df.spec->name() == name) return df.spec;
    }
    return nullptr;
}

/**
 * an integer given to a real variable is stored as double
 *
 * @param value std::monostate clears the value
 * @return false if specId is unknown, or value does not match the variable's type
 */
bool Pipeline::setValue(const Id& specId, VariableValue value) {
    const auto it = _variables.find(specId);
    if (it == _variables.end()) return false;
    const ColumnType type = it->second.spec->type();
    if (const int64* integer = std::get_if<int64>(&value); integer && type == realColumn) {
        value = static_cast<double>(*integer);
    }
    if (!matchesType(value, type)) return false;
    it->second.value = std::move(value);
    return true;
}

const VariableValue* Pipeline::value(const Id& specId) const {
    const auto it = _variables.find(specId);
    return it == _variables.end() ? nullptr : &it->second.value;
}

/**
 * column types are not compared: the types of a loaded file can be guesses
 *
 * @param specId id of the dataframe's spec
 * @param value null clears the value
 * @return false if specId is unknown, or value is not loaded or does not have the spec's fields, in order
 */
bool Pipeline::setDataframeValue(const Id& specId, DataFramePtr value) {
    const auto it = _dataframeVariables.find(specId);
    if (it == _dataframeVariables.end()) return false;
    if (value && (!value->isLoaded() || value->columnNames() != it->second.spec->fieldNames())) return false;
    it->second.value = std::move(value);
    return true;
}

DataFramePtr Pipeline::dataframeValue(const Id& specId) const {
    const auto it = _dataframeVariables.find(specId);
    return it == _dataframeVariables.end() ? nullptr : it->second.value;
}

void Pipeline::removeVariable(const Id& specId) {
    _variables.erase(specId);
}

void Pipeline::removeDataframe(const Id& specId) {
    _dataframeVariables.erase(specId);
}

void Pipeline::deleteVariables() {
    _variables.clear();
}

void Pipeline::deleteDataframes() {
    _dataframeVariables.clear();
}

void Pipeline::clear() {
    deleteVariables();
    deleteDataframes();
}

/**
 * reset values only. Usually done before a new execution
 */
void Pipeline::resetVariables() {
    for (auto& var : _variables | std::views::values) {
        var.value = std::monostate{};
    }
}

/**
 * reset dataframe values only. Usually done before a new execution.
 * On UI thread only
 */
void Pipeline::resetDataframes() {
    for (auto& df : _dataframeVariables | std::views::values) {
        df.value = nullptr;  // just delete it
    }
}

/**
 * writes an empty CSV (header only) for each dataframe to the runtime instance directory. The dataframe's value
 * is then a DataFrame for that file, which is not loaded: write the rows with a CsvWriter, then call loadRuntime().
 * Variables need nothing: they are complete in the design phase
 *
 * @throws std::invalid_argument if there are dataframes and config is null
 * @throws LoadException if a file already exists
 * @throws AppException if a file cannot be written
 * @throws std::filesystem::filesystem_error if the directory cannot be created
 */
void Pipeline::createRuntime(const ExecutionStatePtr& config) {
    if (_dataframeVariables.empty()) return;
    if (!config) throw std::invalid_argument("createRuntime requires an ExecutionState");

    const std::filesystem::path directory = config->runtimeInstanceDirectory();
    std::filesystem::create_directories(directory);

    for (auto& dfv : _dataframeVariables | std::views::values) {
        // append the extension: replace_extension() would cut a name such as "sales.2026"
        const std::filesystem::path runtimePath = directory / (dfv.spec->name() + "." + std::string(CSV_EXTENSION));
        writeHeader(runtimePath, *dfv.spec);

        const DataFramePtr df = std::make_shared<DataFrame>(runtimePath, _userPreferenceList);
        df->setMetadata(makeDataFrameMetadata(*dfv.spec));
        // Windows: do not load here. A loaded, empty DataFrame still has the file open and mapped while the writer
        // adds rows. This can cause problems on Windows. It is safer to load the DataFrame only once, after all
        // rows are written: see loadRuntime()
        dfv.value = df;
    }
}

/**
 * loads each dataframe value which is not loaded yet. Call once, after all rows are written and each CsvWriter is closed
 *
 * @throws LoadException if a file cannot be loaded
 */
void Pipeline::loadRuntime() {
    for (const auto& dfv : _dataframeVariables | std::views::values) {
        if (!dfv.value || dfv.value->isLoaded()) continue;
        dfv.value->load();
        dfv.value->metadata()->markReady();
    }
}
}  // namespace dtp

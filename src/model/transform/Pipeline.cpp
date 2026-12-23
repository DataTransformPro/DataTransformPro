#include "Pipeline.h"

#include <ranges>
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
}  // namespace

Pipeline::Pipeline(const UserPreferenceListPtr& userPreferenceList) : _userPreferenceList(userPreferenceList) {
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
 *
 */
void Pipeline::createRuntime(const ExecutionStatePtr& config) {
    // variables - nothing to do. ALl done in design phase
    // for (auto& var : _variables | std::views::values) {
    // }

    // data frames
    for (auto& dfv : _dataframeVariables | std::views::values) {
        DataFrameSpecPtr spec = dfv.spec;
        DataFramePtr df = std::make_shared<DataFrame>(spec->name(), _userPreferenceList);
        std::filesystem::path runtimePath = config->runtimeInstanceDirectory() / spec->name();
        runtimePath.replace_extension(CSV_EXTENSION);
        // DF --> path/<df_name.ext>
        df->load(runtimePath);
        dfv.value  = df;
    }
}
}  // namespace dtp

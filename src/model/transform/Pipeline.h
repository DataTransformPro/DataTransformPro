#ifndef DTP_PIPELINE_H
#define DTP_PIPELINE_H
#include "DataFrameSpec.h"
#include "ExecutionState.h"
#include "FieldSpec.h"
#include "core/Global.h"
#include "core/Id.h"
#include "model/dataframe/DataFrame.h"

#include <string>
#include <unordered_map>
#include <variant>

namespace dtp {

// runtime value of a variable. std::monostate = no value yet. Dates and categories are text
using VariableValue = std::variant<std::monostate, bool, int64, double, std::string>;

struct Variable {
    FieldSpecPtr spec;
    VariableValue value;
};

struct DataFrameVariable {
    DataFrameSpecPtr spec;
    DataFramePtr value;  // null = no data yet
};

/**
 * Stores variables and dataframes created for a single transform. So one pipeline for
 * each transform execution, which gets passed to each step in turn.
 *
 * Every execution clears pipeline variables, but keeps same pipeline instance (with design time variables)
 *
 * Equivalent to the scope of variables defined in a single script.
 *
 * Creates dataframe MM files in temp execution directory
 *
 */
class Pipeline {
    std::unordered_map<Id, Variable> _variables;
    std::unordered_map<Id, DataFrameVariable> _dataframeVariables;
    UserPreferenceListPtr _userPreferenceList;
   public:
    Pipeline(const UserPreferenceListPtr& userPreferenceList);

    ~Pipeline() = default;

    // may be null
    const UserPreferenceListPtr& userPreferenceList() const;

    // returns false if var is null, or a different variable has the same name
    bool addVariable(FieldSpecPtr var);

    // returns false if df is null, or a different dataframe has the same name
    bool addDataframe(DataFrameSpecPtr df);

    // keyed by spec id, in no particular order
    const std::unordered_map<Id, Variable>& variables() const;

    // keyed by spec id, in no particular order
    const std::unordered_map<Id, DataFrameVariable>& dataframes() const;

    // lookups return nullptr if there is no match
    FieldSpecPtr variable(const Id& specId) const;

    FieldSpecPtr variableByName(const std::string& name) const;

    DataFrameSpecPtr dataframe(const Id& specId) const;

    DataFrameSpecPtr dataframeByName(const std::string& name) const;

    // creates a header-only CSV and a DataFrame, not loaded, for each dataframe in the runtime instance directory
    void createRuntime(const ExecutionStatePtr& config);

    // loads the DataFrames made by createRuntime(). Call after all rows are written and the writers are closed
    void loadRuntime();

    // returns false, and keeps the current value, if specId is unknown or value does not match the variable's type
    bool setValue(const Id& specId, VariableValue value);

    // nullptr if specId is unknown. Valid until the variable is removed; setValue changes the value it points to
    const VariableValue* value(const Id& specId) const;

    // specId is not the id of value. Returns false, and keeps the current value, if specId is unknown,
    // or value is not loaded or its column names differ from the spec's field names
    bool setDataframeValue(const Id& specId, DataFramePtr value);

    // nullptr if specId is unknown, or the dataframe has no value yet
    DataFramePtr dataframeValue(const Id& specId) const;

    void removeVariable(const Id& specId);

    void removeDataframe(const Id& specId);

    void deleteVariables();

    void deleteDataframes();

    void resetVariables();

    void resetDataframes();

    void clear();

    Pipeline(const Pipeline&) = delete;

    Pipeline(Pipeline&&) = delete;

    Pipeline& operator=(const Pipeline&) = delete;

    Pipeline& operator=(Pipeline&&) = delete;
};

using PipelinePtr = std::shared_ptr<Pipeline>;

}  // namespace dtp

#endif

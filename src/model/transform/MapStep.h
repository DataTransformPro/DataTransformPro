#ifndef DTP_MAPSTEP_H
#define DTP_MAPSTEP_H
#include "InOutStep.h"
#include "model/arithmetic/FormulaExpression.h"

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace dtp {



// constant arguments of a single mapping's function, stored so a transform widget can show them again
struct AppendArgs {  // append and prepend
    std::string value;
};

struct SubstringArgs {  // as makeSubstring: 0-based start, exclusive end
    size32 start = 0;
    size32 end = 0;
};

struct ReplaceArgs {  // as makeReplace
    std::string match;
    std::string replacement;
    bool caseSensitive = true;
    bool replaceAll = true;
};

// std::monostate: the function has no arguments (e.g. lowercase), or there is no function
using FunctionArgs = std::variant<std::monostate, AppendArgs, SubstringArgs, ReplaceArgs>;

// field positions (not Ids) for speed as we will be processing possibly millions of rows
struct SingleTransform {
    size32 inputPos;
    size32 outputPos;
    std::optional<CellFunction> function;
    std::string functionName;  // shown in MapStepDialog. empty if there is no function
    FunctionArgs functionArgs;  // display only: function already has them bound
};

// input values joined in inputPos order, with separator between each 2 values, written to outputPos
struct ConcatTransform {
    std::vector<size32> inputPos;
    size32 outputPos;
    std::string separator;
};

// formula over input fields (FieldToken Ids), evaluated as real numbers by execute() and written to outputPos
struct FormulaTransform {
    FormulaExpression expression;
    size32 outputPos;
};
/**
 * Maps values between input and outputs, with changing field order
 */
class MapStep : public InOutStep {
    std::vector<SingleTransform> _mapping;  // input position -> output position with optional transform
    std::vector<ConcatTransform> _concats;  // several input positions -> one output position
    std::vector<FormulaTransform> _formulas;  // formula over input fields -> one output position

    // throws if dest is out of bounds; false if dest is already mapped
    bool canMapOutput(size32 dest) const;

    // throws if src/dest are out of bounds; false if dest is already mapped (from src or another input)
    bool canMap(size32 src, size32 dest) const;

   public:
    MapStep(const std::string& name, PipelinePtr pipeline, const DataFrameSpec& input, const DataFrameSpec& output);

    ~MapStep() override = default;

    // delete all mappings
    void clear();

    // false if output is already mapped (from input or another input)
    bool map(const Id& input, const Id& output);

    // false if dest is already mapped (from src or another input)
    bool map(size32 src, size32 dest);

    // false if dest is already mapped (from src or another input). functionName and args are for display only:
    // args must be the arguments bound into func
    bool mapTransform(size32 src, CellFunction func, size32 dest, std::string functionName = "", FunctionArgs args = {});

    // false if src is empty or dest is already mapped
    bool mapConcat(std::vector<size32> src, size32 dest, std::string separator = "");

    // throws if dest is out of bounds; false if expression is empty or dest is already mapped
    bool mapFormula(FormulaExpression expression, size32 dest);

    // one entry per formula, in the order they were mapped
    const std::vector<FormulaTransform>& formulaMapping() const;

    // one entry per concat, in the order they were mapped
    const std::vector<ConcatTransform>& concatMapping() const;

    // one entry per input -> output pair, in the order they were mapped
    const std::vector<SingleTransform>& mapping() const;

    // no-op if input is not mapped to output
    void removeMapping(size32 input, size32 output);

    // removes the single, concat and formula mappings to output. no-op if output is not mapped
    void removeOutputMappings(size32 output);

    // true if a single, concat or formula mapping writes to output. throws if output is out of bounds
    bool isOutputMapped(size32 output) const;

    // field removal also removes its mappings
    void removeInputField(const Id& id) override;

    void removeOutputField(const Id& id) override;

    void clearInputFields() override;

    void clearOutputFields() override;

    // output positions of single mappings in the order they were mapped, empty if input is not mapped
    std::vector<size32> mappingsFor(size32 input) const;

    StepType type() const override { return StepType::MAP; }

    TransformResultPtr execute(const ExecutionStatePtr& config, std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) override;

    // prints name, input/output fields and all single, concat and formula mappings to std::cout
    void debugPrint() const;

    MapStep(const MapStep&) = delete;

    MapStep(MapStep&&) = delete;

    MapStep& operator=(const MapStep&) = delete;

    MapStep& operator=(MapStep&&) = delete;

};

using MapStepPtr = std::shared_ptr<MapStep>;
}  // namespace dtp

#endif

#ifndef DTP_MAPSTEP_H
#define DTP_MAPSTEP_H
#include "InOutStep.h"
#include "model/arithmetic/FormulaExpression.h"

#include <optional>
#include <string>
#include <vector>

namespace dtp {



// field positions (not Ids) for speed as we will be processing possibly millions of rows
struct SingleTransform {
    size32 inputPos;
    size32 outputPos;
    std::optional<CellFunction> function;
};

// input values joined in inputPos order, with separator between each 2 values, written to outputPos
struct ConcatTransform {
    std::vector<size32> inputPos;
    size32 outputPos;
    std::string separator;
};

// formula over input fields (FieldToken Ids), written to outputPos. stored only: execute() does not evaluate it yet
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
    MapStep(const std::string& name, const DataFrameSpec& input, const DataFrameSpec& output);

    ~MapStep() override = default;

    // delete all mappings
    void clear();

    // false if output is already mapped (from input or another input)
    bool map(const Id& input, const Id& output);

    // false if dest is already mapped (from src or another input)
    bool map(size32 src, size32 dest);

    // false if dest is already mapped (from src or another input)
    bool mapTransform(size32 src, CellFunction func, size32 dest);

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

    TransformResult execute(std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) override;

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

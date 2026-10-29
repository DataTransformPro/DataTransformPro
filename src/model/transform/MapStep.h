#ifndef DTP_MAPSTEP_H
#define DTP_MAPSTEP_H
#include "InOutStep.h"

#include <unordered_map>
#include <vector>

namespace dtp {

/**
 * Supports one input to many outputs
 *
 */
class MapStep : public InOutStep {
    std::unordered_map<Id, std::vector<Id>> _mapping;  // input -> output

   public:
    MapStep(const std::string& name, const DataFramePtr& input, const DataFramePtr& output);

    ~MapStep() override = default;

    // throws std::out_of_range if input or output is not a field of this step,
    // std::invalid_argument if output is already mapped from another input
    void map(const Id& input, const Id& output);

    const std::unordered_map<Id, std::vector<Id>>& mapping() const;

    // no-op if input is not mapped to output
    void removeMapping(const Id& input, const Id& output);

    // field removal also removes its mappings
    void removeInputField(const Id& id) override;

    void removeOutputField(const Id& id) override;

    void clearInputFields() override;

    void clearOutputFields() override;

    // outputs in the order they were mapped, empty if input is not mapped
    std::vector<Id> mappingsFor(const Id& input) const;

    TransformResult execute(std::vector<std::string_view>& inputRow) override;

    MapStep(const MapStep&) = delete;

    MapStep(MapStep&&) = delete;

    MapStep& operator=(const MapStep&) = delete;

    MapStep& operator=(MapStep&&) = delete;
};

}  // namespace dtp

#endif

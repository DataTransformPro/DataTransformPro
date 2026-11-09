#ifndef DTP_MAPSTEP_H
#define DTP_MAPSTEP_H
#include "InOutStep.h"

#include <unordered_map>
#include <vector>

namespace dtp {

/**
 * Maps values between input and outputs, with changing field order
 */
class MapStep : public InOutStep {
    std::unordered_map<size32, std::vector<size32>> _mapping;  // input position -> output positions

   public:
    MapStep(const std::string& name, const DataFrameSpec& input, const DataFrameSpec& output);

    ~MapStep() override = default;

    void map(const Id& input, const Id& output);

    void map(size32 src, size32 dest);

    const std::unordered_map<size32, std::vector<size32>>& mapping() const;

    // no-op if input is not mapped to output
    void removeMapping(size32 input, size32 output);

    // field removal also removes its mappings
    void removeInputField(const Id& id) override;

    void removeOutputField(const Id& id) override;

    void clearInputFields() override;

    void clearOutputFields() override;

    // output positions in the order they were mapped, empty if input is not mapped
    std::vector<size32> mappingsFor(size32 input) const;

    TransformResult execute(std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) override;

    MapStep(const MapStep&) = delete;

    MapStep(MapStep&&) = delete;

    MapStep& operator=(const MapStep&) = delete;

    MapStep& operator=(MapStep&&) = delete;

};

using MapStepPtr = std::shared_ptr<MapStep>;
}  // namespace dtp

#endif

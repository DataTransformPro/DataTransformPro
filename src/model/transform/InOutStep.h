#ifndef DTP_INOUTSTEP_H
#define DTP_INOUTSTEP_H
#include "DataFrameSpec.h"
#include "FunctionStep.h"
#include "model/dataframe/DataFrame.h"

namespace dtp {

/**
 * interface for all steps which convert an input dataframe to an output dataframe
 */
class InOutStep : public FunctionStep {
protected:
    DataFrameSpec _input;
    DataFrameSpec _output;

   public:
    InOutStep(const std::string& name, const DataFrameSpec& input, const DataFrameSpec& output);

    ~InOutStep() override = default;

    void addInputField(const FieldSpecsPtr& field);

    virtual void addOutputField(const FieldSpecsPtr& field);

    virtual void removeInputField(const Id& id);

    virtual void removeOutputField(const Id& id);

    size32 inputSize() const;

    size32 outputSize() const;

    virtual void clearInputFields();

    virtual void clearOutputFields();

    const FieldSpecsPtr& inputField(size32 index) const;

    const FieldSpecsPtr& outputField(size32 index) const;

    const FieldSpecsPtr& inputField(const std::string& name) const;

    const FieldSpecsPtr& outputField(const std::string& name) const;

    std::vector<FieldSpecsPtr> inputFields(const std::string& name) const;

    std::vector<FieldSpecsPtr> outputFields(const std::string& name) const;

    // returned in order
    const DataFrameSpec& inputFields() const;

    // returned in order
    const DataFrameSpec& outputFields() const;

    InOutStep(const InOutStep&) = delete;

    InOutStep(InOutStep&&) = delete;

    InOutStep& operator=(const InOutStep&) = delete;

    InOutStep& operator=(InOutStep&&) = delete;
};

// spec with a new FieldSpec for each column of frame
DataFrameSpec makeDataFrameSpec(const DataFramePtr& frame);

}  // namespace dtp

#endif

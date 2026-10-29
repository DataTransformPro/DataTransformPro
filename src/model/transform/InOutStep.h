#ifndef DTP_INOUTSTEP_H
#define DTP_INOUTSTEP_H
#include "DataFrameSpec.h"
#include "TransformStep.h"
#include "model/dataframe/DataFrame.h"

namespace dtp {

/**
 * interface for all steps which convert an input dataframe to an output dataframe
 */
class InOutStep : public TransformStep {
protected:
    DataFrameSpec _input;
    DataFrameSpec _output;

   public:
    InOutStep(const std::string& name, const DataFramePtr& input, const DataFramePtr& output);

    ~InOutStep() override = default;

    void addInputField(const FieldSpec& field);

    void addOutputField(const FieldSpec& field);

    virtual void removeInputField(const Id& id);

    virtual void removeOutputField(const Id& id);

    size32 inputSize() const;

    size32 outputSize() const;

    virtual void clearInputFields();

    virtual void clearOutputFields();

    // in order
    const DataFrameSpec& inputFields() const;

    // in order
    const DataFrameSpec& outputFields() const;

    InOutStep(const InOutStep&) = delete;

    InOutStep(InOutStep&&) = delete;

    InOutStep& operator=(const InOutStep&) = delete;

    InOutStep& operator=(InOutStep&&) = delete;

private:
    static void addFields(const DataFramePtr& df, DataFrameSpec& spec);
};

}  // namespace dtp

#endif

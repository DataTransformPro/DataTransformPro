#ifndef DTP_FILEGROUP_H
#define DTP_FILEGROUP_H
#include <string>

#include "core/Id.h"
#include "dataframe/DataFrame.h"
#include <nlohmann/json.hpp>

namespace dtp {

// A named set of dataframes within a workspace, shown as a group node in the workspace tree.
class FileGroup {
    Id _id;
    std::string _name;
    std::vector<DataFramePtr> _frames;

   public:
    explicit FileGroup(const std::string& name);

    FileGroup(const Id& id, const std::string& name);

    ~FileGroup() = default;

    bool addDataFrame(const DataFramePtr& frame);

    void removeFrame(const DataFramePtr& frame);

    void removeFrame(const Id& frameId);

    DataFramePtr getDataFrameByName(const std::string& name) const;

    DataFramePtr getDataFrameById(const Id& id) const;

    const std::vector<DataFramePtr>& dataFrames() const;

    size32 size() const;

    const std::string& name() const;

    void rename(const std::string& name);

    const Id& id() const;

    void save(nlohmann::ordered_json& groups) const;

    static std::shared_ptr<FileGroup> load(const nlohmann::ordered_json& groupData, const std::unordered_map<Id, DataFramePtr>& frameMap);

    FileGroup(const FileGroup&) = delete;

    FileGroup(FileGroup&&) = delete;

    FileGroup& operator=(const FileGroup&) = delete;

    FileGroup& operator=(FileGroup&&) = delete;
};

using FileGroupPtr = std::shared_ptr<FileGroup>;
using FileGroupVector = std::vector<FileGroupPtr>;

}  // namespace dtp

#endif

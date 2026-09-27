#include "FileGroup.h"

#include "LoadException.h"

#include <spdlog/sinks/basic_file_sink.h>

#include <utility>

#include "core/Format.h"
#include "io/Directory.h"

namespace dtp {

constexpr std::string_view GROUP_ID = "id";
constexpr std::string_view GROUP_NAME = "name";
constexpr std::string_view GROUP_FILES = "groupFiles";

static auto logger = spdlog::basic_logger_mt("FileGroup", LOG_FILE());

FileGroup::FileGroup(const std::string& name) : _id(generateId("fg")), _name(name) {
}

FileGroup::FileGroup(const Id& id, const std::string& name) : _id(id), _name(name) {
}

// return true if added successfully
bool FileGroup::addDataFrame(const DataFramePtr& frame) {
    if (frame == nullptr) return false;
    const auto it = std::ranges::find(_frames, frame);
    if (it == _frames.end()) {
        _frames.push_back(frame);
        return true;
    }
    return false;
}

void FileGroup::rename(const std::string& name) {
    _name = name;
}

void FileGroup::removeFrame(const DataFramePtr& frame) {
    if (frame == nullptr) {
        logger->warn("Tried to remove a null dataframe from file group {}", _id);
        return;
    }
    _frames.erase(std::ranges::remove_if(_frames, [&frame](const DataFramePtr& s) { return s->id() == frame->id(); }).begin(), _frames.end());
}

void FileGroup::removeFrame(const Id& frameId) {
    _frames.erase(std::ranges::remove_if(_frames, [&frameId](const DataFramePtr& s) { return s->id() == frameId; }).begin(), _frames.end());
}

DataFramePtr FileGroup::getDataFrameByName(const std::string& name) const {
    for (auto& frame : _frames) {
        if (frame->name() == name) {
            return frame;
        }
    }
    return nullptr;
}

DataFramePtr FileGroup::getDataFrameById(const Id& id) const {
    for (auto& frame : _frames) {
        if (frame->id() == id) {
            return frame;
        }
    }
    return nullptr;
}

// saves the id of each dataframe in the group; load() resolves them against the workspace's dataframes
void FileGroup::save(nlohmann::ordered_json& groups) const {
    nlohmann::ordered_json groupData;
    groupData[GROUP_ID] = _id;
    groupData[GROUP_NAME] = _name;

    auto files = nlohmann::json::array();
    for (auto& frame : _frames) {
        files.emplace_back(frame->id());
    }
    groupData[GROUP_FILES] = files;
    // groupData is moved from, so this must be the final step
    groups.push_back(std::move(groupData));
}

/**
 * Rebuilds a group from its saved json.
 * @param groupData json written by save()
 * @param frameMap the workspace's loaded dataframes by id, used to resolve the saved frame ids
 * @return the group; ids missing from frameMap are skipped
 * @throws LoadException if the json is malformed (a missing or wrongly typed key)
 */
std::shared_ptr<FileGroup> FileGroup::load(const nlohmann::ordered_json& groupData, const std::unordered_map<Id, DataFramePtr>& frameMap) {
    try {
        Id id = groupData.at(GROUP_ID);
        std::string name = groupData.at(GROUP_NAME);
        std::shared_ptr<FileGroup> group = std::make_shared<FileGroup>(id, name);

        const auto& filesArray = groupData.at(GROUP_FILES);

        for (auto& frameIdJson : filesArray) {
            Id frameId = frameIdJson;
            auto it = frameMap.find(frameId);
            if (it != frameMap.end()) {
                group->addDataFrame(it->second);
            } else {
                logger->warn("Frame id {} not found in file group {}: {}", frameId, id, name);
            }
        }
        return group;
    } catch (const std::exception& e) {
        const std::string msg = formatString("Failed to load file group due to error: {}", e.what());
        logger->error(msg);
        throw LoadException(msg);
    }
}

const std::vector<DataFramePtr>& FileGroup::dataFrames() const {
    return _frames;
}

size32 FileGroup::size() const {
    return _frames.size();
}

const std::string& FileGroup::name() const {
    return _name;
}

const Id& FileGroup::id() const {
    return _id;
}

}  // namespace dtp

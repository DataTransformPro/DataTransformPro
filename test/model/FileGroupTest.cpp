#include <nlohmann/json.hpp>
#include <catch2/catch_test_macros.hpp>

#include "../helper/PreferenceHelper.h"
#include "catch2/matchers/catch_matchers.hpp"
#include "model/FileGroup.h"

using namespace dtp;

namespace {
DataFramePtr makeFrame(const std::string& name) {
    return std::make_shared<DataFrame>(name, standardPreferences());
}
}  // namespace

TEST_CASE("add to group", "[FileGroup]") {
    FileGroup grp("serge");
    DataFramePtr df = makeFrame("serge");
    grp.addDataFrame(df);
    REQUIRE(grp.size() == 1);
    grp.removeFrame(df);
    REQUIRE(grp.size() == 0);
}

TEST_CASE("addDataFrame rejects duplicate id", "[FileGroup]") {
    FileGroup grp("serge");
    DataFramePtr df = makeFrame("serge");

    REQUIRE(grp.addDataFrame(df) == true);
    REQUIRE(grp.addDataFrame(df) == false);
    REQUIRE(grp.size() == 1);
}

TEST_CASE("removeFrame by id", "[FileGroup]") {
    FileGroup grp("serge");
    DataFramePtr df = makeFrame("serge");
    grp.addDataFrame(df);

    grp.removeFrame(df->id());
    REQUIRE(grp.size() == 0);
}

TEST_CASE("removeFrame by id ignores unknown id", "[FileGroup]") {
    FileGroup grp("serge");
    DataFramePtr df = makeFrame("serge");
    grp.addDataFrame(df);

    grp.removeFrame(generateId("df"));
    REQUIRE(grp.size() == 1);
}

TEST_CASE("getDataFrameByName finds and misses", "[FileGroup]") {
    FileGroup grp("serge");
    DataFramePtr df = makeFrame("data1");
    grp.addDataFrame(df);

    REQUIRE(grp.getDataFrameByName("data1") == df);
    REQUIRE(grp.getDataFrameByName("missing") == nullptr);
}

TEST_CASE("getDataFrameById finds and misses", "[FileGroup]") {
    FileGroup grp("serge");
    DataFramePtr df = makeFrame("data1");
    grp.addDataFrame(df);

    REQUIRE(grp.getDataFrameById(df->id()) == df);
    REQUIRE(grp.getDataFrameById(generateId("df")) == nullptr);
}

TEST_CASE("dataFrames exposes added frames in order", "[FileGroup]") {
    FileGroup grp("serge");
    DataFramePtr df = makeFrame("data1");
    grp.addDataFrame(df);

    REQUIRE(grp.dataFrames().size() == 1);
    REQUIRE(grp.dataFrames().at(0) == df);
}

TEST_CASE("id are unique", "[FileGroup]") {
    FileGroup grp("serge");
    FileGroup grp2("serge");
    REQUIRE(grp.id() != grp2.id());
}

TEST_CASE("id preserved after rename", "[FileGroup]") {
    FileGroup grp("serge");
    Id id = grp.id();
    grp.rename("henry");
    Id id2 = grp.id();
    REQUIRE(id == id2);
}

TEST_CASE("persist single group", "[FileGroup]") {
    FileGroup grp1("group1");
    DataFramePtr df1 = makeFrame("data1");
    grp1.addDataFrame(df1);

    std::unordered_map<Id, DataFramePtr> map;
    map.emplace(df1->id(), df1);

    nlohmann::ordered_json groupArray = nlohmann::json::array();
    grp1.save(groupArray);

    std::shared_ptr<FileGroup> grp2 = FileGroup::load(groupArray.at(0), map);
    REQUIRE(grp2->id() == grp1.id());
    REQUIRE(grp2->name() == grp1.name());
    REQUIRE(grp2->size() == 1);
    REQUIRE(grp2->dataFrames().at(0)->name() == "data1");
}

TEST_CASE("persist 2 groups", "[FileGroup]") {
    FileGroup grp1("group1");
    DataFramePtr df1 = makeFrame("data1");
    grp1.addDataFrame(df1);

    FileGroup grp2("group2");
    DataFramePtr df2 = makeFrame("data2");
    grp2.addDataFrame(df2);

    std::unordered_map<Id, DataFramePtr> map;
    map.emplace(df1->id(), df1);
    map.emplace(df2->id(), df2);

    nlohmann::ordered_json groupArray = nlohmann::json::array();
    grp1.save(groupArray);
    grp2.save(groupArray);

    // load and check
    std::shared_ptr<FileGroup> grp1Loaded = FileGroup::load(groupArray.at(0), map);
    REQUIRE(grp1Loaded->id() == grp1.id());
    REQUIRE(grp1Loaded->name() == grp1.name());
    REQUIRE(grp1Loaded->size() == 1);
    REQUIRE(grp1Loaded->dataFrames().at(0)->name() == "data1");

    std::shared_ptr<FileGroup> grp2Loaded = FileGroup::load(groupArray.at(1), map);
    REQUIRE(grp2Loaded->id() == grp2.id());
    REQUIRE(grp2Loaded->name() == grp2.name());
    REQUIRE(grp2Loaded->size() == 1);
    REQUIRE(grp2Loaded->dataFrames().at(0)->name() == "data2");
}

TEST_CASE("persist empty group", "[FileGroup]") {
    FileGroup grp1("empty group");

    std::unordered_map<Id, DataFramePtr> map;

    nlohmann::ordered_json groupArray = nlohmann::json::array();
    grp1.save(groupArray);

    std::shared_ptr<FileGroup> grp2 = FileGroup::load(groupArray.at(0), map);
    REQUIRE(grp2->id() == grp1.id());
    REQUIRE(grp2->name() == grp1.name());
    REQUIRE(grp2->size() == 0);
}

TEST_CASE("load skips frame id missing from frameMap", "[FileGroup]") {
    FileGroup grp1("group1");
    DataFramePtr df1 = makeFrame("data1");
    grp1.addDataFrame(df1);

    // frameMap deliberately does not contain df1's id
    std::unordered_map<Id, DataFramePtr> map;

    nlohmann::ordered_json groupArray = nlohmann::json::array();
    grp1.save(groupArray);

    std::shared_ptr<FileGroup> grp2 = FileGroup::load(groupArray.at(0), map);
    REQUIRE(grp2->id() == grp1.id());
    REQUIRE(grp2->size() == 0);
}

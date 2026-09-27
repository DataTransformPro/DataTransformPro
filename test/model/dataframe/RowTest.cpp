#include <catch2/catch_test_macros.hpp>

#include "model/dataframe/Row.h"

using namespace dtp;

TEST_CASE("row read string", "[Row]") {
    Row r;
    r.appendAtom("78");
    r.appendAtom("serge");
    r.appendAtom("34.56");

    REQUIRE(r.size() == 3);
    REQUIRE(r.str(0) == "78");
    REQUIRE(r.str(1) == "serge");
    REQUIRE(r.str(2) == "34.56");
}

TEST_CASE("row operator[]", "[Row]") {
    Row r;
    r.appendAtom("78");
    r.appendAtom("serge");
    r.appendAtom("34.56");

    REQUIRE(r[0] == "78");
    REQUIRE(r[1] == "serge");
    REQUIRE(r[2] == "34.56");
}

TEST_CASE("row toString", "[Row]") {
    Row r;
    r.appendAtom("78");
    r.appendAtom("serge");
    r.appendAtom("34.56");

    std::vector<QString> data = r.toQString();
    REQUIRE(data.size() == 3);
    REQUIRE(data[0] == "78");
    REQUIRE(data[1] == "serge");
    REQUIRE(data[2] == "34.56");
}

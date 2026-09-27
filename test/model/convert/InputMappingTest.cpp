#include <catch2/catch_test_macros.hpp>

#include "model/convert/InputMapping.h"
#include "model/convert/BooleanColumnConverter.h"
#include "model/convert/CategoryColumnConverter.h"
#include "model/convert/DateColumnConverter.h"
#include "model/convert/IntegerColumnConverter.h"
#include "model/convert/NAColumnConverter.h"
#include "model/convert/RealColumnConverter.h"
#include "model/convert/StringColumnConverter.h"

using namespace dtp;

TEST_CASE("InputMapping - constructor and accessors", "[InputMapping]") {
    InputMapping mapping(2, characterColumn, integerColumn, "dd/MM/yyyy");

    REQUIRE(mapping.column() == 2);
    REQUIRE(mapping.input() == characterColumn);
    REQUIRE(mapping.output() == integerColumn);
    REQUIRE(mapping.dateFormat().toStdString() == "dd/MM/yyyy");
}

TEST_CASE("InputMapping - date format defaults to empty", "[InputMapping]") {
    InputMapping mapping(0, characterColumn, realColumn);
    REQUIRE(mapping.dateFormat().isEmpty());
}

TEST_CASE("InputMapping - copy constructor", "[InputMapping]") {
    InputMapping original(3, characterColumn, dateColumn, "yyyy-MM-dd");
    InputMapping copy(original);

    REQUIRE(copy == original);
    REQUIRE(copy.column() == 3);
    REQUIRE(copy.dateFormat().toStdString() == "yyyy-MM-dd");
}

TEST_CASE("InputMapping - copy assignment", "[InputMapping]") {
    InputMapping original(3, characterColumn, dateColumn, "yyyy-MM-dd");
    InputMapping other(0, characterColumn, characterColumn);

    other = original;

    REQUIRE(other == original);
}

TEST_CASE("InputMapping - move constructor", "[InputMapping]") {
    InputMapping original(4, integerColumn, realColumn);
    InputMapping moved(std::move(original));

    REQUIRE(moved.column() == 4);
    REQUIRE(moved.input() == integerColumn);
    REQUIRE(moved.output() == realColumn);
}

TEST_CASE("InputMapping - move assignment", "[InputMapping]") {
    InputMapping original(5, booleanColumn, categoryColumn);
    InputMapping other(0, characterColumn, characterColumn);

    other = std::move(original);

    REQUIRE(other.column() == 5);
    REQUIRE(other.input() == booleanColumn);
    REQUIRE(other.output() == categoryColumn);
}

TEST_CASE("InputMapping - self copy assignment leaves the object unchanged", "[InputMapping]") {
    InputMapping mapping(3, characterColumn, dateColumn, "yyyy-MM-dd");
    InputMapping& alias = mapping;  // alias avoids the compiler's self-assign warning

    mapping = alias;

    REQUIRE(mapping.column() == 3);
    REQUIRE(mapping.input() == characterColumn);
    REQUIRE(mapping.output() == dateColumn);
    REQUIRE(mapping.dateFormat().toStdString() == "yyyy-MM-dd");
}

TEST_CASE("InputMapping - self move assignment leaves the object valid", "[InputMapping]") {
    InputMapping mapping(3, characterColumn, dateColumn, "yyyy-MM-dd");
    InputMapping& alias = mapping;  // alias avoids the compiler's self-move warning

    mapping = std::move(alias);

    REQUIRE(mapping.column() == 3);
    REQUIRE(mapping.input() == characterColumn);
    REQUIRE(mapping.output() == dateColumn);
    REQUIRE(mapping.dateFormat().toStdString() == "yyyy-MM-dd");
}

TEST_CASE("InputMapping - equality operator", "[InputMapping]") {
    InputMapping a(1, characterColumn, integerColumn, "yyyy");
    InputMapping sameValues(1, characterColumn, integerColumn, "yyyy");
    InputMapping differentColumn(2, characterColumn, integerColumn, "yyyy");
    InputMapping differentOutput(1, characterColumn, realColumn, "yyyy");
    InputMapping differentFormat(1, characterColumn, integerColumn, "MM");

    REQUIRE(a == sameValues);
    REQUIRE_FALSE(a == differentColumn);
    REQUIRE_FALSE(a == differentOutput);
    REQUIRE_FALSE(a == differentFormat);
}

TEST_CASE("InputMapping - converter builds matching concrete converter for each output type", "[InputMapping]") {
    InputMapping toBool(0, characterColumn, booleanColumn);
    REQUIRE(std::dynamic_pointer_cast<BooleanColumnConverter>(toBool.converter()) != nullptr);

    InputMapping toInt(0, characterColumn, integerColumn);
    REQUIRE(std::dynamic_pointer_cast<IntegerColumnConverter>(toInt.converter()) != nullptr);

    InputMapping toReal(0, characterColumn, realColumn);
    REQUIRE(std::dynamic_pointer_cast<RealColumnConverter>(toReal.converter()) != nullptr);

    InputMapping toCategory(0, characterColumn, categoryColumn);
    REQUIRE(std::dynamic_pointer_cast<CategoryColumnConverter>(toCategory.converter()) != nullptr);

    InputMapping toString(0, characterColumn, characterColumn);
    REQUIRE(std::dynamic_pointer_cast<StringColumnConverter>(toString.converter()) != nullptr);

    InputMapping toNA(0, characterColumn, NAColumn);
    REQUIRE(std::dynamic_pointer_cast<NAColumnConverter>(toNA.converter()) != nullptr);
}

TEST_CASE("InputMapping - converter for dateColumn carries the date format through", "[InputMapping]") {
    InputMapping toDate(0, characterColumn, dateColumn, "dd-MM-yyyy");

    DateColumnConverterPtr converter = std::dynamic_pointer_cast<DateColumnConverter>(toDate.converter());
    REQUIRE(converter != nullptr);
    REQUIRE(converter->inputFormat().toStdString() == "dd-MM-yyyy");
}

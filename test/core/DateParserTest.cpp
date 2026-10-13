#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"

#include "core/DateParser.h"

using namespace dtp;

namespace {
// a guessed format is only useful if it parses the value it was guessed from - feed it back
// through the user-format path (easyParse) the same way a saved format is applied later
bool roundTrips(const std::string& format, std::string_view data) {
    DateParser parser(format);
    return parser.parse(data);
}
}  // namespace

TEST_CASE("special date - length 8", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("20020405");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(4 == formats.size());
    REQUIRE(std::string("yyyyMMdd") == formats[0]);
    REQUIRE(std::string("yyyyddMM") == formats[1]);
    REQUIRE(std::string("ddMMyyyy") == formats[2]);
    REQUIRE(std::string("MMddyyyy") == formats[3]);
    REQUIRE(true == isDate);
}

TEST_CASE("special date - length 6", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("200405");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(4 == formats.size());
    REQUIRE(std::string("yyMMdd") == formats[0]);
    REQUIRE(std::string("yyddMM") == formats[1]);
    REQUIRE(std::string("ddMMyy") == formats[2]);
    REQUIRE(std::string("MMddyy") == formats[3]);
    REQUIRE(true == isDate);
}

TEST_CASE("guess date yyyy-MM-dd", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("2025-02-25");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
    REQUIRE(std::string("yyyy-MM-dd") == formats.front());
    REQUIRE(true == isDate);
}

TEST_CASE("guess date yyyy/MM/dd", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("2025/02/25");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
    REQUIRE(std::string("yyyy/MM/dd") == formats.front());
    REQUIRE(true == isDate);
}

TEST_CASE("bad date yyyy#MM=dd odd format", "[DateParser]") {
    DateParser parser;
    bool isDate = parser.parse("2025#02=15");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(0 == formats.size());
    REQUIRE(false == isDate);
}

TEST_CASE("guess date dd/MM/yyyy", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("13/12/2025");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
    REQUIRE(std::string("dd/MM/yyyy") == formats.front());
    REQUIRE(true == isDate);
}

TEST_CASE("guess date MM/dd/yyyy same", "[DateParser]") {
    DateParser parser("", QLocale(QLocale::English, QLocale::UnitedStates));

    bool isDate = parser.parse("12/09/2025");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
    REQUIRE(std::string("MM/dd/yyyy") == formats.front());
    REQUIRE(true == isDate);
}

TEST_CASE("short dates which are not all numeric", "[DateParser]") {
    DateParser parser("", QLocale(QLocale::English, QLocale::Australia));

    bool isDate = parser.parse("1/2/2024");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
    REQUIRE(std::string("dd/MM/yyyy") == formats.front());
    REQUIRE(true == isDate);
}

TEST_CASE("ambiguous leading token - padded and unpadded agree for day-first locale", "[DateParser]") {
    const QLocale locale(QLocale::English, QLocale::Australia);
    for (const char* value : {"1/02/2024", "01/2/2024", "01/02/2024", "1/2/2024"}) {
        DateParser parser("", locale);
        INFO(value);
        REQUIRE(true == parser.parse(value));
        REQUIRE(std::string("dd/MM/yyyy") == parser.dateFormat());
    }
}

TEST_CASE("ambiguous leading token - padded and unpadded agree for month-first locale", "[DateParser]") {
    const QLocale locale(QLocale::English, QLocale::UnitedStates);
    for (const char* value : {"1/02/2024", "01/2/2024", "01/02/2024", "1/2/2024"}) {
        DateParser parser("", locale);
        INFO(value);
        REQUIRE(true == parser.parse(value));
        REQUIRE(std::string("MM/dd/yyyy") == parser.dateFormat());
    }
}

TEST_CASE("year first - padded and unpadded agree whatever the locale", "[DateParser]") {
    for (const QLocale& locale : {QLocale(QLocale::English, QLocale::Australia), QLocale(QLocale::English, QLocale::UnitedStates)}) {
        for (const char* value : {"2024/1/05", "2024/01/5", "2024/01/05", "2024/1/5"}) {
            DateParser parser("", locale);
            INFO(value);
            REQUIRE(true == parser.parse(value));
            REQUIRE(std::string("yyyy/MM/dd") == parser.dateFormat());
        }
    }
}

TEST_CASE("leading token > 12 is a day whatever the locale", "[DateParser]") {
    DateParser parser("", QLocale(QLocale::English, QLocale::UnitedStates));
    REQUIRE(true == parser.parse("13/2/2024"));
    REQUIRE(std::string("dd/MM/yyyy") == parser.dateFormat());
}


TEST_CASE("just year", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("1998");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
    REQUIRE(std::string("yyyy") == formats.front());
    REQUIRE(true == isDate);
}

TEST_CASE("ISO Date 1", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("2025-12-23 13:33:45");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
    REQUIRE(std::string("yyyy-MM-dd HH:mm:ss") == formats.front());
    REQUIRE(true == isDate);
}

TEST_CASE("ISO Date 2", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("2025-12-23T13:33:45");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
    REQUIRE(std::string("yyyy-MM-ddTHH:mm:ss") == formats.front());
    REQUIRE(true == isDate);
}

TEST_CASE("ISO Date with ms", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("2025-12-26T10:30:00.123+01:00");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
    REQUIRE(std::string("yyyy-MM-ddTHH:mm:ss.zzzttt") == formats.front());
    REQUIRE(true == isDate);
    REQUIRE(roundTrips(formats.front(), "2025-12-26T10:30:00.123+01:00"));
}

TEST_CASE("ISO Date with ms and negative UTC offset", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("2025-12-26T10:30:00.123-05:00");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
    REQUIRE(std::string("yyyy-MM-ddTHH:mm:ss.zzzttt") == formats.front());
    REQUIRE(true == isDate);
    REQUIRE(roundTrips(formats.front(), "2025-12-26T10:30:00.123-05:00"));
}

TEST_CASE("ISO Date with UTC offset and no ms", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("2025-12-26T10:30:00+05:30");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
    REQUIRE(std::string("yyyy-MM-ddTHH:mm:ssttt") == formats.front());
    REQUIRE(true == isDate);
    REQUIRE(roundTrips(formats.front(), "2025-12-26T10:30:00+05:30"));
}

// '#' is neither a digit, a letter, nor one of the recognised separators ('/', '-', ':').
// It must terminate the parse rather than being silently skipped - otherwise the digit
// groups either side of it get concatenated into a single bogus token ("1225"), which can
// look like a plausible year/day fragment and produce a false-positive date match.
TEST_CASE("not date - junk character between digit groups is not silently skipped", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("1#225");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(0 == formats.size());
    REQUIRE(false == isDate);
}

TEST_CASE("not date - some numeric id", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("2025-1000-900");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(0 == formats.size());
    REQUIRE(false == isDate);
}

TEST_CASE("not date - string", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("hello world");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(0 == formats.size());
    REQUIRE(false == isDate);
}

TEST_CASE("not date - number", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("56");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(0 == formats.size());
    REQUIRE(false == isDate);
}

// do mutiple to ensure state cleared correctly
TEST_CASE("Confirm reset clears state", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("2025-12-26T10:30:00.123+01:00");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
    REQUIRE(std::string("yyyy-MM-ddTHH:mm:ss.zzzttt") == formats.front());
    REQUIRE(true == isDate);
    REQUIRE(roundTrips(formats.front(), "2025-12-26T10:30:00.123+01:00"));

    parser.reset();

    isDate = parser.parse("13/12/2025");
    const std::vector<std::string> formats2 = parser.dateFormats();
    REQUIRE(1 == formats2.size());
    REQUIRE(std::string("dd/MM/yyyy") == formats2.front());
    REQUIRE(true == isDate);
}

TEST_CASE("not date - RPL22", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("RPL22");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(isDate == false);
    REQUIRE(0 == formats.size());
}

TEST_CASE("not date - 1p36.31", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("1p36.31");
    std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(isDate == false);
    REQUIRE(0 == formats.size());

    isDate = parser.parse("1p34.3");
    formats = parser.dateFormats();
    REQUIRE(isDate == false);
    REQUIRE(0 == formats.size());
}

TEST_CASE("date format dd-MM-yyyy", "[DateParser]") {
    DateParser parser("dd-MM-yyyy");

    bool isDate = parser.parse("02-12-2020");
    std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(isDate == true);
    REQUIRE(1 == formats.size());
}

TEST_CASE("dateFormats does not accumulate duplicates across repeated parses", "[DateParser]") {
    DateParser parser("dd-MM-yyyy");

    for (int i = 0; i < 5; i++) {
        REQUIRE(true == parser.parse("02-12-2020"));
    }

    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
}

TEST_CASE("processNumericOnlyDate does not accumulate duplicates across repeated parses", "[DateParser]") {
    DateParser parser;

    for (int i = 0; i < 5; i++) {
        REQUIRE(true == parser.parse("20020405"));
    }

    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(4 == formats.size());
}

TEST_CASE("tryFullTimestamps does not accumulate duplicates across repeated parses", "[DateParser]") {
    DateParser parser;

    for (int i = 0; i < 5; i++) {
        REQUIRE(true == parser.parse("2025-12-23T13:33:45"));
    }

    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(1 == formats.size());
}

TEST_CASE("dateFormat returns front of dateFormats or empty when none parsed", "[DateParser]") {
    DateParser parser;

    REQUIRE(std::string("") == parser.dateFormat());

    bool isDate = parser.parse("2025-02-25");
    REQUIRE(true == isDate);
    REQUIRE(std::string("yyyy-MM-dd") == parser.dateFormat());
}

// length >= 19 routes through tryFullTimestamps first; this string matches none of its
// known formats (invalid month/day/time values), so it must fall through to the generic
// FSM/guessFormat path rather than being misreported as a match. The 3-digit "133" group
// is what makes the generic path reject it too (isFragment() treats any 3-digit token as
// definitively not a date fragment).
TEST_CASE("long non-matching timestamp falls through to generic parse path", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("2025-133-45 99:99:99");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(false == isDate);
    REQUIRE(0 == formats.size());
}

TEST_CASE("date format d/MM/yyyy", "[DateParser]") {
    DateParser parser("d/MM/yyyy");

    bool isDate = parser.parse("2/12/2020");
    std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(isDate == true);
    REQUIRE(1 == formats.size());
}

TEST_CASE("bad date format d/MM/yyyy", "[DateParser]") {
    DateParser parser("d/MM/yyyy");

    bool isDate = parser.parse("22222/12/2020");
    std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(isDate == false);
    REQUIRE(0 == formats.size());
}

TEST_CASE("not date - month name not supported, no false guess", "[DateParser]") {
    DateParser parser;

    bool isDate = parser.parse("01-Jan-2024");
    const std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(isDate == false);
    REQUIRE(0 == formats.size());
}

TEST_CASE("date format d/MM/yyyy HH:mm:ss", "[DateParser]") {
    const std::string fmt = "d/MM/yyyy HH:mm:ss";
    DateParser parser(fmt);

    bool isDate = parser.parse("2/12/2020 04:56:55");
    std::vector<std::string> formats = parser.dateFormats();
    REQUIRE(isDate == true);
    REQUIRE(1 == formats.size());
    REQUIRE(formats.front() == fmt);
}

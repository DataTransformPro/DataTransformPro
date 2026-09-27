#ifndef DTP_DATEPARSER_H
#define DTP_DATEPARSER_H
#include <QString>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace dtp {

enum class DateParserState { Start, ProcessChar, ProcessDigit, ProcessSeparator, End };

enum class DateFragment { Nil, Year, Month, Day, Hour, Minute, Second };

std::string getSystemDateFormat();

/** Parse Dates when no date format is Specified
 **/
class DateParser {
    std::vector<std::string> _tokens;
    std::vector<std::string> _separators;   // in reverse order, so we can pop from back
    std::vector<std::string> _dateFormats;  // our guess
    std::string _token;
    DateParserState _state = DateParserState::Start;
    QString _userFormat = "";  // users choice

   public:
    explicit DateParser(std::string_view userFormat = "");

    ~DateParser() = default;

    // false if not a date
    bool parse(std::string_view field);

    void reset();

    const std::vector<std::string>& dateFormats() const;

    const std::string& dateFormat() const;

   private:
    bool easyParse(std::string_view data);

    bool process(char c);
    // discards all parsed state and ends the FSM; always returns false
    bool rejectValue();
    // digit/alpha/separator/junk handling shared by the non-start FSM states
    bool transition(char c, bool separatorEndsToken);

    bool guessFormat();

    static bool isFragment(const std::string& data, std::vector<DateFragment>& fragments);

    void buildFormatString(const std::vector<DateFragment>& fragments);

    bool processNumericOnlyDate(std::string_view data);

    bool tryFullTimestamps(std::string_view data);

   public:
    DateParser(const DateParser&) = delete;
    DateParser(DateParser&&) = delete;
    DateParser& operator=(const DateParser&) = delete;
    DateParser& operator=(DateParser&&) = delete;
};

using DateParserPtr = std::shared_ptr<DateParser>;

}  // namespace dtp

#endif

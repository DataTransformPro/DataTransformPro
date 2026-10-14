#include "DateParser.h"

#include <cctype>

#include <QDateTime>
#include <QString>
#include <QLocale>

#include "Global.h"
#include "StrUtil.h"
#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("DateParser", LOG_FILE());

/**
 * Returns the default date format string based on the system's current locale.
 * Example returns: "dd/MM/yyyy", "M/d/yyyy", or "yyyy-MM-dd"
 */
std::string getSystemDateFormat() {
    // QLocale::system() gets the settings of the OS
    // dateFormat() returns the pattern string (e.g., "dd/MM/yyyy")
    QString format = QLocale::system().dateFormat();
    return format.toStdString();
}

// true if the locale's short date format puts the day before the month, e.g. "d/M/yy" (en_AU) vs "M/d/yy" (en_US)
static bool isDayFirst(const QLocale& locale) {
    const QString format = locale.dateFormat(QLocale::ShortFormat);
    const qsizetype day = format.indexOf('d');
    const qsizetype month = format.indexOf('M');
    return day >= 0 && month >= 0 && day < month;
}

DateParser::DateParser(std::string_view userFormat, const QLocale& locale)
    : _userFormat(QString::fromUtf8(userFormat.data(), static_cast<qsizetype>(userFormat.size()))), _dayFirst(isDayFirst(locale)) {
}

const std::vector<std::string>& DateParser::dateFormats() const {
    return _dateFormats;
}

/**
 *
 * @return empty string if no date format is set
 */
const std::string& DateParser::dateFormat() const {
    if (_dateFormats.empty()) return EMPTY_STRING;
    return _dateFormats.front();
}

/**
 *
 * @param data We have a date format in Qt style
 * @return true if data matches the user-defined format
 */
bool DateParser::easyParse(std::string_view data) {
    if (_userFormat.isEmpty()) {
        logger->warn("User date format must be set in Qt format. Format is empty");
        return false;
    }
    // do not log failures - may be millions of these
    const QDateTime qdt = QDateTime::fromString(QString::fromUtf8(data.data(), static_cast<qsizetype>(data.size())), _userFormat);
    if (!qdt.isValid()) return false;
    _dateFormats.push_back(_userFormat.toStdString());
    return true;
}

/**
 *
 * @param data candidate date string to parse
 * @return true if a date
 */
bool DateParser::parse(std::string_view data) {
    reset();

    if (!_userFormat.isEmpty()) return easyParse(data);

    if (data.size() < 4) return false;

    if (data.size() == 8 || data.size() == 6) {
        // ensure all chars in string are digits as other things like 1p35.43 is parsed as an integer
        if (strutil::parseNumber<int>(data)) return processNumericOnlyDate(data);
    }
    if (data.size() >= 19) {
        if (tryFullTimestamps(data)) return true;
    }

    for (size32 i = 0; i < data.size(); i++) {
        char c = data[i];
        if (!process(c)) break;
    }
    if (!_token.empty()) _tokens.push_back(_token);

    if (_tokens.empty()) return false;

    return guessFormat();
}

// Use QT
bool DateParser::tryFullTimestamps(std::string_view data) {
    const auto qData = QString::fromUtf8(data.data(), static_cast<qsizetype>(data.size()));

    QDateTime qdt = QDateTime::fromString(qData, "yyyy-MM-dd HH:mm:ss");
    if (qdt.isValid()) {
        _dateFormats.push_back("yyyy-MM-dd HH:mm:ss");
        return true;
    }

    qdt = QDateTime::fromString(qData, "yyyy/MM/dd HH:mm:ss");
    if (qdt.isValid()) {
        _dateFormats.push_back("yyyy/MM/dd HH:mm:ss");
        return true;
    }

    // Try ISO date with milliseconds and timezone first (more specific)
    qdt = QDateTime::fromString(qData, Qt::ISODateWithMs);
    if (qdt.isValid()) {
        // Determine the actual format based on what's present in the string
        std::string format = "yyyy-MM-ddTHH:mm:ss";

        // Check for milliseconds (contains '.')
        if (data.find('.') != std::string_view::npos) {
            format += ".zzz";
        }

        // Check for timezone offset (contains '+' or ends with 'Z')
        const std::string_view::size_type plusPos = data.find('+');
        const std::string_view::size_type minusPos = data.find('-', 10);
        if (plusPos != std::string_view::npos || minusPos != std::string_view::npos) {
            // Has timezone offset like +01:00 or -05:00 - "ttt" is Qt's +hh:mm offset specifier
            // (covers both signs); "HH:mm" here would re-read the offset as a second time field
            format += "ttt";
        } else if (data.back() == 'Z') {
            format += "Z";
        }

        _dateFormats.push_back(format);
        return true;
    }

    // Try basic ISO date (without milliseconds or timezone)
    qdt = QDateTime::fromString(qData, Qt::ISODate);
    if (qdt.isValid()) {
        _dateFormats.push_back("yyyy-MM-ddTHH:mm:ss");
        return true;
    }

    return false;
}

/**
 *
 * @return true if we have some formats
 */
bool DateParser::guessFormat() {
    std::vector<DateFragment> fragments;
    for (const auto& token : _tokens) {
        if (!isFragment(token, fragments)) break;
    }

    if (fragments.empty()) return false;

    buildFormatString(fragments);
    return true;
}

bool DateParser::isFragment(const std::string& data, std::vector<DateFragment>& fragments) const {
    const std::optional<int> parsed = strutil::parseNumber<int>(data);
    if (!parsed) {
        fragments.clear();
        return false;
    }
    const int n = *parsed;
    switch (data.size()) {
        case 1: {
            if (fragments.empty())  // always <= 12, so day or month - the locale decides
                fragments.push_back(_dayFirst ? DateFragment::Day : DateFragment::Month);
            else if (fragments.back() == DateFragment::Year)  // year first is ISO order: yyyy/M/d
                fragments.push_back(DateFragment::Month);
            else if (fragments.back() == DateFragment::Day)
                fragments.push_back(DateFragment::Month);
            else if (fragments.back() == DateFragment::Month)
                fragments.push_back(DateFragment::Day);
            break;
        }
        case 2: {
            if (fragments.empty()) {
                // <= 12 could be day or month - the locale decides
                if (n > 12 || _dayFirst)
                    fragments.push_back(DateFragment::Day);
                else
                    fragments.push_back(DateFragment::Month);
            } else if (fragments.back() == DateFragment::Year) {
                // month or day
                if (n > 12)
                    fragments.push_back(DateFragment::Day);
                else
                    fragments.push_back(DateFragment::Month);
            } else if (fragments.back() == DateFragment::Month) {
                // day or year
                if (n > 31)
                    fragments.push_back(DateFragment::Year);
                else
                    fragments.push_back(DateFragment::Day);
            } else if (fragments.back() == DateFragment::Day) {
                // month or year
                if (n > 12)
                    fragments.push_back(DateFragment::Year);
                else
                    fragments.push_back(DateFragment::Month);
            }
            break;
        }
        case 3:
            // not a date
            fragments.clear();
            return false;
        case 4: {
            if (fragments.empty()) {
                if (n > 0 && n < 4000)
                    fragments.push_back(DateFragment::Year);
                else {  // not a date
                    fragments.clear();
                    return false;
                }
            } else if (fragments.back() == DateFragment::Year) {
                fragments.clear();
                return false;
            } else if (n > 0 && n < 4000)
                fragments.push_back(DateFragment::Year);
            else {
                fragments.clear();
                return false;
            }
            break;
        }
        default:
            fragments.clear();
            return false;
    }
    return true;
}

void DateParser::buildFormatString(const std::vector<DateFragment>& fragments) {
    if (fragments.empty()) return;

    std::string formatGuess;
    for (size32 i = 0; i < fragments.size(); i++) {
        const char* token = nullptr;
        switch (fragments[i]) {
            case DateFragment::Year:
                token = "yyyy";
                break;
            case DateFragment::Month:
                token = "MM";
                break;
            case DateFragment::Day:
                token = "dd";
                break;
            default:
                continue;
        }
        formatGuess.append(token);
        if (!_separators.empty()) {
            formatGuess.append(_separators.back());
            _separators.pop_back();
        }
    }
    _dateFormats.push_back(formatGuess);
}

bool DateParser::rejectValue() {
    _token.clear();
    _tokens.clear();
    _separators.clear();
    _state = DateParserState::End;
    return false;
}

/**
 * Transitions shared by the ProcessDigit, ProcessChar and ProcessSeparator states
 * @param c current char
 * @param separatorEndsToken true if a separator finishes the pending token; false when the previous
 *        char was already a separator, so repeated separators are just absorbed
 * @return false if no more processing required
 */
bool DateParser::transition(char c, bool separatorEndsToken) {
    if (isdigit(static_cast<unsigned char>(c))) {
        _token.push_back(c);
        _state = DateParserState::ProcessDigit;
    } else if (isalpha(static_cast<unsigned char>(c))) {
        _token.push_back(c);
        _state = DateParserState::ProcessChar;
    } else if (c == '/' || c == '-' || c == ':') {
        if (separatorEndsToken) {
            _tokens.push_back(_token);
            _token.clear();
            _separators.insert(_separators.begin(), std::string{c});
        }
        _state = DateParserState::ProcessSeparator;
    } else {
        // junk character - reject the whole value rather than silently skip it, which would
        // concatenate digit groups or leave a partial token list and guess a wrong format
        return rejectValue();
    }
    return true;
}

/**
 * FSM
 * @param c current char
 * @return false if no more processing required
 */
bool DateParser::process(char c) {
    switch (_state) {
        case DateParserState::Start: {
            if (isdigit(static_cast<unsigned char>(c))) {
                _token.push_back(c);
                _state = DateParserState::ProcessDigit;
            } else if (isalpha(static_cast<unsigned char>(c))) {
                _state = DateParserState::End;
                return false;
            } else if (c == '/' || c == '-' || c == ':') {
                _state = DateParserState::End;
                return false;
            } else {
                // leading junk (e.g. ' 1111' or '#2024') - reject like transition() rather than
                // skip it, otherwise the remainder is guessed as a date
                return rejectValue();
            }
            break;
        }
        case DateParserState::ProcessDigit: {
            if (isalpha(static_cast<unsigned char>(c))) {
                // digits followed by letters (e.g. "12abc") - reject the whole value, same as a
                // junk character, rather than dropping just the current token and guessing a
                // format from the tokens collected so far (which would silently lose a field)
                return rejectValue();
            }
            return transition(c, true);
        }
        case DateParserState::ProcessChar:
            return transition(c, true);
        case DateParserState::ProcessSeparator:
            return transition(c, false);

        case DateParserState::End:
            return false;
    }
    return true;
}

/**
 *
 * @param data data assumed to be numeric already
 * @return true if date
 */
bool DateParser::processNumericOnlyDate(std::string_view data) {
    if (data.size() == 8) {
        // yyyy** or *yyyy
        _dateFormats.push_back("yyyyMMdd");
        _dateFormats.push_back("yyyyddMM");
        _dateFormats.push_back("ddMMyyyy");
        _dateFormats.push_back("MMddyyyy");
    } else if (data.size() == 6) {
        // yy* or *yy
        _dateFormats.push_back("yyMMdd");
        _dateFormats.push_back("yyddMM");
        _dateFormats.push_back("ddMMyy");
        _dateFormats.push_back("MMddyy");
    }
    return true;
}

void DateParser::reset() {
    _tokens.clear();
    _token.clear();
    _separators.clear();
    _state = DateParserState::Start;
    _dateFormats.clear();
}

}  // namespace dtp

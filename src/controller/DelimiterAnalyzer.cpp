#include "DelimiterAnalyzer.h"
#include "io/Directory.h"
#include "core/DateParser.h"
#include "core/StrUtil.h"
#include "model/dataframe/ColumnTypeAtomVisitor.h"
#include "model/dataframe/Tokenizer.h"
#include "spdlog/sinks/basic_file_sink.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("DelimiterAnalyzer", LOG_FILE());

static constexpr int GUESS_COLUMN_COUNT = 1000;

DelimiterAnalyzer::DelimiterAnalyzer(std::vector<std::string> sampleLines, std::string_view extension)
    : _lines(std::move(sampleLines)), _fileExtension(strutil::toLower(std::string(extension))) {
}

void DelimiterAnalyzer::resetState() {
    _frequency.clear();
    _data.clear();
    _delimiters.clear();
    _columns.clear();
    _dateColumns.clear();
    _firstLine.clear();
}

void DelimiterAnalyzer::analyzeSimply(bool hasHeader) {
    _hasHeader = hasHeader;
    resetState();
    // skip possible header without modifying _lines, so repeated analysis is idempotent
    const size_t start = (hasHeader && !_lines.empty()) ? 1 : 0;
    if (_lines.size() <= start) return;

    for (size_t i = start; i < _lines.size(); i++) {
        frequencyCount(_lines[i].c_str());
    }
    // at least one delimiter per line - check single column files; guarded above against
    // size_t underflow when there are no lines to analyze
    const size32 expectedFreqDelim = _lines.size() - start - 1;
    findCandidates(expectedFreqDelim);
}

/**
 * Get field types
 */
void DelimiterAnalyzer::analyzeFully(bool hasHeader) {
    _hasHeader = hasHeader;
    resetState();
    if (_lines.empty()) return;

    if (hasHeader && _lines.size() == 1) {
        // empty file
        logger->warn("Empty file with header - column names only, so nothing to analyze");
        return;
    }
    // frequency counting runs over the full sample, header line included - the header is only
    // stripped afterwards, below, once (unlike analyzeSimply, which strips it before counting)
    for (const std::string& line : _lines) {
        frequencyCount(line.c_str());
    }
    const size32 expectedFreqDelim = _lines.size() - 1;
    findCandidates(expectedFreqDelim);
    analyzeColumns();
}

void DelimiterAnalyzer::analyzeColumns() {
    // header processing - header is skipped, not erased, so _lines stays intact for repeat analysis.
    // _firstLine is kept even without a header, so the user can still pick a one-line file's names
    size_t start = 0;
    if (!_delimiters.empty()) {
        _firstLine = parseCSVLine(_lines.front(), _delimiters.front());
        if (_hasHeader) start = 1;
    }

    // this is slightly wasteful but has a short life
    ColumnTypeAtomVisitor visitor(GUESS_COLUMN_COUNT);

    // look at data types which need user input
    if (!_delimiters.empty()) {
        DateParser dateParser;

        for (size_t i = start; i < _lines.size(); i++) {
            // store first and read back from _data: no copy of the row, and _data is not touched again in this iteration
            _data.push_back(parseCSVLine(_lines[i], _delimiters.front()));
            const std::vector<std::string>& fields = _data.back();
            if (_columns.size() == 0 || _columns.size() < fields.size()) _columns.resize(fields.size());
            if (fields.size() > GUESS_COLUMN_COUNT) {
                visitor.expandColumns(fields.size());
            }
            size32 col = 0;
            for (const std::string& field : fields) {
                ColumnType cellType = determineColumnType(field, dateParser);

                if (cellType == dateColumn) {
                    for (const auto& fmt : dateParser.dateFormats()) {
                        _dateColumns[col].emplace(fmt);
                    }
                }
                visitor.process(col, cellType);
                col++;
                dateParser.reset();
            }
        }
    }

    for (size32 col = 0; col < _columns.size(); col++) {
        _columns[col] = visitor.columnType(col);
    }
}

bool DelimiterAnalyzer::isEmptyFile() const {
    if (_hasHeader) return _lines.size() <= 1;
    return _lines.empty();
}

bool DelimiterAnalyzer::hasHeader() const {
    return _hasHeader;
}

// single column of data from sample
std::vector<std::string> DelimiterAnalyzer::columnValues(size32 col) const {
    std::vector<std::string> values;
    values.reserve(_data.size());
    for (const std::vector<std::string>& row : _data) {
        if (col < row.size()) {
            std::string s = row[col];
            strutil::trim(s);
            values.push_back(std::move(s));
        }
    }
    return values;
}

std::vector<std::string> DelimiterAnalyzer::columnDateFormats(size32 col) const {
    auto it = _dateColumns.find(col);
    if (it == _dateColumns.end()) return {};
    return std::vector(it->second.begin(), it->second.end());
}

bool DelimiterAnalyzer::isDateColumn(size32 col) const {
    auto it = _dateColumns.find(col);
    return it != _dateColumns.end() && !it->second.empty();
}

const std::vector<ColumnType>& DelimiterAnalyzer::columns() const {
    return _columns;
}

const std::vector<std::string>& DelimiterAnalyzer::firstLine() const {
    return _firstLine;
}

void DelimiterAnalyzer::findCandidates(size32 expectedFreqDelim) {
    for (const auto& [delimChar, count] : _frequency) {
        if (isDelim(delimChar) && count > expectedFreqDelim) {
            _delimiters.push_back(delimChar);
        }
    }

    // common sense rules - if we find a comma in .csv
    if (CSV_EXTENSION == _fileExtension && std::ranges::find(_delimiters, DELIM_COMMA) != _delimiters.end()) {
        if (_delimiters.size() > 1) {
            _delimiters.clear();
            _delimiters.push_back(DELIM_COMMA);
        }
    } else if (TSV_EXTENSION == _fileExtension && std::ranges::find(_delimiters, DELIM_TAB) != _delimiters.end()) {
        if (_delimiters.size() > 1) {
            _delimiters.clear();
            _delimiters.push_back(DELIM_TAB);
        }
    } else if (_delimiters.empty()) {
        // single column file with no field delimiters - assume CSV
        _delimiters.push_back(DELIM_COMMA);
    }
}

void DelimiterAnalyzer::setDelimiter(char c) {
    _delimiters.clear();
    _delimiters.push_back(c);

    // fields parsed with the old delimiter are stale
    _data.clear();
    _columns.clear();
    _dateColumns.clear();
    _firstLine.clear();
    if (isEmptyFile()) return;
    analyzeColumns();
}

const std::vector<char>& DelimiterAnalyzer::delimiters() const {
    return _delimiters;
}

std::string DelimiterAnalyzer::chosenDelimiter() const {
    if (_delimiters.empty()) return ",";  // guess
    return std::string(1, _delimiters.front());
}

void DelimiterAnalyzer::frequencyCount(const char* line) {
    while (*line) {
        char c = *line;
        _frequency[c] += 1;
        line++;
    }
}

// Candidate delimiter characters: whitespace/punctuation, excluding the quote characters
// used for field quoting. Quotes are excluded because they can appear (as the quoting
// character itself) inside almost every quoted field, which would make them look like a
// very frequent "delimiter" to findCandidates() even though they never separate fields.
bool DelimiterAnalyzer::isDelim(char c) {
    if (c == '"' || c == '\'') return false;

    return c == '\t' || c == ' ' || std::ispunct(static_cast<unsigned char>(c)) != 0;
}

}  // namespace dtp

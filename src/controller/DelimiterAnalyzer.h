#ifndef DTP_DELIMITERANALYZER_H
#define DTP_DELIMITERANALYZER_H
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <set>

#include "../io/Directory.h"
#include "core/Global.h"
#include "model/convert/ColumnConverter.h"
#include "model/dataframe/Column.h"

namespace dtp {

// analyze some lines from a file to determine the possible delimiters
// SKIP HEADER - always give it data lines
class DelimiterAnalyzer {
    std::vector<std::string> _lines;
    std::vector<std::string> _firstLine;  // may be header - parsed with or without _hasHeader
    std::vector<std::vector<std::string>> _data;
    std::vector<char> _delimiters;
    std::unordered_map<size32, std::set<std::string>> _dateColumns;  // column -> date time
    std::map<char, int> _frequency;
    std::vector<ColumnType> _columns;
    bool _hasHeader = true;
    std::string _fileExtension;  // sans .

   public:
    // copy sampleLines here to move inside ctor
    explicit DelimiterAnalyzer(std::vector<std::string> sampleLines, std::string_view extension = CSV_EXTENSION);

    ~DelimiterAnalyzer() = default;

    void analyzeSimply(bool hasHeader = true);

    void analyzeFully(bool hasHeader = true);

    // makes c the only delimiter and re-parses the sample with it (header, column types, date formats)
    void setDelimiter(char c);

    const std::vector<char>& delimiters() const;

    std::string chosenDelimiter() const;

    bool isDateColumn(size32 col) const;

    bool isEmptyFile() const;

    // header flag used by the last analysis
    bool hasHeader() const;

    std::vector<std::string> columnDateFormats(size32 col) const;

    const std::vector<ColumnType>& columns() const;

    std::vector<std::string> columnValues(size32 col) const;

    const std::vector<std::string>& firstLine() const;

    DelimiterAnalyzer(const DelimiterAnalyzer&) = delete;

    DelimiterAnalyzer(DelimiterAnalyzer&&) = delete;

    DelimiterAnalyzer& operator=(const DelimiterAnalyzer&) = delete;

    DelimiterAnalyzer& operator=(DelimiterAnalyzer&&) = delete;

   private:
    void resetState();
    // parses header and column types with _delimiters.front(); candidates must already be found
    void analyzeColumns();

    void frequencyCount(const char* line);

    void findCandidates(size32 expectedFreqDelim);

    static bool isDelim(char c);
};

using DelimiterAnalyzerPtr = std::shared_ptr<DelimiterAnalyzer>;

}  // namespace dtp

#endif

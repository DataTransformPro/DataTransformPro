#ifndef DTP_TOKENIZER_H
#define DTP_TOKENIZER_H
#include <string>
#include <vector>

namespace dtp {

// TODO Only used by DelimiterAnalyzer
// Splits a single line on delimiter. Quoted fields may contain the delimiter, and "" inside a
// quoted field is a literal quote (RFC 4180). Embedded newlines are not supported since the input
// is one line - the real load path uses csv::parseLine (FastParser) instead.
std::vector<std::string> parseCSVLine(const std::string& line, char delimiter);

}  // namespace dtp

#endif

#ifndef DTP_TOKENIZER_H
#define DTP_TOKENIZER_H
#include <string>
#include <vector>

// TODO Only used by DelimiterAnalyzer
// handles messy nested quotes
std::vector<std::string> parseCSVLine(const std::string& line, char delimiter);

#endif
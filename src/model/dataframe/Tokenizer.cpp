#include "Tokenizer.h"

#include <ostream>
#include <utility>

namespace dtp {

std::vector<std::string> parseCSVLine(const std::string& line, char delimiter) {
    std::vector<std::string> result;
    std::string token;
    bool inQuotes = false;

    for (size_t i = 0; i < line.length(); ++i) {
        char c = line[i];

        if (c == '"') {
            inQuotes = !inQuotes;  // Toggle quote state
        } else if (c == delimiter && !inQuotes) {
            result.push_back(std::move(token));
            token.clear();  // moved-from: make the state definite before reuse
        } else {
            token += c;
        }
    }

    result.push_back(std::move(token));  // Add last field
    return result;
}

}  // namespace dtp

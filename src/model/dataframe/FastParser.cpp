#include "FastParser.h"
#include "core/Global.h"

namespace dtp {

namespace csv {

namespace {
enum class State { START_FIELD, IN_UNQUOTED_FIELD, IN_QUOTED_FIELD, QUOTE_IN_QUOTED_FIELD };
}  // anonymous namespace

// Advances `i` past a newline sequence and returns the updated position.
// Handles LF (\n), CR (\r), and CRLF (\r\n) — only ever consumes one logical line ending.
static size64 consumeNewline(std::span<const unsigned char> map, size64 i, char trigger) {
    ++i;                                                           // move past the character that triggered end-of-line
    if (trigger == '\r' && i < map.size() && map[i] == '\n') ++i;  // consume the \n of a CRLF pair
    return i;
}

size64 parseLine(std::span<const unsigned char> map, size64 pos, char delimiter, std::vector<size64>& startCols) {
    const size64 fileSize = map.size();
    startCols.clear();
    startCols.push_back(pos);

    State state = State::START_FIELD;

    for (size64 i = pos; i < fileSize; ++i) {
        const char c = static_cast<char>(map[i]);

        switch (state) {
            case State::START_FIELD:
                if (c == '\r' || c == '\n')
                    return consumeNewline(map, i, c);
                else if (c == '"')
                    state = State::IN_QUOTED_FIELD;
                else if (c == delimiter)
                    startCols.push_back(i + 1);
                else
                    state = State::IN_UNQUOTED_FIELD;
                break;

            case State::IN_UNQUOTED_FIELD:
                if (c == '\r' || c == '\n')
                    return consumeNewline(map, i, c);
                else if (c == delimiter) {
                    startCols.push_back(i + 1);
                    state = State::START_FIELD;
                }
                break;

            case State::IN_QUOTED_FIELD:
                if (c == '"') state = State::QUOTE_IN_QUOTED_FIELD;
                break;

            case State::QUOTE_IN_QUOTED_FIELD:
                if (c == '\r' || c == '\n')
                    return consumeNewline(map, i, c);
                else if (c == '"')
                    state = State::IN_QUOTED_FIELD;  // escaped quote ""
                else if (c == delimiter) {
                    startCols.push_back(i + 1);
                    state = State::START_FIELD;
                } else
                    state = State::IN_UNQUOTED_FIELD;  // invalid CSV, treat as end of quote
                break;
        }
    }

    return fileSize;  // end of file with no trailing newline
}

}  // namespace csv

}  // namespace dtp

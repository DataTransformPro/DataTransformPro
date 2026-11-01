#include "CellFunction.h"

#include <utility>

namespace dtp {

std::string boolToString(bool value) {
    return value ? "true" : "false";
}

CellFunction makeConcatenate(std::string other) {
    return [other = std::move(other)](std::string_view input) { return concatenate(input, other); };
}

CellFunction makeStripChar(std::string removeChar) {
    return [removeChar = std::move(removeChar)](std::string_view input) { return stripChar(input, removeChar); };
}

CellFunction makeReplace(std::string match, std::string replacement, bool caseSensitive, bool replaceAll) {
    return [match = std::move(match), replacement = std::move(replacement), caseSensitive, replaceAll](std::string_view input) {
        return replace(input, match, replacement, caseSensitive, replaceAll);
    };
}

CellFunction makeSubstring(size32 start, size32 end) {
    return [start, end](std::string_view input) { return substring(input, start, end); };
}

CellFunction makeAppend(std::string suffix) {
    return [suffix = std::move(suffix)](std::string_view input) { return append(input, suffix); };
}

CellFunction makePrepend(std::string prefix) {
    return [prefix = std::move(prefix)](std::string_view input) { return prepend(input, prefix); };
}

CellFunction makeLength() {
    return [](std::string_view input) { return toString(length(input)); };
}

CellFunction makeIsEmpty() {
    return [](std::string_view input) { return boolToString(isEmpty(input)); };
}

CellFunction makeToInteger() {
    return [](std::string_view input) { return toString(toInteger(input)); };
}

CellFunction makeToReal() {
    return [](std::string_view input) { return toString(toReal(input)); };
}

CellFunction makeToBool() {
    return [](std::string_view input) { return boolToString(toBool(input)); };
}

}  // namespace dtp

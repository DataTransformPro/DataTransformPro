#ifndef DTP_CELLFUNCTION_H
#define DTP_CELLFUNCTION_H
#include "core/Global.h"
#include "core/StrUtil.h"
#include "NumericFunction.h"
#include "StringFunction.h"

#include <functional>
#include <string>
#include <string_view>

// One callable type for every function in NumericFunction.h and StringFunction.h, so a FunctionStep
// can apply any of them to a cell: input cell text -> output cell text.
//
// - string -> string functions with one input assign directly, with no factory:
//   uppercase, lowercase, capitalize, trimFront, trimBack, trim. Example: CellFunction f = trim;
// - every other function has a make... factory below. A factory binds the constant arguments and
//   converts numbers and booleans to and from cell text.
// - a CellFunction throws what the wrapped function throws (eg. std::invalid_argument for "abc"
//   given to a numeric function); the caller decides how to report it.

namespace dtp {

using CellFunction = std::function<std::string(std::string_view)>;

// cell text for a bool result; toBool(std::string_view) reads it back
std::string boolToString(bool value);

// string functions with constant arguments
CellFunction makeConcatenate(std::string other);

CellFunction makeStripChar(std::string removeChar);

CellFunction makeReplace(std::string match, std::string replacement, bool caseSensitive = true, bool replaceAll = true);

CellFunction makeSubstring(size32 start, size32 end);

CellFunction makeAppend(std::string suffix);

CellFunction makePrepend(std::string prefix);

// string functions with a non-string result
CellFunction makeLength();

CellFunction makeIsEmpty();

// validate and normalise: "+42" -> "42", "Yes" -> "true"
CellFunction makeToInteger();

CellFunction makeToReal();

CellFunction makeToBool();

// numeric functions: the cell is read as T (toNumber), the result is written with toString
template <strutil::Numeric T>
CellFunction makeIncrement() {
    return [](std::string_view input) { return toString(increment(toNumber<T>(input))); };
}

template <strutil::Numeric T>
CellFunction makeDecrement() {
    return [](std::string_view input) { return toString(decrement(toNumber<T>(input))); };
}

template <strutil::Numeric T>
CellFunction makeAdd(T operand) {
    return [operand](std::string_view input) { return toString(add(toNumber<T>(input), operand)); };
}

template <strutil::Numeric T>
CellFunction makeSubtract(T operand) {
    return [operand](std::string_view input) { return toString(subtract(toNumber<T>(input), operand)); };
}

template <strutil::Numeric T>
CellFunction makeSquareRoot() {
    return [](std::string_view input) { return toString(squareRoot(toNumber<T>(input))); };
}

// validate and normalise as T: makeToString<double>() gives "1.50" -> "1.5"
template <strutil::Numeric T>
CellFunction makeToString() {
    return [](std::string_view input) { return toString(toNumber<T>(input)); };
}

// numeric toBool: the cell must be 0 or 1 as T. makeToBool() (no T) uses the string rules instead
template <strutil::Numeric T>
CellFunction makeToBool() {
    return [](std::string_view input) { return boolToString(toBool(toNumber<T>(input))); };
}

}  // namespace dtp

#endif  // DTP_CELLFUNCTION_H

#ifndef DTP_APPEXCEPTION_H
#define DTP_APPEXCEPTION_H
#include <exception>
#include <string>
#include <utility>

#include "core/Format.h"

namespace dtp {

// common base for the simple message-carrying exceptions
class AppException : public std::exception {
    std::string _message;

   public:
    explicit AppException(const char* message) : _message(message) {
    }

    explicit AppException(const std::string& message) : _message(message) {
    }

    // format-style: AppException("bad row {} in {}", row, name)
    template <typename Arg, typename... Args>
    AppException(format_string_t<Arg, Args...> fmt, Arg&& arg, Args&&... args)
        : _message(formatString(fmt, std::forward<Arg>(arg), std::forward<Args>(args)...)) {
    }

    const char* error() const {
        return _message.c_str();
    }

    const std::string& errorStr() const {
        return _message;
    }

    const char* what() const noexcept override {
        return _message.c_str();
    }
};

}  // namespace dtp

#endif

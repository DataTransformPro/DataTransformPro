#include "QtLoadException.h"

namespace dtp {

QtLoadException::QtLoadException(const char* msg, const std::exception& cause) : runtime_error(msg), _error(msg) {
    _error = std::string(msg) + ". Error was : " + cause.what();
}

QtLoadException::QtLoadException(const std::string& msg, const std::exception& cause) : runtime_error(msg), _error(msg) {
    _error = msg + ". Error was : " + cause.what();
}

const char* QtLoadException::what() const noexcept {
    return _error.c_str();
}

}  // namespace dtp

#include "QtLoadException.h"

namespace dtp {

QtLoadException::QtLoadException(const char* msg, const std::exception& cause) : runtime_error(std::string(msg) + ". Error was : " + cause.what()) {
}

QtLoadException::QtLoadException(const std::string& msg, const std::exception& cause) : runtime_error(msg + ". Error was : " + cause.what()) {
}

}  // namespace dtp

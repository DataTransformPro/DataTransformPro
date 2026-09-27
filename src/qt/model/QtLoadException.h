#ifndef DTP_QTLOADEXCEPTION_H
#define DTP_QTLOADEXCEPTION_H
#include <stdexcept>
#include <string>

namespace dtp {

class QtLoadException : public std::runtime_error {
    std::string _error;

   public:
    QtLoadException(const char* msg, const std::exception& cause);

    QtLoadException(const std::string& msg, const std::exception& cause);

    const char* what() const noexcept override;
};

}  // namespace dtp

#endif

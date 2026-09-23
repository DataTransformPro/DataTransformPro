#ifndef DTP_DATATYPEEXCEPTION_H
#define DTP_DATATYPEEXCEPTION_H
#include <exception>
#include <string>

class DataTypeException : public std::exception {
    std::string _message;

   public:
    explicit DataTypeException(const char* message) : _message(message) {
    }

    explicit DataTypeException(const std::string& message) : _message(message) {
    }

    const char* error() const {
        return _message.c_str();
    }

    const std::string& errorStr() {
        return _message;
    }
};

#endif
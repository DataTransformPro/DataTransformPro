#include "SingleReport.h"

namespace dtp {

SingleReport::SingleReport() : _id(generateId("rp")), _name("My Report") {
}

SingleReport::SingleReport(const std::string& name) : _id(generateId("rp")), _name(name) {
}

void SingleReport::insertLine(const std::string& line, unsigned index) {
    if (index >= _content.size()) {
        // append
        _content.push_back(line);
        return;
    }
    _content.insert(_content.begin() + index, line);
}

void SingleReport::appendLine(const std::string& line) {
    _content.push_back(line);
}

std::string SingleReport::content() const {
    std::string result;
    if (!_content.empty()) {
        for (auto& line : _content) {
            result += line;
            result += "\n";
        }
    }
    return result;
}

const Id& SingleReport::id() const {
    return _id;
}

void SingleReport::name(const std::string& name) {
    _name = name;
}

const std::string& SingleReport::name() const {
    return _name;
}

size32 SingleReport::lines() const {
    return _content.size();
}

}  // namespace dtp

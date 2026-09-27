#ifndef DTP_SINGLE_REPORT_H
#define DTP_SINGLE_REPORT_H
#include <memory>
#include <string>
#include <vector>

#include "core/Id.h"

namespace dtp {

class SingleReport {
    Id _id;
    std::string _name;
    std::vector<std::string> _content;

   public:
    SingleReport();

    explicit SingleReport(const std::string& name);

    SingleReport(const SingleReport&) = default;

    SingleReport(SingleReport&&) noexcept = default;

    SingleReport& operator=(const SingleReport&) = default;

    SingleReport& operator=(SingleReport&&) noexcept = default;

    ~SingleReport() = default;

    const Id& id() const;

    void name(const std::string& name);

    const std::string& name() const;

    void insertLine(const std::string& line, unsigned index = 0);

    void appendLine(const std::string& line);

    size32 lines() const;

    std::string content() const;
};

using SingleReportPtr = std::shared_ptr<SingleReport>;

}  // namespace dtp

#endif

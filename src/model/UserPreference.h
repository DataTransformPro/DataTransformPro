#ifndef DTP_USERPREFERENCE_H
#define DTP_USERPREFERENCE_H
#include <string>
#include <set>
#include <vector>
#include <nlohmann/json.hpp>

#include "core/Global.h"

namespace dtp {

enum class UserPreferenceType {
    String,
    Boolean,
    Integer,
    Real,
    Factor,
    Colour,
    FactorCustom  // user can choose their own value e.g. delimiter
};

class UserPreference {
    size16 _version = 1;
    std::string _name;
    std::string _description;
    std::string _value;
    std::string _category;     // for location in tree
    std::string _subcategory;  // for location in tree
    std::set<std::string> _domains;
    UserPreferenceType _type = UserPreferenceType::String;
    std::set<std::string> _customValues;  // only user added values go here

   public:
    UserPreference();

    UserPreference(const std::string& name, const std::string& category, const std::string& description, UserPreferenceType type, size16 version = 1);
    UserPreference(const std::string& name, const std::string& category, const std::string& description, const std::string& value,
                   const std::vector<std::string>& domains, UserPreferenceType type, size16 version = 1);

    UserPreference(const UserPreference&) = default;
    UserPreference(UserPreference&&) noexcept = default;

    ~UserPreference() = default;

    void setSubcategory(const std::string& subcategory);

    void setCustomValues(const std::set<std::string>& values);

    const std::set<std::string>& customValues() const;

    const std::string& name() const;

    const std::string& description() const;

    const std::string& value() const;

    std::string value(const std::string& defaultVal) const;

    UserPreferenceType type() const;

    void setType(UserPreferenceType type);

    bool valueAsBoolean() const;

    int valueAsInt() const;

    double valueAsDouble() const;

    size16 version() const;

    const std::string& category() const;

    const std::string& subcategory() const;

    const std::set<std::string>& domains() const;

    void setDomains(const std::set<std::string>& set);

    void addDomain(const std::string& domain);

    void save(nlohmann::ordered_json& json) const;

    void load(const nlohmann::ordered_json& json);

    void setValue(const std::string& value);

    void setValue(const char* value);

    void setValue(bool value);

    void setCustomValue(const std::string& value);

    void setValue(int value);

    void setValue(double value);

    UserPreference& operator=(const UserPreference&) = default;
    UserPreference& operator=(UserPreference&&) noexcept = default;

    bool operator==(const UserPreference& other) const;

   private:
};

using UserPreferencePtr = std::shared_ptr<UserPreference>;

}  // namespace dtp

#endif

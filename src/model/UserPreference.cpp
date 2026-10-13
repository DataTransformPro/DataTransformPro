#include "UserPreference.h"

#include <spdlog/sinks/basic_file_sink.h>

#include "LoadException.h"
#include "io/Directory.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("UserPreference", LOG_FILE());

constexpr std::string_view NAME = "name";
constexpr std::string_view CATEGORY = "category";
constexpr std::string_view SUBCATEGORY = "subCategory";
constexpr std::string_view VERSION = "version";
constexpr std::string_view TYPE = "type";
constexpr std::string_view DESCRIPTION = "description";
constexpr std::string_view VALUE = "value";
constexpr std::string_view DOMAINS = "domains";
constexpr std::string_view CUSTOM_VALUES = "customValues";

constexpr std::string_view STRING_TYPE = "string";
constexpr std::string_view BOOLEAN_TYPE = "boolean";
constexpr std::string_view INTEGER_TYPE = "integer";
constexpr std::string_view REAL_TYPE = "real";
constexpr std::string_view FACTOR_TYPE = "factor";
constexpr std::string_view COLOUR_TYPE = "colour";
constexpr std::string_view FACTOR_CUSTOM_TYPE = "factorCustom";

UserPreferenceType stringToPreferenceType(const std::string& str) {
    if (str == STRING_TYPE) return UserPreferenceType::String;
    if (str == BOOLEAN_TYPE) return UserPreferenceType::Boolean;
    if (str == INTEGER_TYPE) return UserPreferenceType::Integer;
    if (str == REAL_TYPE) return UserPreferenceType::Real;
    if (str == FACTOR_TYPE) return UserPreferenceType::Factor;
    if (str == FACTOR_CUSTOM_TYPE) return UserPreferenceType::FactorCustom;
    if (str == COLOUR_TYPE) return UserPreferenceType::Colour;
    return UserPreferenceType::String;
}

std::string_view preferenceTypeToString(UserPreferenceType t) {
    if (t == UserPreferenceType::String) return STRING_TYPE;
    if (t == UserPreferenceType::Boolean) return BOOLEAN_TYPE;
    if (t == UserPreferenceType::Integer) return INTEGER_TYPE;
    if (t == UserPreferenceType::Real) return REAL_TYPE;
    if (t == UserPreferenceType::Factor) return FACTOR_TYPE;
    if (t == UserPreferenceType::FactorCustom) return FACTOR_CUSTOM_TYPE;
    if (t == UserPreferenceType::Colour) return COLOUR_TYPE;
    return STRING_TYPE;
}

UserPreference::UserPreference() : _name("name"), _description("description") {
}

UserPreference::UserPreference(const std::string& name, const std::string& category, const std::string& description, UserPreferenceType type, size16 version)
    : _name(name), _category(category), _description(description), _type(type), _version(version) {
}

UserPreference::UserPreference(const std::string& name, const std::string& category, const std::string& description, const std::string& value,
                               const std::vector<std::string>& domains, UserPreferenceType type, size16 version)
    : _name(name), _category(category), _description(description), _value(value), _type(type), _version(version) {
    _domains.insert(domains.begin(), domains.end());
}

UserPreference::UserPreference(const UserPreference& other)
    : _version(other._version),
      _name(other._name),
      _description(other._description),
      _value(other._value),
      _category(other._category),
      _subcategory(other._subcategory),
      _domains(other._domains),
      _type(other._type),
      _customValues(other._customValues) {
}

UserPreference::UserPreference(UserPreference&& other) noexcept
    : _version(other._version),
      _name(std::move(other._name)),
      _category(std::move(other._category)),
      _subcategory(std::move(other._subcategory)),
      _description(std::move(other._description)),
      _value(std::move(other._value)),
      _type(other._type),
      _domains(std::move(other._domains)),
      _customValues(std::move(other._customValues)) {
}

UserPreference& UserPreference::operator=(const UserPreference& other) {
    if (this != &other) {
        _version = other._version;
        _name = other._name;
        _category = other._category;
        _subcategory = other._subcategory;
        _description = other._description;
        _value = other._value;
        _type = other._type;
        _domains = other._domains;
        _customValues = other._customValues;
    }
    return *this;
}

UserPreference& UserPreference::operator=(UserPreference&& other) noexcept {
    if (this != &other) {
        _version = other._version;
        _name = std::move(other._name);
        _category = std::move(other._category);
        _subcategory = std::move(other._subcategory);
        _description = std::move(other._description);
        _value = std::move(other._value);
        _type = other._type;
        _domains = std::move(other._domains);
        _customValues = std::move(other._customValues);
    }
    return *this;
}

bool UserPreference::operator==(const UserPreference& other) const {
    return _version == other._version && _type == other._type && _name == other._name && _category == other._category && _subcategory == other._subcategory &&
           _description == other._description && _value == other._value && _domains == other._domains && _customValues == other._customValues;
}

void UserPreference::setSubcategory(const std::string& subcategory) {
    _subcategory = subcategory;
}

void UserPreference::setCustomValues(const std::set<std::string>& values) {
    _customValues = values;
}

const std::set<std::string>& UserPreference::customValues() const {
    return _customValues;
}

const std::string& UserPreference::name() const {
    return _name;
}

const std::string& UserPreference::description() const {
    return _description;
}

const std::string& UserPreference::value() const {
    return _value;
}

std::string UserPreference::value(const std::string& defaultVal) const {
    return _value.empty() ? defaultVal : _value;
}

UserPreferenceType UserPreference::type() const {
    return _type;
}

void UserPreference::setType(UserPreferenceType type) {
    _type = type;
}

size16 UserPreference::version() const {
    return _version;
}

const std::string& UserPreference::category() const {
    return _category;
}

const std::string& UserPreference::subcategory() const {
    return _subcategory;
}

const std::set<std::string>& UserPreference::domains() const {
    return _domains;
}

void UserPreference::setDomains(const std::set<std::string>& set) {
    _domains = set;
}

void UserPreference::addDomain(const std::string& domain) {
    _domains.insert(domain);
}

void UserPreference::save(nlohmann::ordered_json& json) const {
    json[NAME] = _name;
    json[CATEGORY] = _category;
    json[SUBCATEGORY] = _subcategory;
    json[VERSION] = _version;
    json[DESCRIPTION] = _description;
    json[TYPE] = preferenceTypeToString(_type);
    json[VALUE] = _value;

    nlohmann::ordered_json domainsJson = nlohmann::json::array();
    for (auto& domain : _domains) {
        domainsJson.push_back(domain);
    }
    json[DOMAINS] = domainsJson;

    nlohmann::ordered_json valuesJson = nlohmann::json::array();

    for (auto& val : _customValues) {
        valuesJson.push_back(val);
    }
    json[CUSTOM_VALUES] = valuesJson;
}

void UserPreference::load(const nlohmann::ordered_json& json) {
    try {
        // required keys - at() throws on a missing key rather than inserting null
        _name = json.at(NAME).get<std::string>();
        _category = json.at(CATEGORY).get<std::string>();
        _type = stringToPreferenceType(json.at(TYPE).get<std::string>());
        _value = json.at(VALUE).get<std::string>();

        // optional keys - may be absent in older preference files
        _subcategory = json.value(SUBCATEGORY, std::string());
        _version = json.value(VERSION, _version);
        _description = json.value(DESCRIPTION, std::string());

        if (const auto it = json.find(DOMAINS); it != json.end()) {
            for (const auto& domainJson : *it) {
                _domains.insert(domainJson.get<std::string>());
            }
        }

        // custom values
        if (const auto it = json.find(CUSTOM_VALUES); it != json.end()) {
            for (const auto& valueJson : *it) {
                _customValues.insert(valueJson.get<std::string>());
            }
        }
    } catch (std::exception& e) {
        logger->error("Failed to load user preference from json: {}", e.what());
        throw LoadException(e.what());
    }
}

void UserPreference::setCustomValue(const std::string& value) {
    _customValues.insert(value);
}

void UserPreference::setValue(const std::string& value) {
    _value = value;
}

void UserPreference::setValue(const char* value) {
    _value = value;
}

void UserPreference::setValue(bool value) {
    _value = value ? "true" : "false";
}

void UserPreference::setValue(int value) {
    _value = std::to_string(value);
}

void UserPreference::setValue(double value) {
    // std::to_string(double) formats with a fixed 6 decimal digits, so loses precision when converted back to double
    _value = std::format("{:.17g}", value);
}

bool UserPreference::valueAsBoolean() const {
    return _value == "true";
}

int UserPreference::valueAsInt() const {
    try {
        return std::stoi(_value);
    } catch (std::exception& e) {
        logger->error("Failed to convert preference {} value {} to int: [{}]", _name, _value, e.what());
        return 0;
    }
}

double UserPreference::valueAsDouble() const {
    try {
        return std::stod(_value);
    } catch (std::exception& e) {
        logger->error("Failed to convert preference {} value {} to double: [{}]", _name, _value, e.what());
        return 0;
    }
}

}  // namespace dtp

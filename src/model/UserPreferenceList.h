#ifndef DTP_USERPREFERENCELIST_H
#define DTP_USERPREFERENCELIST_H
#include "UserPreference.h"
#include <filesystem>

namespace dtp {

enum class Merge { LOCAL_OVERRIDES, GLOBAL_OVERRIDES };

/**
 * ?? still relevant any edits done externally is on copies, so need to be added back to vector when user selects save
 * Options:
 *   Merge global with local prefs - local override
 *   Merge global with local prefs - global override
 */
class UserPreferenceList {
    size16 _version = 1;
    std::vector<UserPreferencePtr> _preferences;
    std::set<std::string> _domains;

   public:
    UserPreferenceList() = default;

    ~UserPreferenceList() = default;

    const std::vector<UserPreferencePtr>& preferences() const;

    size32 size() const;

    void merge(const UserPreferenceList& global, Merge mode);

    std::set<std::string> categories() const;

    const std::set<std::string>& domains() const;

    std::vector<UserPreferencePtr> domain(const std::string& domain) const;

    std::vector<UserPreferencePtr> category(const std::string& category) const;

    std::vector<UserPreferencePtr> preference(const std::string& name) const;

    UserPreferencePtr preference(const std::string& category, const std::string& name) const;

    void addPreference(UserPreferencePtr pref);

    void updatePreference(UserPreferencePtr pref);

    UserPreferencePtr findPreference(const UserPreferencePtr& match) const;

    void updatePreference(const std::string& category, const std::string& name, const std::string& value);

    void load(const std::filesystem::path& conf);

    // throws SaveException if the file cannot be written
    void save(const std::filesystem::path& conf) const;

    UserPreferenceList(const UserPreferenceList&) = delete;

    UserPreferenceList(UserPreferenceList&&) = delete;

    UserPreferenceList& operator=(const UserPreferenceList&) = delete;

    UserPreferenceList& operator=(UserPreferenceList&&) = delete;

   private:
    void registerDomains(const UserPreferencePtr& pref);
    void createDefaultPreferences();
    void checkVersion(const nlohmann::ordered_json& jsonObj) const;
    void mergeLocalOverride(const UserPreferenceList& global);
    void mergeGlobalOverride(const UserPreferenceList& global);
};

using UserPreferenceListPtr = std::shared_ptr<UserPreferenceList>;

}  // namespace dtp

#endif

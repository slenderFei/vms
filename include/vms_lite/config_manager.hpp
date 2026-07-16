#pragma once

#include <optional>
#include <string>
#include <unordered_map>

namespace vms_lite {

class ConfigManager {
public:
    bool load(const std::string& path);

    std::string getString(const std::string& key, const std::string& default_value) const;
    int getInt(const std::string& key, int default_value) const;
    bool getBool(const std::string& key, bool default_value) const;

    const std::string& path() const noexcept { return path_; }

private:
    std::optional<std::string> getRaw(const std::string& key) const;
    void setDefaults();

    std::unordered_map<std::string, std::string> values_;
    std::string path_;
};

}  // namespace vms_lite

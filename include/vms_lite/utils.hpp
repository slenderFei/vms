#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace vms_lite {

std::string trim(std::string_view value);
std::string toLower(std::string_view value);
std::vector<std::string> split(std::string_view value, char delimiter);
std::string jsonEscape(std::string_view value);
std::string urlDecode(std::string_view value);
std::int64_t unixTime();
std::string makeRandomToken(std::size_t bytes);
std::string sanitizeStreamId(std::string_view value);
bool ensureParentDirectory(const std::string& file_path);
std::string readTextFile(const std::string& path);

void logInfo(const std::string& message);
void logWarn(const std::string& message);
void logError(const std::string& message);

}  // namespace vms_lite

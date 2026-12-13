#pragma once
#include <filesystem>
#include <string>

namespace ApplicationPaths {
std::filesystem::path GetConfigDirectory();
std::filesystem::path GetConfigPath();
std::filesystem::path GetDataDirectory();
std::filesystem::path GetDatabasesDirectory();
std::filesystem::path GetStateDirectory();
std::filesystem::path GetLogsDirectory();
std::filesystem::path GetCacheDirectory();
void CreateDirectories();
std::filesystem::path FromUtf8(const std::string& Value);
std::string ToUtf8(const std::filesystem::path& Value);
std::filesystem::path ResolveDatabasePath(const std::string& Value);
}

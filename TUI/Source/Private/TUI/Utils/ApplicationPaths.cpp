#include "TUI/Utils/ApplicationPaths.h"
#include <cstdlib>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#else
#include <pwd.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;
namespace {
#ifdef _WIN32
fs::path LocalRoot()
{
 PWSTR Raw = nullptr;
 const HRESULT Result = SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_DEFAULT, nullptr, &Raw);
 if (FAILED(Result)) {
  CoTaskMemFree(Raw);
  throw std::runtime_error("Cannot resolve Windows LocalAppData folder");
 }
 fs::path Root;
 try { Root = fs::path(Raw); } catch (...) { CoTaskMemFree(Raw); throw; }
 CoTaskMemFree(Raw);
 return Root / L"LazyTODO";
}
#else
fs::path Home()
{
 if (const auto* Value = std::getenv("HOME"); Value && *Value && fs::path(Value).is_absolute()) return Value;
 if (const auto* Entry = getpwuid(getuid()); Entry && Entry->pw_dir && fs::path(Entry->pw_dir).is_absolute()) return Entry->pw_dir;
 throw std::runtime_error("Cannot resolve home directory");
}
fs::path Xdg(const char* Name, const fs::path& Fallback)
{
 if (const auto* Value = std::getenv(Name); Value && *Value && fs::path(Value).is_absolute()) return fs::path(Value) / "lazytodo";
 return Home() / Fallback / "lazytodo";
}
#endif
}
namespace ApplicationPaths {
fs::path FromUtf8(const std::string& Value) { return fs::path(std::u8string(Value.begin(), Value.end())); }
std::string ToUtf8(const fs::path& Value)
{
 const auto Text = Value.u8string();
 return std::string(Text.begin(), Text.end());
}
fs::path GetConfigDirectory()
{
#ifdef _WIN32
 return LocalRoot();
#else
 return Xdg("XDG_CONFIG_HOME", ".config");
#endif
}
fs::path GetConfigPath() { return GetConfigDirectory() / "config.json"; }
fs::path GetDataDirectory()
{
#ifdef _WIN32
 return LocalRoot() / "data";
#else
 return Xdg("XDG_DATA_HOME", ".local/share");
#endif
}
fs::path GetDatabasesDirectory() { return GetDataDirectory() / "databases"; }
fs::path GetStateDirectory()
{
#ifdef _WIN32
 return LocalRoot() / "state";
#else
 return Xdg("XDG_STATE_HOME", ".local/state");
#endif
}
fs::path GetLogsDirectory()
{
#ifdef _WIN32
 return LocalRoot() / "logs";
#else
 return GetStateDirectory() / "logs";
#endif
}
fs::path GetCacheDirectory()
{
#ifdef _WIN32
 return LocalRoot() / "cache";
#else
 return Xdg("XDG_CACHE_HOME", ".cache");
#endif
}
void CreateDirectories()
{
 for (const auto& Directory : {GetConfigDirectory(), GetDatabasesDirectory(), GetStateDirectory(), GetLogsDirectory(), GetCacheDirectory()}) fs::create_directories(Directory);
}
fs::path ResolveDatabasePath(const std::string& Value)
{
 auto Path = Value.empty() ? GetDatabasesDirectory() / "LazyTODO.db" : FromUtf8(Value);
 if (Path.is_relative()) Path = GetDatabasesDirectory() / Path;
 if (std::filesystem::is_directory(Path) || Path.filename().empty()) Path /= "LazyTODO.db";
 return Path.lexically_normal();
}
}

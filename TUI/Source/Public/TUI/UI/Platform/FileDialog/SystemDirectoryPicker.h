#pragma once

#include <optional>
#include <string>

class CSystemDirectoryPicker {
public:
	static std::optional<std::string> PickDirectory(const std::string& InitialDirectory = {});
	static std::optional<std::string> PickDatabaseFile(const std::string& InitialPath = {});
	static std::optional<std::string> PickJsonFile(const std::string& InitialPath = {});
	static std::optional<std::string> SaveJsonFile(const std::string& InitialPath = {});
};

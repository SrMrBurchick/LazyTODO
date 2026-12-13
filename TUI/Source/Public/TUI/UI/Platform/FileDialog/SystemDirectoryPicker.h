#pragma once

#include <optional>
#include <string>

class CSystemDirectoryPicker {
public:
	static std::optional<std::string> PickDirectory(const std::string& InitialDirectory = {});
};

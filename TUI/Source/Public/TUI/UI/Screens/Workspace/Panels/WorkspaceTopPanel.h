#pragma once

#include <string>
#include "ftxui/dom/elements.hpp"

class CWorkspaceTopPanel {
public:
	void SetDatabase(std::string Name, std::string Type, std::string Synchronization);
	void SetPath(std::string NewPath);
	ftxui::Element Render() const;

private:
	std::string DatabaseName = "LazyTODO";
	std::string DatabaseType = "---";
	std::string SynchronizationState = "---";
	std::string Path = "Home";
};

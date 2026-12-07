#pragma once

#include <string>
#include "ftxui/dom/elements.hpp"
class CWorkspaceViewModel;

class CWorkspaceTopPanel {
public:
	void SetDatabase(std::string Name, std::string Type, std::string Synchronization);
	void SetPath(std::string NewPath);
	void BindToSource(const CWorkspaceViewModel* Source);
	void UnbindFromSource() { Source = nullptr; }
	ftxui::Element Render() const;

private:
	std::string DatabaseName = "LazyTODO";
	std::string DatabaseType = "---";
	std::string SynchronizationState = "---";
	std::string Path = "Home";

	const CWorkspaceViewModel* Source = nullptr;
};

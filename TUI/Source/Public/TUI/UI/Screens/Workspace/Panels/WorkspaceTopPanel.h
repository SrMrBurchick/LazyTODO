#pragma once

#include <string>
#include "ftxui/dom/elements.hpp"
class CWorkspaceViewModel;
class CSavingComponentViewModel;

class CWorkspaceTopPanel {
public:
	void SetDatabase(std::string Name, std::string Type, std::string Synchronization);
	void SetPath(std::string NewPath);
	// Both ViewModels must outlive the binding.
	void BindToSource(CWorkspaceViewModel* Source, CSavingComponentViewModel* SavingSource);
	void UnbindFromSource() { Source = nullptr; SavingSource = nullptr; }
	ftxui::Element Render() const;

private:
	std::string DatabaseName = "LazyTODO";
	std::string DatabaseType = "---";
	std::string SynchronizationState = "---";
	std::string Path = "Home";

	const CWorkspaceViewModel* Source = nullptr;
	const CSavingComponentViewModel* SavingSource = nullptr;
};

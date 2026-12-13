#include "TUI/UI/PopUps/Connection/Views/LocalConnectionView.h"
#include "TUI/UI/Platform/FileDialog/SystemDirectoryPicker.h"
#include <utility>

CLocalConnectionView::CLocalConnectionView(const std::string& InitialPath)
	: DatabaseInput({
		.Label = "Database:",
		.Items = {DatabaseTypeToString(EDatabaseType::SQLite)},
		.LabelWidth = 12
	}),
	  PathInput({
		.Label = "Path:",
		.Placeholder = "SQLite database file",
		.LabelWidth = 12,
		.OnSubmitted = [this](const std::string& Path) {
			if (auto Chosen = CSystemDirectoryPicker::PickDirectory(Path)) {
				PathInput.SetValue(std::move(*Chosen));
			}
		}
	})
{
	PathInput.SetValue(InitialPath);
}

ftxui::Components CLocalConnectionView::GetComponents() const
{
	return {DatabaseInput.GetComponent(), PathInput.GetComponent()};
}

EDatabaseType CLocalConnectionView::GetDatabaseType() const
{
	return DatabaseInput.GetSelectedIndex() == 0 ? EDatabaseType::SQLite : EDatabaseType::Unknown;
}

const std::string& CLocalConnectionView::GetPath() const
{
	return PathInput.GetValue();
}

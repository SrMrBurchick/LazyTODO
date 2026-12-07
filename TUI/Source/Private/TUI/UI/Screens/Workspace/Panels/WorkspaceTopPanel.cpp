#include "TUI/UI/Screens/Workspace/Panels/WorkspaceTopPanel.h"
#include <utility>

void CWorkspaceTopPanel::SetDatabase(std::string Name, std::string Type, std::string Synchronization)
{
	DatabaseName = std::move(Name);
	DatabaseType = std::move(Type);
	SynchronizationState = std::move(Synchronization);
}

void CWorkspaceTopPanel::SetPath(std::string NewPath)
{
	Path = std::move(NewPath);
}

ftxui::Element CWorkspaceTopPanel::Render() const
{
	using namespace ftxui;
	return hbox({
		text("~/" + DatabaseName + " > " + Path) | xflex,
		text(" DB " + DatabaseType + "   SYNC " + SynchronizationState) | dim | xflex_shrink
	});
}

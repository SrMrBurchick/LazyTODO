#include "TUI/UI/Screens/Workspace/Panels/WorkspaceTopPanel.h"
#include "TUI/UI/Style/Theme.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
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


void CWorkspaceTopPanel::BindToSource(const CWorkspaceViewModel* NewSource)
{
	Source = NewSource;
}

ftxui::Element CWorkspaceTopPanel::Render() const
{
	using namespace ftxui;
	const auto DisplayPath = Source ? Source->Name.GetData() : Path;
	const auto DisplayType = Source ? Source->DatabaseType.GetData() : DatabaseType;
	const auto DisplaySync = Source ? Source->SynchronizationState.GetData() : SynchronizationState;
	return hbox({
		hbox({
			text("~/" + DatabaseName) | xflex_shrink,
			TUITheme::Muted(text(" > ")),
			text(DisplayPath) | xflex
		}) | color(TUITheme::TEXT_PRIMARY) | xflex,
		hbox({
			TUITheme::Muted(text(" DB ")),
			text(DisplayType) | color(TUITheme::ACCENT_PRIMARY) | xflex_shrink,
			TUITheme::Muted(text("   SYNC ")),
			text(DisplaySync) | color(TUITheme::ACCENT_PRIMARY) | xflex_shrink
		}) | xflex_shrink
	}) | bgcolor(TUITheme::BG_PANEL);
}

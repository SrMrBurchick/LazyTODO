#include "TUI/UI/Screens/Workspace/Panels/WorkspaceTopPanel.h"
#include "TUI/UI/Style/Theme.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "Core/UI/ViewModel/Components/SavingComponentViewModel.h"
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


void CWorkspaceTopPanel::BindToSource(CWorkspaceViewModel* NewSource, CSavingComponentViewModel* NewSavingSource)
{
	Source = NewSource;
	SavingSource = NewSavingSource;
}

ftxui::Element CWorkspaceTopPanel::Render() const
{
	using namespace ftxui;
	const auto DisplayPath = Source ? Source->Name.GetData() : Path;
	const auto DisplayType = Source ? Source->DatabaseType.GetData() : DatabaseType;
	const bool bHasSavingSource = SavingSource && SavingSource->HasSource();
	const bool bHasUnsaved = bHasSavingSource && SavingSource->bHasUnsaved.GetData();
	return hbox({
		hbox({
			text("~/" + DatabaseName) | xflex_shrink,
			TUITheme::Muted(text(" > ")),
			text(DisplayPath) | xflex
		}) | color(TUITheme::TEXT_PRIMARY) | xflex,
		hbox({
			TUITheme::Muted(text(" DB ")),
			text(DisplayType) | color(TUITheme::ACCENT_PRIMARY) | xflex_shrink,
			text("   "),
			text(bHasSavingSource ? (bHasUnsaved ? "● Unsaved changes" : "● Saved") : "● ---")
				| color(!bHasSavingSource ? TUITheme::TEXT_MUTED
					: bHasUnsaved ? TUITheme::STATUS_ACTIVE : TUITheme::STATUS_COMPLETED) | xflex_shrink
		}) | xflex_shrink
	}) | bgcolor(TUITheme::BG_PANEL);
}

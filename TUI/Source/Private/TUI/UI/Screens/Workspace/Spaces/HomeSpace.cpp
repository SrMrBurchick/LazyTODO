#include "TUI/UI/Screens/Workspace/Spaces/HomeSpace.h"
#include "TUI/UI/Style/Icons.h"
#include "ftxui/component/component.hpp"

CHomeSpace::CHomeSpace()
	: ListView(ftxui::Make<TListView<EWorkspaceContentRoot>>())
{
	ListView->SetItems({
		{EWorkspaceContentRoot::Home},
		{EWorkspaceContentRoot::Projects},
		{EWorkspaceContentRoot::StandaloneTasks},
		{EWorkspaceContentRoot::Scheduled}
	});
	ListView->SetRenderer([](const auto& Item, const SViewState& State) {
		using namespace ftxui;
		auto Icon = TUIIcons::Home;
		auto IconColor = TUITheme::TEXT_PRIMARY;
		if (Item.Data == EWorkspaceContentRoot::Projects) {
			Icon = TUIIcons::Project;
			IconColor = TUITheme::ACCENT_PRIMARY;
		} else if (Item.Data == EWorkspaceContentRoot::StandaloneTasks) {
			Icon = TUIIcons::StandaloneTask;
			IconColor = TUITheme::STATUS_ACTIVE;
		} else if (Item.Data == EWorkspaceContentRoot::Scheduled) {
			Icon = TUIIcons::Scheduled;
			IconColor = TUITheme::ACCENT_PRIMARY;
		}
		auto Row = hbox({text(State.bSelected ? "> " : "  "), TUIIcons::Column(Icon, IconColor),
			text(GetRootLabel(Item.Data)) | xflex});
		return TUITheme::ListRow(std::move(Row), State.bSelected, State.bFocused);
	});
	ListView->OnSelectionChanged = [this](const auto&) {
		if (OnSelectionChanged) {
			OnSelectionChanged(GetSelectedRoot());
		}
	};
	Add(ListView);
}

EWorkspaceContentRoot CHomeSpace::GetSelectedRoot() const
{
	return ListView->GetSelectedItem()->Data;
}

void CHomeSpace::Refresh()
{
}

const char* CHomeSpace::GetRootLabel(EWorkspaceContentRoot Root)
{
	switch (Root) {
	case EWorkspaceContentRoot::Projects:
		return "Projects";
	case EWorkspaceContentRoot::StandaloneTasks:
		return "StandaloneTasks";
	case EWorkspaceContentRoot::Scheduled:
		return "Scheduled";
	default:
		return "Home";
	}
}

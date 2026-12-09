#include "TUI/UI/Screens/Workspace/Spaces/HomeSpace.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"

CHomeSpace::CHomeSpace()
	: ListView(ftxui::Make<TListView<EWorkspaceContentRoot>>())
{
	ListView->SetItems({
		{EWorkspaceContentRoot::Home},
		{EWorkspaceContentRoot::Projects},
		{EWorkspaceContentRoot::StandaloneTasks}
	});
	ListView->SetRenderer([](const auto& Item, const SViewState& State) {
		using namespace ftxui;
		auto Row = text(std::string(State.bSelected ? "> " : "  ") + GetRootLabel(Item.Data));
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
	default:
		return "Home";
	}
}

#include "TUI/UI/Screens/Workspace/Spaces/ContentSpace.h"
#include "ftxui/component/component.hpp"

CContentSpace::CContentSpace()
	: ListView(ftxui::Make<CWorkspaceListView>())
{
	Add(ListView);
}

void CContentSpace::BindToSource(CWorkspaceViewModel* Source)
{
	ListView->BindToSource(Source);
}

void CContentSpace::UnbindFromSource()
{
	ListView->UnbindFromSource();
}

void CContentSpace::SetRoot(EWorkspaceContentRoot Root)
{
	ListView->SetRoot(Root);
}


void CContentSpace::Refresh()
{
	ListView->Refresh();
}

const SWorkspaceListEntry* CContentSpace::GetSelectedItem() const
{
	return ListView->GetSelectedItem();
}

std::optional<SWorkspaceEntityContext> CContentSpace::GetSelectedEntityContext() const
{
	return ListView->GetSelectedEntityContext();
}

SWorkspaceNavigationContext CContentSpace::GetNavigationContext() const
{
	return ListView->GetNavigationContext();
}

std::string CContentSpace::GetScopePath() const
{
	return ListView->GetScopePath();
}

bool CContentSpace::OnEvent(ftxui::Event Input)
{
	if (!ComponentBase::OnEvent(Input)) {
		return false;
	}
	if (OnSelectionChanged) {
		OnSelectionChanged();
	}
	return true;
}

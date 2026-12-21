#include "TUI/UI/Screens/Workspace/Spaces/ContentSpace.h"
#include "TUI/UI/Views/ScheduledTasksView.h"
#include "ftxui/component/component.hpp"

CContentSpace::CContentSpace()
	: ListView(ftxui::Make<CWorkspaceListView>()),
	  ScheduledView(ftxui::Make<CScheduledTasksView>())
{
	Add(ftxui::Container::Tab({ListView, ScheduledView}, &ActiveView));
}

void CContentSpace::BindToSource(CWorkspaceViewModel* Source)
{
	ListView->BindToSource(Source);
	// CWorkspaceViewModel currently exposes only Projects and StandaloneTasks.
	// Populate ScheduledView here when scheduled ViewModels are available.
	ScheduledView->SetItems({});
}

void CContentSpace::UnbindFromSource()
{
	ListView->UnbindFromSource();
	ScheduledView->SetItems({});
}

void CContentSpace::SetRoot(EWorkspaceContentRoot Root)
{
	ActiveView = Root == EWorkspaceContentRoot::Scheduled ? Scheduled : Ordinary;
	ListView->SetRoot(Root);
}


void CContentSpace::Refresh()
{
	ListView->Refresh();
}

const SScheduledTaskListEntry* CContentSpace::GetScheduledItem() const
{
	return IsScheduled() ? ScheduledView->GetSelectedItem() : nullptr;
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

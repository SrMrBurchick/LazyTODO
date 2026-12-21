#include "TUI/UI/Screens/Workspace/WorkspaceScreen.h"
#include "TUI/UI/Screens/Workspace/Spaces/ContentSpace.h"
#include "TUI/UI/Screens/Workspace/Spaces/HomeSpace.h"
#include "TUI/UI/Screens/Workspace/Spaces/InspectorSpace.h"
#include "TUI/UI/Style/Theme.h"
#include "TUI/UI/PopUps/Views/MoveEntityConfirmationPopUpView.h"
#include "ftxui/component/component.hpp"
#include "ftxui/screen/terminal.hpp"
#include "ftxui/screen/string.hpp"
#include <algorithm>
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"

namespace {

std::optional<int> GetModelId(const std::shared_ptr<CEntityViewModel>& Model)
{
	const auto Source = Model ? Model->GetSource().lock() : nullptr;
	return Source ? std::optional(Source->Id) : std::nullopt;
}

SInspectorRelationshipData BuildInspectorRelationships(const CWorkspaceViewModel& Workspace,
	const SWorkspaceNavigationContext& Navigation)
{
	SInspectorRelationshipData Data;
	Data.ProjectId = GetModelId(Navigation.Project.lock());
	Data.ParentTaskId = GetModelId(Navigation.ParentTask.lock());
	auto AppendTasks = [&Data](const auto& Tasks, std::optional<int> ProjectId) {
		for (const auto& Task : Tasks) {
			if (const auto Id = GetModelId(Task)) {
				Data.Tasks.push_back({*Id, Task->Title.GetData(), ProjectId});
			}
		}
	};
	for (const auto& Project : Workspace.Projects) {
		if (const auto Id = GetModelId(Project)) {
			Data.Projects.push_back({*Id, Project->Title.GetData()});
			AppendTasks(Project->Tasks, Id);
		}
	}
	AppendTasks(Workspace.StandaloneTasks, std::nullopt);
	return Data;
}

}

CWorkspaceScreen::CWorkspaceScreen()
	: Home(ftxui::Make<CHomeSpace>()),
	  Content(ftxui::Make<CContentSpace>()),
	  Inspector(ftxui::Make<CInspectorSpace>())
{
	Add(Home);
	Add(Content);
	Add(Inspector);

	Home->OnSelectionChanged = [this](EWorkspaceContentRoot Root) {
		Content->SetRoot(Root);
		UpdateInspector();
	};
	Content->OnSelectionChanged = [this] {
		UpdateInspector();
	};
	Inspector->OnContentChanged = [this] {
		if (OnWorkspaceChanged) {
			OnWorkspaceChanged();
		}
	};
	Inspector->OnMoveRequested = [this](SMoveEntityInfo Info) {
		if (OnMoveRequested) OnMoveRequested(std::move(Info));
	};
}

void CWorkspaceScreen::BindToSource(CWorkspaceViewModel* Source, CSavingComponentViewModel* SavingSource)
{
	Workspace = Source;
	Content->BindToSource(Source);
	TopPanel.BindToSource(Source, SavingSource);
	UpdateInspector();
}

void CWorkspaceScreen::Refresh()
{
	Home->Refresh();
	Content->Refresh();
	UpdateInspector();
	Inspector->Refresh();
}

void CWorkspaceScreen::UnbindFromSource()
{
	Workspace = nullptr;
	Content->UnbindFromSource();
	TopPanel.UnbindFromSource();
	UpdateInspector();
}

void CWorkspaceScreen::UpdateInspector()
{
	const std::string Root = Home->GetRootLabel(Home->GetSelectedRoot());
	const auto Scope = Content->GetScopePath();
	TopPanel.SetPath(Scope.empty() ? Root : Root + " > " + Scope);
	if (Content->IsScheduled()) {
		Inspector->SetScheduledItem(Content->GetScheduledItem());
		return;
	}
	const auto* Selected = Content->GetSelectedItem();
	Inspector->SetItem(Selected, Scope.empty() ? Root : Root + " / " + Scope,
		Workspace && Selected ? BuildInspectorRelationships(*Workspace, Content->GetNavigationContext())
		                     : SInspectorRelationshipData{});
}

ftxui::Element CWorkspaceScreen::OnRender()
{
	using namespace ftxui;

	const char* Navigation = "";
	if (ActiveSpace == EWorkspaceSpace::Home) {
		Navigation = Content->IsScheduled() ? "j/k category  [ ] tabs in Content  " : "j/k choose category   ";
	} else if (ActiveSpace == EWorkspaceSpace::Content) {
		Navigation = Content->IsScheduled() ? "[ ] tabs  j/k move  " : "j/k move  Enter/l open  h back  d delete  ";
	} else if (ActiveSpace == EWorkspaceSpace::Inspector) {
		Navigation = "↑/↓ fields   ";
	}

	const int TerminalWidth = Terminal::Size().dimx;
	// Allow for both borders, the selection marker and the icon without crowding Content.
	const int SpacesWidth = string_width(CHomeSpace::GetRootLabel(EWorkspaceContentRoot::StandaloneTasks)) + 6;
	const int HomeWidth = std::clamp(SpacesWidth, TerminalWidth / 7, TerminalWidth / 4);
	const int InspectorWidth = TerminalWidth / 3;
	const int ContentWidth = TerminalWidth - HomeWidth - InspectorWidth;

	return vbox({
		TopPanel.Render(),
		hbox({
			Home->Render() | size(WIDTH, EQUAL, HomeWidth),
			Content->Render() | size(WIDTH, EQUAL, ContentWidth),
			Inspector->Render() | size(WIDTH, EQUAL, InspectorWidth)
		}) | flex,
		Content->IsScheduled()
			? BottomPanel.Render(Navigation, "Tab switch  Ctrl+S Save  Esc overview  q quit")
			: BottomPanel.Render(Navigation)
	}) | bgcolor(TUITheme::APP_BG) | color(TUITheme::TEXT_PRIMARY);
}

bool CWorkspaceScreen::OnEvent(ftxui::Event Input)
{
	using ftxui::Event;

	if (!Focused()) {
		return false;
	}
	if (Input != Event::Tab && Input != Event::TabReverse && DispatchInspectorInput(Input)) {
		return true;
	}
	if (Input == Event::Character('p') && OnNewConnectionRequested) {
		OnNewConnectionRequested();
		return true;
	}
	if (Input == Event::CtrlE && OnExportProjectsRequested) {
		std::optional<int> ProjectId;
		if (const auto* Item = Content->GetSelectedItem()) {
			if (const auto* Project = std::get_if<std::weak_ptr<CProjectViewModel>>(&Item->ViewModel)) {
				ProjectId = GetModelId(Project->lock());
			}
		}
		OnExportProjectsRequested(ProjectId);
		return true;
	}
	if (Input == Event::CtrlO && OnImportProjectsRequested) {
		OnImportProjectsRequested();
		return true;
	}
	if (Content->IsScheduled() && (Input == Event::Character('n') || Input == Event::CtrlN || Input == Event::Character('d'))) {
		return true;
	}
	if (Input == Event::CtrlN && OnCreateEntityRequested) {
		OnCreateEntityRequested();
		return true;
	}
	if (Input == Event::Character('n') && OnContextCreateEntityRequested) {
		OnContextCreateEntityRequested(Content->GetNavigationContext());
		return true;
	}
	if (ActiveSpace == EWorkspaceSpace::Content && Input == Event::Character('d')) {
		if (OnDeleteRequested) {
			if (const auto Selection = Content->GetSelectedEntityContext()) {
				OnDeleteRequested(*Selection);
			}
		}
		return true;
	}
	const bool bForward = Input == Event::Tab || Input == Event::ArrowRight;
	const bool bBackward = Input == Event::TabReverse || Input == Event::ArrowLeft;
	if (bForward || bBackward) {
		const int Count = static_cast<int>(ChildCount());
		const int Step = bForward ? 1 : Count - 1;
		ActiveSpace = static_cast<EWorkspaceSpace>((static_cast<int>(ActiveSpace) + Step) % Count);
		return true;
	}
	return ActiveSpace != EWorkspaceSpace::Inspector && ActiveChild()->OnEvent(Input);
}

bool CWorkspaceScreen::DispatchInspectorInput(ftxui::Event Input)
{
	return ActiveSpace == EWorkspaceSpace::Inspector && Focused() && ActiveChild()->OnEvent(Input);
}

ftxui::Component CWorkspaceScreen::ActiveChild()
{
	return ChildAt(static_cast<std::size_t>(ActiveSpace));
}

#include "TUI/UI/Screens/Workspace/WorkspaceScreen.h"
#include "TUI/UI/Screens/Workspace/Spaces/ContentSpace.h"
#include "TUI/UI/Screens/Workspace/Spaces/HomeSpace.h"
#include "TUI/UI/Screens/Workspace/Spaces/InspectorSpace.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include "ftxui/screen/terminal.hpp"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"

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
	Content->OnSelectionChanged = [this] { UpdateInspector(); };
}

void CWorkspaceScreen::BindToSource(CWorkspaceViewModel* Source)
{
	Content->BindToSource(Source);
	TopPanel.BindToSource(Source);
	UpdateInspector();
}


void CWorkspaceScreen::Refresh()
{
	Home->Refresh();
	Content->Refresh();
	Inspector->Refresh();
}

void CWorkspaceScreen::UnbindFromSource()
{
	Content->UnbindFromSource();
	TopPanel.UnbindFromSource();
	UpdateInspector();
}

void CWorkspaceScreen::UpdateInspector()
{
	const std::string Root = Home->GetRootLabel(Home->GetSelectedRoot());
	const auto Scope = Content->GetScopePath();
	TopPanel.SetPath(Scope.empty() ? Root : Root + " > " + Scope);
	Inspector->SetItem(Content->GetSelectedItem(), Scope.empty() ? Root : Root + " / " + Scope);
}

ftxui::Element CWorkspaceScreen::OnRender()
{
	using namespace ftxui;

	const char* Navigation = "";
	if (ActiveSpace == EWorkspaceSpace::Home) {
		Navigation = "j/k choose category   ";
	} else if (ActiveSpace == EWorkspaceSpace::Content) {
		Navigation = "j/k navigate   Enter/l open   h back   d delete   ";
	}

	const int TerminalWidth = Terminal::Size().dimx;
	const int HomeWidth = TerminalWidth / 5;
	const int InspectorWidth = TerminalWidth / 4;
	const int ContentWidth = TerminalWidth - HomeWidth - InspectorWidth;

	return vbox({
		TopPanel.Render(),
		hbox({
			Home->Render() | size(WIDTH, EQUAL, HomeWidth),
			Content->Render() | size(WIDTH, EQUAL, ContentWidth),
			Inspector->Render() | size(WIDTH, EQUAL, InspectorWidth)
		}) | flex,
		BottomPanel.Render(Navigation)
	}) | bgcolor(TUITheme::APP_BG) | color(TUITheme::TEXT_PRIMARY);
}

bool CWorkspaceScreen::OnEvent(ftxui::Event Input)
{
	using ftxui::Event;

	if (!Focused()) {
		return false;
	}
	if (Input == Event::Character('p') && OnNewConnectionRequested) {
		OnNewConnectionRequested();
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
	return ActiveChild()->OnEvent(Input);
}

ftxui::Component CWorkspaceScreen::ActiveChild()
{
	return ChildAt(static_cast<std::size_t>(ActiveSpace));
}

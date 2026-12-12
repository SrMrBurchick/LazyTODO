#include "TUI/UI/Views/Overview/NavigationView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
CNavigationView::CNavigationView() : List(ftxui::Make<TListView<EOverviewDestination>>())
{
	List->SetItems({{EOverviewDestination::Workspace}, {EOverviewDestination::Calendar, false}, {EOverviewDestination::MainMenu}});
	List->SetRenderer([](const auto& Item, const SViewState& State) {
		const char* Label = "";
		switch (Item.Data) {
		case EOverviewDestination::Workspace: Label = "Workspace"; break;
		case EOverviewDestination::Calendar: Label = "Calendar"; break;
		case EOverviewDestination::MainMenu: Label = "Main Menu"; break;
		}
		auto Row = ftxui::hbox({ftxui::text(State.bSelected ? "> " : "  "),
			ftxui::text(Label) | ftxui::xflex});
		return State.bEnabled ? TUITheme::ListRow(std::move(Row), State.bSelected, State.bFocused)
							  : Row | ftxui::color(TUITheme::TEXT_DISABLED);
	});
	List->OnActivated = [this](const auto&) {
		if (const auto* Item = List->GetSelectedItem(); Item && OnNavigate)
			OnNavigate(Item->Data);
	};
	Add(List);
}

ftxui::Element CNavigationView::OnRender()
{
	using namespace ftxui;
	return window(text(" Navigation ") | color(TUITheme::ACCENT_PRIMARY),
			   hbox({text(" "), List->Render() | flex, text(" ")}), LIGHT) |
		   color(Focused() ? TUITheme::BORDER_ACTIVE : TUITheme::BORDER_NORMAL) | bgcolor(TUITheme::BG_PANEL);
}

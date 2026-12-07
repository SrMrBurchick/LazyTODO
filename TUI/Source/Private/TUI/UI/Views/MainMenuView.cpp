#include "TUI/UI/Views/MainMenuView.h"
#include "TUI/UI/Style/Theme.h"
#include <array>
#include <utility>
#include "ftxui/component/event.hpp"

namespace {

struct SMenuEntry {
	EMainMenuAction Action;
	const char* Label;
};

constexpr std::array MenuEntries = {
	SMenuEntry{EMainMenuAction::Continue, "Continue"},
	SMenuEntry{EMainMenuAction::CreateNew, "Create New"},
	SMenuEntry{EMainMenuAction::Import, "Import"}
};

}

ftxui::Element CMainMenuView::OnRender()
{
	using namespace ftxui;

	Elements Rows;
	for (std::size_t Index = 0; Index < MenuEntries.size(); ++Index) {
		const bool bSelected = Index == SelectedIndex;
		auto Row = hbox({
			text(bSelected ? "> " : "  "),
			text(MenuEntries[Index].Label),
			text("  ")
		});
		Rows.push_back(TUITheme::ListRow(std::move(Row), bSelected, true) | hcenter);
	}

	return vbox({
		text("LazyTODO TUI") | bold | color(TUITheme::ACCENT_BRIGHT) | hcenter,
		TUITheme::Muted(text("<Main Menu>")) | hcenter,
		vbox(std::move(Rows)) | center | flex,
		TUITheme::Muted(text(" q - quit | j/k - navigation"))
	}) | borderStyled(LIGHT, TUITheme::BORDER_NORMAL)
	   | bgcolor(TUITheme::BG_PANEL)
	   | borderEmpty
	   | bgcolor(TUITheme::APP_BG);
}

bool CMainMenuView::OnEvent(ftxui::Event Input)
{
	using ftxui::Event;

	if (Input == Event::Character('j') || Input == Event::ArrowDown) {
		SelectedIndex = (SelectedIndex + 1) % MenuEntries.size();
		return true;
	}
	if (Input == Event::Character('k') || Input == Event::ArrowUp) {
		SelectedIndex = (SelectedIndex + MenuEntries.size() - 1) % MenuEntries.size();
		return true;
	}
	if (Input == Event::Return) {
		if (OnAction) {
			OnAction(MenuEntries[SelectedIndex].Action);
		}
		return true;
	}
	if (Input == Event::Character('q')) {
		if (OnQuit) {
			OnQuit();
		}
		return true;
	}
	return false;
}

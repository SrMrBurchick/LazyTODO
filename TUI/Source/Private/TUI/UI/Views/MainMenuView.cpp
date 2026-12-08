#include "TUI/UI/Views/MainMenuView.h"
#include "TUI/UI/Style/Theme.h"
#include <algorithm>
#include <array>
#include <span>
#include <utility>
#include "ftxui/component/event.hpp"

namespace {

struct SMenuEntry {
	EMainMenuAction Action;
	const char* Label;
};

constexpr std::array AllMenuEntries = {
	SMenuEntry{EMainMenuAction::Continue, "Continue"},
	SMenuEntry{EMainMenuAction::Open, "Open"},
	SMenuEntry{EMainMenuAction::CreateNew, "Create New"},
	SMenuEntry{EMainMenuAction::Import, "Import"}
};

std::span<const SMenuEntry> GetMenuEntries(bool bShowContinue)
{
	const std::span<const SMenuEntry> Entries = AllMenuEntries;
	return bShowContinue ? Entries : Entries.subspan(1);
}

}

void CMainMenuView::RefreshItems(bool bHasLastActiveConnection)
{
	bShowContinue = bHasLastActiveConnection;
	SelectedIndex = std::min(SelectedIndex, GetMenuEntries(bShowContinue).size() - 1);
}

ftxui::Element CMainMenuView::OnRender()
{
	using namespace ftxui;

	const auto MenuEntries = GetMenuEntries(bShowContinue);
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
		TUITheme::Muted(text(" q - quit | j k - navigation"))
	}) | borderStyled(LIGHT, TUITheme::BORDER_NORMAL)
	   | bgcolor(TUITheme::BG_PANEL)
	   | borderEmpty
	   | bgcolor(TUITheme::APP_BG);
}

bool CMainMenuView::OnEvent(ftxui::Event Input)
{
	using ftxui::Event;
	const auto MenuEntries = GetMenuEntries(bShowContinue);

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

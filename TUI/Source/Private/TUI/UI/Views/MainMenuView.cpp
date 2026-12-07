#include "TUI/UI/Views/MainMenuView.h"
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
		auto Label = text(MenuEntries[Index].Label);
		if (bSelected) {
			Label = Label | bold | color(Color::RGB(167, 199, 190));
		}
		Rows.push_back(hbox({
			text(bSelected ? "> " : "  ") | color(Color::RGB(167, 199, 190)),
			std::move(Label),
			text("  ")
		}) | hcenter);
	}

	return vbox({
		text("LazyTODO TUI") | bold | hcenter,
		text("<Main Menu>") | dim | hcenter,
		vbox(std::move(Rows)) | center | flex,
		text(" q - quit | j/k - navigation") | dim
	}) | borderStyled(LIGHT, Color::RGB(76, 82, 88))
	   | bgcolor(Color::RGB(20, 23, 27))
	   | borderEmpty
	   | bgcolor(Color::RGB(12, 14, 17));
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

#include "TUI/UI/Components/ListView.h"
#include "TUI/UI/Style/Theme.h"
#include <string>
#include "ftxui/component/app.hpp"
#include "ftxui/component/component.hpp"

int main()
{
	using namespace ftxui;

	auto Screen = App::Fullscreen();
	std::string Activated;
	auto List = Make<TListView<std::string>>();
	List->SetItems({{"First Item"}, {"Second Item"}, {"Third Item"}, {"Fourth Item"}});
	List->SetRenderer([](const TListItem<std::string>& Item, const SViewState& State) {
		auto Row = text((State.bSelected ? "> " : "  ") + Item.Data);
		return TUITheme::ListRow(std::move(Row), State.bSelected, State.bFocused);
	});

	List->OnActivated = [&Activated, View = List.get()](const TListViewState<std::string>&) {
		if (const auto* Item = View->GetSelectedItem()) {
			Activated = Item->Data;
		}
	};
	auto Layout = Renderer(List, [&] {
		return vbox({
			List->Render() | flex,
			TUITheme::Muted(text(Activated.empty() ? "Enter - activate | q - quit" : "Activated " + Activated))
		}) | borderStyled(LIGHT, TUITheme::BORDER_NORMAL) | bgcolor(TUITheme::APP_BG);
	});
	Screen.Loop(CatchEvent(Layout, [&](Event Input) {
		if (Input != Event::Character('q')) {
			return false;
		}
		Screen.Exit();
		return true;
	}));
}

#include "TUI/UI/Components/ListView.h"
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
		return State.bSelected && State.bFocused ? Row | bold : Row;
	});

	List->OnActivated = [&Activated, View = List.get()](const TListViewState<std::string>&) {
		if (const auto* Item = View->GetSelectedItem()) {
			Activated = Item->Data;
		}
	};
	auto Layout = Renderer(List, [&] {
		return vbox({
			List->Render() | flex,
			text(Activated.empty() ? "Enter - activate | q - quit" : "Activated " + Activated)
		}) | border;
	});
	Screen.Loop(CatchEvent(Layout, [&](Event Input) {
		if (Input != Event::Character('q')) {
			return false;
		}
		Screen.Exit();
		return true;
	}));
}

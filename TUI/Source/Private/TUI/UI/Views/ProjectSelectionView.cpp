#include "TUI/UI/Views/ProjectSelectionView.h"
#include "ftxui/screen/terminal.hpp"
#include "ftxui/component/component.hpp"
#include <algorithm>

CProjectSelectionView::CProjectSelectionView()
	: List(ftxui::Make<TListView<std::string>>())
{
	Add(List);
	List->SetRenderer([this](const auto& Item, const SViewState& State) {
		using namespace ftxui;
		auto Row = hbox({text(Checked[State.Index] ? "[x] " : "[ ] "), text(Item.Data) | xflex});
		return TUITheme::ListRow(std::move(Row), State.bSelected, State.bFocused);
	});
}

void CProjectSelectionView::SetProjects(std::vector<std::string> Titles, std::optional<std::size_t> Initial)
{
	Checked.assign(Titles.size(), false);
	if (Initial && *Initial < Checked.size()) Checked[*Initial] = true;
	std::vector<TListItem<std::string>> Items;
	Items.reserve(Titles.size());
	for (auto& Title : Titles) Items.push_back({std::move(Title)});
	List->SetItems(std::move(Items));
	if (OnChanged) OnChanged();
}

void CProjectSelectionView::SelectAll(bool bSelected)
{
	std::fill(Checked.begin(), Checked.end(), bSelected);
	if (OnChanged) OnChanged();
}

std::size_t CProjectSelectionView::SelectedCount() const
{
	return std::count(Checked.begin(), Checked.end(), true);
}

std::vector<std::size_t> CProjectSelectionView::GetSelectedIndices() const
{
	std::vector<std::size_t> Indices;
	for (std::size_t Index = 0; Index < Checked.size(); ++Index) {
		if (Checked[Index]) Indices.push_back(Index);
	}
	return Indices;
}

ftxui::Element CProjectSelectionView::OnRender()
{
	if (Checked.empty()) return TUITheme::Muted(ftxui::text("No projects"));
	using namespace ftxui;
	// Limit the size reported to the popup frame so only the list scrolls.
	return List->Render() | size(WIDTH, LESS_THAN, std::min(62, Terminal::Size().dimx) - 4)
		| size(HEIGHT, LESS_THAN, std::min(16, Terminal::Size().dimy) - 12);
}

bool CProjectSelectionView::OnEvent(ftxui::Event Input)
{
	if (!Focused()) return false;
	if (Input == ftxui::Event::Character(' ')) {
		const auto Index = List->GetState().SelectedIndex;
		if (Index >= 0) {
			Checked[Index].flip();
			if (OnChanged) OnChanged();
		}
		return true;
	}
	return ComponentBase::OnEvent(Input);
}

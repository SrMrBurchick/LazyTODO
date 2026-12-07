#pragma once

#include "TUI/UI/Style/Theme.h"

#include <algorithm>
#include <iterator>
#include <string>
#include <utility>
#include "ftxui/component/event.hpp"

template<typename T>
void TListView<T>::SetItems(std::vector<TListItem<T>> NewItems)
{
	const auto PreviousIndex = SelectedIndex;
	Items = std::move(NewItems);
	SelectedIndex = Items.empty() ? -1 : std::clamp(SelectedIndex, std::ptrdiff_t{0}, std::ssize(Items) - 1);
	if (PreviousIndex != SelectedIndex && OnSelectionChanged) {
		OnSelectionChanged(GetState());
	}
}

template<typename T>
void TListView<T>::SetRenderer(TRenderer NewRenderer)
{
	Renderer = std::move(NewRenderer);
}

template<typename T>
TListViewState<T> TListView<T>::GetState() const
{
	return {
		.SelectedIndex = SelectedIndex,
		.bFocused = Focused(),
		.bEmpty = Items.empty()
	};
}

template<typename T>
const TListItem<T>* TListView<T>::GetSelectedItem() const
{
	if (SelectedIndex < 0 || SelectedIndex >= std::ssize(Items)) {
		return nullptr;
	}
	return &Items[SelectedIndex];
}

template<typename T>
ftxui::Element TListView<T>::OnRender()
{
	using namespace ftxui;

	if (Items.empty()) {
		return TUITheme::Muted(text("<empty>"));
	}

	Elements Rows;
	Rows.reserve(Items.size());
	const auto ListState = GetState();
	for (std::size_t Index = 0; Index < Items.size(); ++Index) {
		const auto& Item = Items[Index];
		const SViewState State{
			.Index = Index,
			.bSelected = Index == static_cast<std::size_t>(ListState.SelectedIndex),
			.bFocused = ListState.bFocused,
			.bEnabled = Item.bEnabled
		};
		Element Row;
		if (Renderer) {
			Row = Renderer(Item, State);
		} else {
			Row = text((State.bSelected ? "> Item " : "  Item ") + std::to_string(Index + 1));
			if (!State.bEnabled) {
				Row = Row | color(TUITheme::TEXT_DISABLED);
			}
			Row = TUITheme::ListRow(std::move(Row), State.bSelected, State.bFocused && State.bEnabled);
		}
		Rows.push_back(State.bSelected ? std::move(Row) | focus : std::move(Row));
	}
	return vbox(std::move(Rows)) | yframe;
}

template<typename T>
bool TListView<T>::OnEvent(ftxui::Event Input)
{
	using ftxui::Event;

	if (!Focused() || Items.empty()) {
		return false;
	}
	if (Input == Event::Character('j') || Input == Event::ArrowDown) {
		MoveSelection(1);
		return true;
	}
	if (Input == Event::Character('k') || Input == Event::ArrowUp) {
		MoveSelection(-1);
		return true;
	}
	if (Input == Event::Return) {
		const auto* SelectedItem = GetSelectedItem();
		if (SelectedItem && SelectedItem->bEnabled && OnActivated) {
			OnActivated(GetState());
		}
		return true;
	}
	return false;
}

template<typename T>
void TListView<T>::MoveSelection(int Direction)
{
	if (Items.empty()) {
		return;
	}
	const auto Count = std::ssize(Items);
	auto NextIndex = SelectedIndex + Direction;
	if (NextIndex == Count) {
		NextIndex = 0;
	} else if (NextIndex < 0) {
		NextIndex = Count - 1;
	}
	if (NextIndex != SelectedIndex) {
		SelectedIndex = NextIndex;
		if (OnSelectionChanged) {
			OnSelectionChanged(GetState());
		}
	}
}

#pragma once

#include <cstddef>
#include <functional>
#include <vector>
#include "ftxui/component/component_base.hpp"

template<typename T>
struct TListItem {
	T Data;
	bool bEnabled = true;
};

struct SViewState {
	std::size_t Index = 0;
	bool bSelected = false;
	bool bFocused = false;
	bool bEnabled = true;
};

template<typename T>
struct TListViewState {
	std::ptrdiff_t SelectedIndex = -1;
	bool bFocused = false;
	bool bEmpty = true;
};

template<typename T>
class TListView : public ftxui::ComponentBase {
public:
	using TRenderer = std::function<ftxui::Element(const TListItem<T>&, const SViewState&)>;
	using TStateCallback = std::function<void(const TListViewState<T>&)>;

	TStateCallback OnSelectionChanged;
	TStateCallback OnActivated;

public:
	// The view owns the row wrappers. T can be a handle to an external model.
	void SetItems(std::vector<TListItem<T>> NewItems);
	void SetRenderer(TRenderer NewRenderer);
	TListViewState<T> GetState() const;
	// Borrows the item until SetItems() or destruction.
	const TListItem<T>* GetSelectedItem() const;

private:
	ftxui::Element OnRender() override;
	bool OnEvent(ftxui::Event Input) override;
	bool Focusable() const override { return true; }
	void MoveSelection(int Direction);

	std::vector<TListItem<T>> Items;
	TRenderer Renderer;
	std::ptrdiff_t SelectedIndex = -1;
};

#include "ListView.inl"

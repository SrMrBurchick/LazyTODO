#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "ftxui/component/component_base.hpp"
#include "ftxui/screen/color.hpp"

struct SComboBoxViewParams {
	std::string Label;
	std::vector<std::string> Items;
	int LabelWidth = 10;
	int SelectedIndex = 0;
	bool bEnabled = true;
	std::function<void(int)> OnSelectionChanged;
	int MaxVisibleItems = 6;
	// Borderless, one-row presentation. Dropdowns remain bounded overlays.
	bool bCompact = false;
	std::vector<ftxui::Color> ItemColors;
	bool bColorDropdownItems = false;
	// User acceptance, including reselecting the same entry; never emitted by setters.
	std::function<void(int)> OnSelectionConfirmed;
};

class CComboBoxView {
public:
	explicit CComboBoxView(SComboBoxViewParams Params);
	// Install once above the screen and popup components to paint dropdowns over their siblings.
	static ftxui::Component WithOverlays(ftxui::Component Background);

	ftxui::Component GetComponent() const;
	int GetSelectedIndex() const;
	std::string GetSelectedValue() const;
	void SetItems(std::vector<std::string> Items, int SelectedIndex = 0);
	void SetSelectedIndex(int Index);
	void SetEnabled(bool bEnabled);
	bool IsEnabled() const;

private:
	class CControl;
	std::shared_ptr<CControl> Component;
};

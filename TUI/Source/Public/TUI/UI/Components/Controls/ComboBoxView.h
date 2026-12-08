#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "ftxui/component/component_base.hpp"

struct SComboBoxViewParams {
	std::string Label;
	std::vector<std::string> Items;
	int LabelWidth = 10;
	int SelectedIndex = 0;
	bool bEnabled = true;
	std::function<void(int)> OnSelectionChanged;
};

class CComboBoxView {
public:
	explicit CComboBoxView(SComboBoxViewParams Params);

	ftxui::Component GetComponent() const;
	int GetSelectedIndex() const;
	std::string GetSelectedValue() const;
	void SetSelectedIndex(int Index);
	void SetEnabled(bool bEnabled);
	bool IsEnabled() const;

private:
	class CControl;
	std::shared_ptr<CControl> Component;
};

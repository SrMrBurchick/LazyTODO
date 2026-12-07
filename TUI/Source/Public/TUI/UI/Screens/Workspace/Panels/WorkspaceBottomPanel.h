#pragma once

#include "ftxui/dom/elements.hpp"

enum class EInputMode {
	Normal,
	Insert
};

class CWorkspaceBottomPanel {
public:
	void SetInputMode(EInputMode NewMode);
	ftxui::Element Render(const char* Navigation) const;

private:
	EInputMode InputMode = EInputMode::Normal;
};

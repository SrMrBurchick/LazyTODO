#pragma once

#include "ftxui/dom/elements.hpp"

class CWorkspaceBottomPanel {
public:
	ftxui::Element Render(const char* Navigation, const char* Shortcuts = "Ctrl+S Save  n new  Ctrl+n type  Esc overview  Tab switch  p connection  q quit  Ctrl+E export  Ctrl+O import") const;
};

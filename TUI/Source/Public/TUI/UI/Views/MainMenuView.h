#pragma once

#include <cstddef>
#include <functional>
#include "ftxui/component/component_base.hpp"

enum class EMainMenuAction {
	Continue,
	Open,
	CreateNew,
	Import
};

class CMainMenuView : public ftxui::ComponentBase {
public:
	void RefreshItems(bool bHasLastActiveConnection);

	std::function<void(EMainMenuAction)> OnAction;
	std::function<void()> OnQuit;

private:
	ftxui::Element OnRender() override;
	bool OnEvent(ftxui::Event Input) override;
	bool Focusable() const override { return true; }

	std::size_t SelectedIndex = 0;
	bool bShowContinue = false;
};

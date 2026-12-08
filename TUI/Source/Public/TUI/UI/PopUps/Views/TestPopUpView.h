#pragma once

#include "TUI/UI/PopUps/Base/IPopUpView.h"

class CTestPopUpView : public IPopUpView {
public:
	CTestPopUpView();

	ftxui::Component GetComponent() const override;
	std::string GetTitle() const override;

private:
	ftxui::Component Content;
};

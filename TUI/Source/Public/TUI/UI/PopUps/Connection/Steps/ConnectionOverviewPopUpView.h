#pragma once

#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/PopUps/Base/IPopUpView.h"
#include "TUI/UI/PopUps/Connection/Model/NewConnectionDraft.h"

class CConnectionOverviewPopUpView : public IPopUpView {
public:
	CConnectionOverviewPopUpView(const SNewConnectionDraft& Draft, std::function<void()> Back, std::function<void()> Confirm);

	ftxui::Component GetComponent() const override;
	std::string GetTitle() const override;

private:
	ftxui::Element Render() const;

	const SNewConnectionDraft& Draft;
	CButtonView BackButton;
	CButtonView ConfirmButton;
	ftxui::Component Component;
};

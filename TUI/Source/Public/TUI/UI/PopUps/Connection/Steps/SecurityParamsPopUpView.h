#pragma once

#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/Components/Controls/TextInputView.h"
#include "TUI/UI/PopUps/Base/IPopUpView.h"
#include "TUI/UI/PopUps/Connection/Model/NewConnectionDraft.h"

class CSecurityParamsPopUpView : public IPopUpView {
public:
	CSecurityParamsPopUpView(SNewConnectionDraft& Draft, std::function<void()> Back, std::function<void()> Next);

	ftxui::Component GetComponent() const override;
	std::string GetTitle() const override;

private:
	ftxui::Element Render() const;
	void SaveCredentials();

	SNewConnectionDraft& Draft;
	CTextInputView UserInput;
	CTextInputView PasswordInput;
	CButtonView BackButton;
	CButtonView NextButton;
	ftxui::Component Component;
};

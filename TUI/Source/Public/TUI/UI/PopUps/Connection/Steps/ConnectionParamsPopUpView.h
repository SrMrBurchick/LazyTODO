#pragma once

#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/Components/Controls/ComboBoxView.h"
#include "TUI/UI/PopUps/Base/IPopUpView.h"
#include "TUI/UI/PopUps/Connection/Model/NewConnectionDraft.h"
#include "TUI/UI/PopUps/Connection/Views/LocalConnectionView.h"
#include "TUI/UI/PopUps/Connection/Views/RemoteConnectionView.h"

class CConnectionParamsPopUpView : public IPopUpView {
public:
	CConnectionParamsPopUpView(SNewConnectionDraft& Draft, std::function<void()> Back, std::function<void()> Next);

	ftxui::Component GetComponent() const override;
	std::string GetTitle() const override;

private:
	ftxui::Element Render() const;
	bool IsLocal() const;
	bool SaveParameters();

	SNewConnectionDraft& Draft;
	CComboBoxView TypeInput;
	CLocalConnectionView LocalView;
	CRemoteConnectionView RemoteView;
	CButtonView BackButton;
	CButtonView NextButton;
	std::string Error;
	ftxui::Components ModeFields;
	ftxui::Component Component;
};

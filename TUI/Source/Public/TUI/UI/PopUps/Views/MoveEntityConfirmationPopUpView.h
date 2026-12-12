#pragma once

#include "Core/Domain/Types.h"
#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/PopUps/Base/IPopUpView.h"

struct SMoveEntityInfo {
	SEntityRef Target;
	int DestinationId;
	std::string Name;
	std::string From;
	std::string To;
};

class CMoveEntityConfirmationPopUpView : public IPopUpView,
										 public std::enable_shared_from_this<CMoveEntityConfirmationPopUpView> {
public:
	CMoveEntityConfirmationPopUpView(SMoveEntityInfo Info, std::function<void()> OnConfirmed);
	ftxui::Component GetComponent() const override;
	std::string GetTitle() const override;
	void OnOpen() override;
	void OnClose() override;

private:
	ftxui::Element Render() const;
	void Finish(bool bConfirmed);

	SMoveEntityInfo Info;
	std::function<void()> OnConfirmed;
	bool bAwaitingConfirmation = false;
	CButtonView CancelButton;
	CButtonView ConfirmButton;
	ftxui::Component Component;
};

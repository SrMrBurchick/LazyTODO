#pragma once

#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/PopUps/Base/IPopUpView.h"

struct SConfirmPopUpParams {
	std::string Title;
	std::string Message;
	std::string ConfirmLabel = "Confirm";
	std::string CancelLabel = "Cancel";
	std::function<void()> OnConfirmed;
	std::function<void()> OnCancelled;
};

class CConfirmPopUpView : public IPopUpView, public std::enable_shared_from_this<CConfirmPopUpView> {
public:
	explicit CConfirmPopUpView(SConfirmPopUpParams Params);

	ftxui::Component GetComponent() const override;
	std::string GetTitle() const override;
	void OnOpen() override;

private:
	ftxui::Element Render() const;
	void Finish(const std::function<void()>& Callback);

	SConfirmPopUpParams Params;
	CButtonView CancelButton;
	CButtonView ConfirmButton;
	ftxui::Component Component;
};

#pragma once

#include "TUI/UI/PopUps/Base/IPopUpView.h"

class CPopUp : public ftxui::ComponentBase {
public:
	explicit CPopUp(ftxui::Component Background);
	~CPopUp() override;

	void Open(std::shared_ptr<IPopUpView> View);
	void Close();
	bool IsOpen() const;

private:
	ftxui::Element OnRender() override;
	ftxui::Element RenderFrame() const;
	bool OnEvent(ftxui::Event Input) override;
	ftxui::Component ActiveChild() override;

	ftxui::Component Background;
	ftxui::Component ActiveContent;
	std::shared_ptr<IPopUpView> ActiveView;
	ftxui::Dimensions FrameSize{0, 0};
};

#include "TUI/UI/PopUps/Base/PopUp.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/node.hpp"
#include <utility>

CPopUp::CPopUp(ftxui::Component NewBackground)
	: Background(std::move(NewBackground))
{
	Add(Background);
}

CPopUp::~CPopUp()
{
	Close();
}

void CPopUp::Open(std::shared_ptr<IPopUpView> View)
{
	Close();
	if (!View) {
		return;
	}

	auto Content = View->GetComponent();
	if (!Content) {
		return;
	}

	ActiveView = View;
	ActiveContent = std::move(Content);
	Add(ActiveContent);
	View->OnCloseRequested = [this] { Close(); };
	View->OnOpen();
	if (ActiveView != View) {
		return;
	}

	FrameSize = View->PreferredSize;
	if (FrameSize.dimx <= 0 || FrameSize.dimy <= 0) {
		auto Frame = RenderFrame();
		Frame->ComputeRequirement();
		const auto Required = Frame->requirement();
		if (FrameSize.dimx <= 0) {
			FrameSize.dimx = Required.min_x;
		}
		if (FrameSize.dimy <= 0) {
			FrameSize.dimy = Required.min_y;
		}
	}
}

void CPopUp::Close()
{
	if (!ActiveView) {
		return;
	}

	auto View = std::move(ActiveView);
	auto Content = std::move(ActiveContent);
	View->OnCloseRequested = {};
	Content->Detach();
	View->OnClose();
}

bool CPopUp::IsOpen() const
{
	return ActiveView != nullptr;
}

ftxui::Component CPopUp::ActiveChild()
{
	return IsOpen() ? ActiveContent : Background;
}

ftxui::Element CPopUp::OnRender()
{
	using namespace ftxui;

	auto Screen = Background->Render();
	if (!IsOpen()) {
		return Screen;
	}

	auto Frame = RenderFrame()
		| size(WIDTH, EQUAL, FrameSize.dimx)
		| size(HEIGHT, EQUAL, FrameSize.dimy);
	return dbox({std::move(Screen) | dim, std::move(Frame) | clear_under | center});
}

ftxui::Element CPopUp::RenderFrame() const
{
	using namespace ftxui;

	auto Title = text(" " + ActiveView->GetTitle() + " ") | bold | color(TUITheme::POPUP_TITLE_COLOR);
	auto Body = ActiveContent->Render() | color(TUITheme::POPUP_TEXT_COLOR) | frame;
	return window(std::move(Title), std::move(Body), LIGHT)
		| color(TUITheme::POPUP_BORDER_COLOR) | bgcolor(TUITheme::POPUP_BG);
}

bool CPopUp::OnEvent(ftxui::Event Input)
{
	if (!Focused()) {
		return false;
	}
	if (!IsOpen()) {
		return Background->OnEvent(Input);
	}

	// A close request can detach the content while it is handling an event.
	const auto View = ActiveView;
	const auto Content = ActiveContent;
	if (!Content->OnEvent(Input) && Input == ftxui::Event::Escape && ActiveView == View) {
		Close();
	}
	return true;
}

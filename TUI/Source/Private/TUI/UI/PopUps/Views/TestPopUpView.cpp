#include "TUI/UI/PopUps/Views/TestPopUpView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"

CTestPopUpView::CTestPopUpView()
{
	using namespace ftxui;

	auto CloseOption = ButtonOption::Simple();
	CloseOption.label = " Close ";
	CloseOption.on_click = [this] { RequestClose(); };
	CloseOption.transform = [](const EntryState& State) {
		auto Label = text(State.label);
		if (State.focused) {
			return Label | bgcolor(TUITheme::POPUP_SELECTED_BG) | bold;
		}
		return Label;
	};

	auto CloseButton = Button(std::move(CloseOption));
	Content = Renderer(CloseButton, [CloseButton] {
		return vbox({
			text(" Popup infrastructure works. "),
			text(""),
			CloseButton->Render() | hcenter
		});
	});
}

ftxui::Component CTestPopUpView::GetComponent() const
{
	return Content;
}

std::string CTestPopUpView::GetTitle() const
{
	return "Test Popup";
}

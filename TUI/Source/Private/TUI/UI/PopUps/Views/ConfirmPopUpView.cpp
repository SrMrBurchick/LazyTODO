#include "TUI/UI/PopUps/Views/ConfirmPopUpView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include <utility>

CConfirmPopUpView::CConfirmPopUpView(SConfirmPopUpParams NewParams)
	: IPopUpView({46, 8}),
	  Params(std::move(NewParams)),
	  CancelButton({.Label = Params.CancelLabel, .OnPressed = [this] { Finish(Params.OnCancelled); }}),
	  ConfirmButton({.Label = Params.ConfirmLabel, .OnPressed = [this] { Finish(Params.OnConfirmed); }})
{
	using namespace ftxui;

	auto Buttons = Container::Horizontal({CancelButton.GetComponent(), ConfirmButton.GetComponent()});
	Component = CatchEvent(Renderer(Buttons, [this] { return Render(); }), [this](Event Input) {
		if (Input != Event::Escape) {
			return false;
		}
		Finish(Params.OnCancelled);
		return true;
	});
}

ftxui::Component CConfirmPopUpView::GetComponent() const
{
	return Component;
}

std::string CConfirmPopUpView::GetTitle() const
{
	return Params.Title;
}

void CConfirmPopUpView::OnOpen()
{
	CancelButton.GetComponent()->TakeFocus();
}

ftxui::Element CConfirmPopUpView::Render() const
{
	using namespace ftxui;

	return vbox({
		filler(),
		paragraph(Params.Message) | color(TUITheme::TEXT_PRIMARY) | size(HEIGHT, LESS_THAN, 3),
		filler(),
		hbox({CancelButton.GetComponent()->Render(), text("  "), ConfirmButton.GetComponent()->Render()}) | hcenter,
		filler()
	});
}

void CConfirmPopUpView::Finish(const std::function<void()>& Callback)
{
	// A caller may close or replace this popup from inside its callback.
	const auto KeepAlive = weak_from_this().lock();
	if (Callback) {
		Callback();
	}
	RequestClose();
}

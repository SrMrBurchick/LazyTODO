#include "TUI/UI/PopUps/Connection/Steps/SecurityParamsPopUpView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include <utility>

CSecurityParamsPopUpView::CSecurityParamsPopUpView(SNewConnectionDraft& NewDraft,
											 std::function<void()> Back, std::function<void()> Next)
	: IPopUpView({56, 17}),
	  Draft(NewDraft),
	  UserInput({.Label = "User:", .Placeholder = "Optional", .LabelWidth = 12}),
	  PasswordInput({.Label = "Password:", .Placeholder = "Optional", .bPassword = true, .LabelWidth = 12}),
	  BackButton({.Label = "Back", .OnPressed = [this, Back = std::move(Back)] {
		  SaveCredentials();
		  if (Back) {
			  Back();
		  }
	  }}),
	  NextButton({.Label = "Next", .OnPressed = [this, Next = std::move(Next)] {
		  SaveCredentials();
		  if (Next) {
			  Next();
		  }
	  }})
{
	using namespace ftxui;

	UserInput.SetValue(Draft.User);
	PasswordInput.SetValue(Draft.Password);
	auto Controls = Container::Vertical({
		UserInput.GetComponent(), PasswordInput.GetComponent(),
		BackButton.GetComponent(), NextButton.GetComponent()
	});
	Component = Renderer(Controls, [this] { return Render(); });
}

ftxui::Component CSecurityParamsPopUpView::GetComponent() const
{
	return Component;
}

std::string CSecurityParamsPopUpView::GetTitle() const
{
	return "New connection / Security";
}

ftxui::Element CSecurityParamsPopUpView::Render() const
{
	using namespace ftxui;

	return vbox({
		TUITheme::Title(text("LazyTODO TUI")) | hcenter,
		UserInput.GetComponent()->Render(),
		PasswordInput.GetComponent()->Render(),
		filler(),
		hbox({
			BackButton.GetComponent()->Render(),
			text("  "),
			NextButton.GetComponent()->Render()
		}) | hcenter
	});
}

void CSecurityParamsPopUpView::SaveCredentials()
{
	Draft.User = UserInput.GetValue();
	Draft.Password = PasswordInput.GetValue();
}

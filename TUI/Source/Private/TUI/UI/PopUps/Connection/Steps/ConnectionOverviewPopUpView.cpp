#include "TUI/UI/PopUps/Connection/Steps/ConnectionOverviewPopUpView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include <utility>

CConnectionOverviewPopUpView::CConnectionOverviewPopUpView(const SNewConnectionDraft& NewDraft,
														 std::function<void()> Back, std::function<void()> Confirm)
	: IPopUpView({56, 17}),
	  Draft(NewDraft),
	  BackButton({.Label = "Back", .OnPressed = std::move(Back)}),
	  ConfirmButton({.Label = "Confirm", .OnPressed = std::move(Confirm)})
{
	using namespace ftxui;

	auto Controls = Container::Horizontal({BackButton.GetComponent(), ConfirmButton.GetComponent()});
	Component = Renderer(Controls, [this] { return Render(); });
}

ftxui::Component CConnectionOverviewPopUpView::GetComponent() const
{
	return Component;
}

std::string CConnectionOverviewPopUpView::GetTitle() const
{
	return "Connection Overview";
}

ftxui::Element CConnectionOverviewPopUpView::Render() const
{
	using namespace ftxui;

	auto Row = [](const char* Label, const std::string& Value) {
		return hbox({
			text(Label) | color(TUITheme::PROPERTY_LABEL_COLOR) | size(WIDTH, EQUAL, 12),
			paragraph(Value) | color(TUITheme::PROPERTY_VALUE_COLOR) | size(HEIGHT, LESS_THAN, 3) | xflex
		});
	};

	const bool bLocal = Draft.Type == ENewConnectionType::Local;
	Elements Rows{
		TUITheme::Title(text("LazyTODO TUI")) | hcenter,
		Row("Type:", bLocal ? "Local" : "Remote")
	};
	if (bLocal) {
		Rows.push_back(Row("Database:", DatabaseTypeToString(Draft.LocalDatabaseType)));
		Rows.push_back(Row("Path:", Draft.LocalPath));
	} else {
		Rows.push_back(Row("URL:", Draft.RemoteUrl));
		Rows.push_back(Row("Port:", std::to_string(Draft.RemotePort)));
	}
	Rows.push_back(Row("User:", Draft.User.empty() ? "None" : Draft.User));
	Rows.push_back(Row("Security:", Draft.User.empty() && Draft.Password.empty() ? "None" : "Configured"));
	Rows.push_back(filler());
	Rows.push_back(hbox({
		BackButton.GetComponent()->Render(),
		filler(),
		ConfirmButton.GetComponent()->Render()
	}));
	return vbox(std::move(Rows));
}

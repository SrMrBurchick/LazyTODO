#include "TUI/Utils/ApplicationPaths.h"
#include "TUI/UI/PopUps/Connection/Steps/ConnectionParamsPopUpView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include <utility>

CConnectionParamsPopUpView::CConnectionParamsPopUpView(SNewConnectionDraft& NewDraft,
													 std::function<void()> Back, std::function<void()> Next)
	: IPopUpView({56, 17}),
	  Draft(NewDraft),
	  TypeInput({
		  .Label = "Type:",
		  .Items = {"Local", "Remote"},
		  .LabelWidth = 12,
		  .SelectedIndex = Draft.Type == EConnectionType::Local ? 0 : 1,
		  .OnSelectionChanged = [this](int) { Error.clear(); }
	  }),
	  LocalView(Draft.LocalPath),
	  RemoteView(Draft.RemoteUrl, Draft.RemotePort),
	  BackButton({.Label = "Back", .OnPressed = std::move(Back)}),
	  NextButton({.Label = "Next", .OnPressed = [this, Next = std::move(Next)] {
		  if (SaveParameters() && Next) {
			  Next();
		  }
	  }})
{
	using namespace ftxui;

	for (auto& Field : LocalView.GetComponents()) {
		ModeFields.push_back(Maybe(std::move(Field), [this] { return IsLocal(); }));
	}
	for (auto& Field : RemoteView.GetComponents()) {
		ModeFields.push_back(Maybe(std::move(Field), [this] { return !IsLocal(); }));
	}

	Components Controls{TypeInput.GetComponent()};
	Controls.insert(Controls.end(), ModeFields.begin(), ModeFields.end());
	Controls.push_back(BackButton.GetComponent());
	Controls.push_back(NextButton.GetComponent());
	Component = Renderer(Container::Vertical(std::move(Controls)), [this] { return Render(); });
}

ftxui::Component CConnectionParamsPopUpView::GetComponent() const
{
	return Component;
}

std::string CConnectionParamsPopUpView::GetTitle() const
{
	return "Connection Parameters";
}

ftxui::Element CConnectionParamsPopUpView::Render() const
{
	using namespace ftxui;

	Elements Rows{
		TUITheme::Title(text("LazyTODO TUI")) | hcenter,
		TypeInput.GetComponent()->Render()
	};
	for (const auto& Field : ModeFields) {
		Rows.push_back(Field->Render());
	}
	Rows.push_back(text(Error) | color(TUITheme::STATUS_ERROR) | hcenter);
	Rows.push_back(filler());
	Rows.push_back(hbox({
		BackButton.GetComponent()->Render(),
		text("  "),
		NextButton.GetComponent()->Render()
	}) | hcenter);
	return vbox(std::move(Rows));
}

bool CConnectionParamsPopUpView::IsLocal() const
{
	return TypeInput.GetSelectedIndex() == 0;
}

bool CConnectionParamsPopUpView::SaveParameters()
{
	const auto& Path = LocalView.GetPath();
	const auto& Url = RemoteView.GetUrl();
	const int Port = RemoteView.GetPort();
	if (IsLocal() && Path.find_first_not_of(" \t\r\n") == std::string::npos) {
		Error = "Enter a database file path.";
		return false;
	}
	if (!IsLocal() && Url.find_first_not_of(" \t\r\n") == std::string::npos) {
		Error = "Enter a remote URL.";
		return false;
	}
	if (!IsLocal() && Port == 0) {
		Error = "Enter a port from 1 to 65535.";
		return false;
	}

	Draft.Type = IsLocal() ? EConnectionType::Local : EConnectionType::Remote;
	Draft.LocalDatabaseType = LocalView.GetDatabaseType();
	Draft.LocalPath = IsLocal() ? ApplicationPaths::ToUtf8(ApplicationPaths::ResolveDatabasePath(Path)) : Path;
	Draft.RemoteUrl = Url;
	Draft.RemotePort = Port;
	return true;
}

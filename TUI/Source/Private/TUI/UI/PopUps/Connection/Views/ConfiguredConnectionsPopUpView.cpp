#include "TUI/UI/PopUps/Connection/Views/ConfiguredConnectionsPopUpView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include <filesystem>
#include <utility>

namespace {

std::string GetConnectionName(const SConnection& Connection)
{
	if (const auto* Remote = std::get_if<SRemoteParams>(&Connection.Connection.Params);
		Remote && !Remote->URL.empty()) {
		return Remote->URL + ":" + std::to_string(Remote->Port);
	}
	for (const auto* Params : {&Connection.Database.Params, &Connection.Connection}) {
		if (const auto* Local = std::get_if<SLocalParams>(&Params->Params);
			Local && !Local->Path.empty()) {
			const auto Name = std::filesystem::path(Local->Path).filename().string();
			return Name.empty() ? Local->Path : Name;
		}
	}
	return "Unnamed connection";
}

}

CConfiguredConnectionsPopUpView::CConfiguredConnectionsPopUpView(std::span<const SConnection> Configured)
	: IPopUpView({64, 16}),
	  Connections(Configured),
	  BackButton({.Label = "Back", .OnPressed = [this] { RequestClose(); }})
{
	using namespace ftxui;

	Components Controls;
	Controls.reserve(Connections.size() + 1);
	ConnectButtons.reserve(Connections.size());
	for (std::size_t Index = 0; Index < Connections.size(); ++Index) {
		auto& Button = ConnectButtons.emplace_back(SButtonViewParams{
			.Label = "Connect",
			.OnPressed = [this, Index] {
				const auto& Connection = Connections[Index];
				auto Callback = OnConnectionSelected;
				RequestClose();
				if (Callback) {
					Callback(Connection);
				}
			}
		});
		Controls.push_back(Button.GetComponent());
	}
	Controls.push_back(BackButton.GetComponent());
	Component = Renderer(Container::Vertical(std::move(Controls)), [this] { return Render(); });
}

ftxui::Component CConfiguredConnectionsPopUpView::GetComponent() const
{
	return Component;
}

std::string CConfiguredConnectionsPopUpView::GetTitle() const
{
	return "Open Dialog";
}

ftxui::Element CConfiguredConnectionsPopUpView::Render() const
{
	using namespace ftxui;

	Elements Rows;
	for (std::size_t Index = 0; Index < Connections.size(); ++Index) {
		const auto& Connection = Connections[Index];
		Rows.push_back(hbox({
			text(GetConnectionName(Connection)) | color(TUITheme::TEXT_PRIMARY) | xflex,
			text(ConnectionTypeToString(Connection.Connection.Type)) | color(TUITheme::TEXT_SECONDARY)
				| size(WIDTH, EQUAL, 10),
			ConnectButtons[Index].GetComponent()->Render()
		}));
	}
	if (Rows.empty()) {
		Rows.push_back(TUITheme::Muted(text("No configured connections")));
	}
	return vbox({
		TUITheme::Title(text("LazyTODO TUI")) | hcenter,
		TUITheme::Title(text("Configured connections")),
		vbox(std::move(Rows)) | yframe | flex,
		BackButton.GetComponent()->Render() | hcenter
	});
}

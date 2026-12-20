#include "TUI/UI/PopUps/Connection/Views/ConfiguredConnectionsPopUpView.h"
#include "TUI/UI/Platform/FileDialog/SystemDirectoryPicker.h"
#include "TUI/Utils/ApplicationPaths.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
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
			const auto Name = ApplicationPaths::ToUtf8(ApplicationPaths::FromUtf8(Local->Path).filename());
			return Name.empty() ? Local->Path : Name;
		}
	}
	return "Unnamed connection";
}

}

CConfiguredConnectionsPopUpView::CConfiguredConnectionsPopUpView(std::span<const SConnection> Configured)
	: IPopUpView(Configured.empty() ? ftxui::Dimensions{44, 10} : ftxui::Dimensions{64, 16}),
	  ActiveView(Configured.empty() ? ExternalView : ConfiguredView),
	  Connections(Configured),
	  BackButton({.Label = "Back", .OnPressed = [this] { RequestClose(); }}),
	  ExternalButton({.Label = "Open External Database", .OnPressed = [this] {
		  ActiveView = ExternalView;
		  PathInput.GetComponent()->TakeFocus();
	  }}),
	  PathInput({
		  .Placeholder = "SQLite database file",
		  .OnChanged = [this](const std::string&) { Error.clear(); }
	  }),
	  BrowseButton({.Label = "Browse", .OnPressed = [this] { Browse(); }}),
	  CancelButton({.Label = "Cancel", .OnPressed = [this] { CancelExternal(); }}),
	  OpenButton({.Label = "Open", .OnPressed = [this] { OpenDatabase(); }})
{
	using namespace ftxui;

	Components Controls;
	ConnectButtons.reserve(Connections.size());
	for (std::size_t Index = 0; Index < Connections.size(); ++Index) {
		auto& Button = ConnectButtons.emplace_back(SButtonViewParams{
			.Label = "Connect",
			.OnPressed = [this, Index] { SelectConnection(Connections[Index]); }
		});
		Controls.push_back(Button.GetComponent());
	}
	Controls.push_back(BackButton.GetComponent());
	Controls.push_back(ExternalButton.GetComponent());
	auto ExternalControls = Container::Vertical({
		PathInput.GetComponent(), BrowseButton.GetComponent(),
		CancelButton.GetComponent(), OpenButton.GetComponent()
	});
	Component = Container::Tab({
		Renderer(Container::Vertical(std::move(Controls)), [this] { return RenderConnections(); }),
		Renderer(ExternalControls, [this] { return RenderExternal(); })
	}, &ActiveView);
	Component = CatchEvent(Component, [this](Event Input) {
		if (ActiveView != ExternalView || Input != Event::Escape) return false;
		CancelExternal();
		return true;
	});
}

ftxui::Component CConfiguredConnectionsPopUpView::GetComponent() const
{
	return Component;
}

std::string CConfiguredConnectionsPopUpView::GetTitle() const
{
	return ActiveView == ExternalView ? "Open Database" : "Open Dialog";
}

void CConfiguredConnectionsPopUpView::CancelExternal()
{
	if (Connections.empty()) {
		RequestClose();
		return;
	}
	ActiveView = ConfiguredView;
	Error.clear();
	ExternalButton.GetComponent()->TakeFocus();
}

void CConfiguredConnectionsPopUpView::Browse()
{
	try {
		if (auto Path = CSystemDirectoryPicker::PickDatabaseFile(PathInput.GetValue())) {
			PathInput.SetValue(std::move(*Path));
		}
	} catch (const std::filesystem::filesystem_error&) {
		Error = "Cannot browse. Enter a path manually.";
	}
	BrowseButton.GetComponent()->TakeFocus();
}

void CConfiguredConnectionsPopUpView::OpenDatabase()
{
	const auto& Value = PathInput.GetValue();
	if (Value.find_first_not_of(" \t\r\n") == std::string::npos || Value.contains('\0')) {
		Error = "Enter a database file path.";
		return;
	}

	SConnection Connection{};
	try {
		std::error_code Code;
		const auto Path = std::filesystem::absolute(ApplicationPaths::FromUtf8(Value), Code);
		if (Code || !std::filesystem::is_regular_file(Path, Code)) {
			Error = "Select an existing database file.";
			return;
		}
		Connection.Connection = {EConnectionType::Local, SLocalParams{ApplicationPaths::ToUtf8(Path)}};
	} catch (const std::filesystem::filesystem_error&) {
		Error = "Invalid database file path.";
		return;
	}
	Connection.Database.Type = EDatabaseType::SQLite;
	Connection.Database.Params = Connection.Connection;
	SelectConnection(Connection);
}

void CConfiguredConnectionsPopUpView::SelectConnection(const SConnection& Connection)
{
	auto Callback = OnConnectionSelected;
	RequestClose();
	if (Callback) Callback(Connection);
}

ftxui::Element CConfiguredConnectionsPopUpView::RenderConnections() const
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
	return vbox({
		TUITheme::Title(text("LazyTODO TUI")) | hcenter,
		TUITheme::Title(text("Configured connections")),
		vbox(std::move(Rows)) | yframe | flex,
		hbox({
			BackButton.GetComponent()->Render(),
			text("  "),
			ExternalButton.GetComponent()->Render()
		}) | hcenter
	});
}

ftxui::Element CConfiguredConnectionsPopUpView::RenderExternal() const
{
	using namespace ftxui;

	return vbox({
		TUITheme::Title(text("Database file")),
		hbox({
			PathInput.GetComponent()->Render(),
			text(" "),
			BrowseButton.GetComponent()->Render() | vcenter
		}),
		text(Error) | color(TUITheme::STATUS_ERROR),
		hbox({
			filler(),
			CancelButton.GetComponent()->Render(),
			text("  "),
			OpenButton.GetComponent()->Render()
		})
	}) | borderEmpty | size(WIDTH, LESS_THAN, 42) | center;
}

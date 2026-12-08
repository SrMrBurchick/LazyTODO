#include "TUI/UI/PopUps/Connection/Views/RemoteConnectionView.h"
#include <charconv>

CRemoteConnectionView::CRemoteConnectionView(const std::string& InitialUrl, int InitialPort)
	: UrlInput({.Label = "URL:", .Placeholder = "example.com", .LabelWidth = 12}),
	  PortInput({.Label = "Port:", .Placeholder = "3000", .LabelWidth = 12})
{
	UrlInput.SetValue(InitialUrl);
	if (InitialPort > 0) {
		PortInput.SetValue(std::to_string(InitialPort));
	}
}

ftxui::Components CRemoteConnectionView::GetComponents() const
{
	return {UrlInput.GetComponent(), PortInput.GetComponent()};
}

const std::string& CRemoteConnectionView::GetUrl() const
{
	return UrlInput.GetValue();
}

int CRemoteConnectionView::GetPort() const
{
	const auto& Value = PortInput.GetValue();
	const auto End = Value.data() + Value.size();
	int Port = 0;
	const auto Parsed = std::from_chars(Value.data(), End, Port);
	return Parsed.ec == std::errc{} && Parsed.ptr == End && Port > 0 && Port <= 65535 ? Port : 0;
}

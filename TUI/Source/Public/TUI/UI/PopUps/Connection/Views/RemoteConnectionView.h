#pragma once

#include "TUI/UI/Components/Controls/TextInputView.h"

class CRemoteConnectionView {
public:
	CRemoteConnectionView(const std::string& InitialUrl, int InitialPort);

	ftxui::Components GetComponents() const;
	const std::string& GetUrl() const;
	int GetPort() const;

private:
	CTextInputView UrlInput;
	CTextInputView PortInput;
};

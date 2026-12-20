#pragma once

#include <span>
#include "Core/System/Connection/Types.h"
#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/Components/Controls/TextInputView.h"
#include "TUI/UI/PopUps/Base/IPopUpView.h"

class CConfiguredConnectionsPopUpView : public IPopUpView {
public:
	// Connections must remain valid while the dialog is open.
	explicit CConfiguredConnectionsPopUpView(std::span<const SConnection> Connections);

	ftxui::Component GetComponent() const override;
	std::string GetTitle() const override;

	std::function<void(const SConnection&)> OnConnectionSelected;

private:
	void CancelExternal();
	void Browse();
	void OpenDatabase();
	void SelectConnection(const SConnection& Connection);
	ftxui::Element RenderConnections() const;
	ftxui::Element RenderExternal() const;

	enum { ConfiguredView, ExternalView };
	int ActiveView;

	std::span<const SConnection> Connections;
	std::vector<CButtonView> ConnectButtons;
	CButtonView BackButton;
	CButtonView ExternalButton;
	std::string Error;
	CTextInputView PathInput;
	CButtonView BrowseButton;
	CButtonView CancelButton;
	CButtonView OpenButton;
	ftxui::Component Component;
};

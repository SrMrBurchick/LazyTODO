#pragma once

#include <span>
#include "Core/System/Connection/Types.h"
#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/PopUps/Base/IPopUpView.h"

class CConfiguredConnectionsPopUpView : public IPopUpView {
public:
	// Connections must remain valid while the dialog is open.
	explicit CConfiguredConnectionsPopUpView(std::span<const SConnection> Connections);

	ftxui::Component GetComponent() const override;
	std::string GetTitle() const override;

	std::function<void(const SConnection&)> OnConnectionSelected;

private:
	ftxui::Element Render() const;

	std::span<const SConnection> Connections;
	std::vector<CButtonView> ConnectButtons;
	CButtonView BackButton;
	ftxui::Component Component;
};

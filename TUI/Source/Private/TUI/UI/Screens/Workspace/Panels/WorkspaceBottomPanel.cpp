#include "TUI/UI/Screens/Workspace/Panels/WorkspaceBottomPanel.h"
#include "TUI/UI/Style/Theme.h"
#include <string>

void CWorkspaceBottomPanel::SetInputMode(EInputMode NewMode)
{
	InputMode = NewMode;
}

ftxui::Element CWorkspaceBottomPanel::Render(const char* Navigation) const
{
	using namespace ftxui;
	const bool bNormal = InputMode == EInputMode::Normal;
	return hbox({
		hbox({
			text(Navigation) | color(TUITheme::TEXT_SECONDARY) | xflex_shrink,
			TUITheme::Muted(text("n new   Ctrl+n choose type   Esc menu   ←/→ or Tab switch space   p new connection   q quit")) | xflex
		}) | xflex,
		text(bNormal ? " NORMAL " : " INSERT ") | bold
			| color(bNormal ? TUITheme::ACCENT_PRIMARY : TUITheme::STATUS_ACTIVE)
	}) | bgcolor(TUITheme::BG_PANEL);
}

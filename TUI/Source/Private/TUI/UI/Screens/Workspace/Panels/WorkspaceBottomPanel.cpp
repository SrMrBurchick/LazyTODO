#include "TUI/UI/Screens/Workspace/Panels/WorkspaceBottomPanel.h"
#include "TUI/UI/Style/Theme.h"
#include "TUI/UI/Components/Controls/TextInputView.h"
#include <string>

ftxui::Element CWorkspaceBottomPanel::Render(const char* Navigation, const char* Shortcuts) const
{
	using namespace ftxui;
	const bool bNormal = CTextInputView::GetInputMode() == EInputMode::Normal;
	return hbox({
		hbox({
			text(Navigation) | color(TUITheme::TEXT_SECONDARY) | xflex_shrink,
			TUITheme::Muted(text(Shortcuts)) | xflex
		}) | xflex,
		text(bNormal ? " NORMAL " : " INSERT ") | bold
			| color(bNormal ? TUITheme::ACCENT_PRIMARY : TUITheme::STATUS_ACTIVE)
	}) | bgcolor(TUITheme::BG_PANEL);
}

#include "TUI/UI/Screens/Workspace/Panels/WorkspaceBottomPanel.h"
#include <string>

void CWorkspaceBottomPanel::SetInputMode(EInputMode NewMode)
{
	InputMode = NewMode;
}

ftxui::Element CWorkspaceBottomPanel::Render(const char* Navigation) const
{
	using namespace ftxui;
	return hbox({
		text(std::string(Navigation) + "←/→ or Tab switch space   q quit") | dim | xflex,
		text(InputMode == EInputMode::Normal ? " NORMAL " : " INSERT ") | bold
	});
}

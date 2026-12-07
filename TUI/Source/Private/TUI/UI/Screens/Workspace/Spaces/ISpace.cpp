#include "TUI/UI/Screens/Workspace/Spaces/ISpace.h"
#include "TUI/UI/Style/Theme.h"

ftxui::Element ISpace::RenderBody()
{
	return ftxui::ComponentBase::OnRender();
}

ftxui::Element ISpace::OnRender()
{
	using namespace ftxui;

	const bool bFocused = Focused();
	auto Title = text(GetTitle()) | color(TUITheme::TODO_HEADER_FG);
	if (bFocused) {
		Title = Title | bold;
	}
	return vbox({Title, separator() | color(TUITheme::BORDER_DIM), RenderBody() | yflex})
		| borderStyled(LIGHT, bFocused ? TUITheme::SELECTED_SECTION_COLOR : TUITheme::BORDER_NORMAL)
		| bgcolor(TUITheme::BG_PANEL);
}

#include "TUI/UI/Screens/Workspace/Spaces/ISpace.h"

ftxui::Element ISpace::RenderBody()
{
	return ftxui::ComponentBase::OnRender();
}

ftxui::Element ISpace::OnRender()
{
	using namespace ftxui;

	const bool bFocused = Focused();
	const auto Accent = Color::RGB(167, 199, 190);
	auto Title = text(GetTitle());
	if (bFocused) {
		Title = Title | bold | color(Accent);
	}
	return vbox({Title, separator(), RenderBody() | yflex})
		| borderStyled(LIGHT, bFocused ? Accent : Color::RGB(76, 82, 88));
}

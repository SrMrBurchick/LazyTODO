#include "TUI/UI/Views/Overview/UpcomingEventsView.h"
#include "TUI/UI/Style/Theme.h"
ftxui::Element CUpcomingEventsView::OnRender()
{
	using namespace ftxui;
	return window(text(" Upcoming ") | color(TUITheme::ACCENT_PRIMARY),
			   hbox({text(" "), paragraph("No upcoming events") | color(TUITheme::TEXT_MUTED) | flex, text(" ")}),
			   LIGHT) |
		   color(TUITheme::BORDER_NORMAL) | bgcolor(TUITheme::BG_PANEL);
}

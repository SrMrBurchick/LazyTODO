#include "TUI/UI/Views/Overview/TodayAgendaView.h"
#include "TUI/UI/Style/Theme.h"
ftxui::Element CTodayAgendaView::OnRender()
{
	using namespace ftxui;
	return window(text(" Today's Agenda ") | color(TUITheme::ACCENT_PRIMARY),
			   hbox({text(" "), paragraph("Nothing scheduled for today") | color(TUITheme::TEXT_MUTED) | flex,
				   text(" ")}),
			   LIGHT) |
		   color(TUITheme::BORDER_NORMAL) | bgcolor(TUITheme::BG_PANEL);
}

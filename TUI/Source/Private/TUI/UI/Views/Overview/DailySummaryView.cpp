#include "TUI/UI/Views/Overview/DailySummaryView.h"
#include "TUI/UI/Style/Theme.h"
#include <ctime>
ftxui::Element CDailySummaryView::OnRender()
{
	using namespace ftxui;
	const auto Now = std::time(nullptr);
	const auto Today = *std::localtime(&Now);
	char Date[80];
	std::strftime(Date, sizeof(Date), "%A, %B %d", &Today);
	auto Metric = [](const char* Label) {
		return vbox({text(Label) | color(TUITheme::TEXT_SECONDARY), text("--") | color(TUITheme::TEXT_PRIMARY)}) |
			   xflex;
	};
	return window(text(std::string(" ") + Date + " ") | color(TUITheme::ACCENT_PRIMARY),
			   hbox({text(" "), Metric("Today"), Metric("Overdue"), Metric("Upcoming"), text(" ")}), LIGHT) |
		   color(TUITheme::BORDER_NORMAL) | bgcolor(TUITheme::BG_PANEL);
}

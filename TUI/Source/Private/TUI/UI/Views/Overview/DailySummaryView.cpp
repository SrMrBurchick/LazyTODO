#include "TUI/UI/Views/Overview/DailySummaryView.h"
#include "TUI/UI/Style/Theme.h"
#include <format>

void CDailySummaryView::SetSummary(std::chrono::year_month_day Date, std::size_t Today, std::size_t Overdue, std::size_t Upcoming)
{
	Title = std::format(" {:%A, %B %d} ", Date);
	TodayCount = Today;
	OverdueCount = Overdue;
	UpcomingCount = Upcoming;
}

ftxui::Element CDailySummaryView::OnRender()
{
	using namespace ftxui;
	auto Metric = [](const char* Label, std::size_t Count, Color ValueColor) {
		return vbox({text(Label) | color(TUITheme::TEXT_SECONDARY),
			text(std::to_string(Count)) | color(Count ? ValueColor : TUITheme::TEXT_MUTED)}) | xflex;
	};
	return window(text(Title) | color(TUITheme::ACCENT_PRIMARY),
		hbox({text(" "), Metric("Today", TodayCount, TUITheme::TEXT_PRIMARY),
			Metric("Overdue", OverdueCount, TUITheme::STATUS_ERROR),
			Metric("Upcoming", UpcomingCount, TUITheme::ACCENT_PRIMARY), text(" ")}), LIGHT)
		| color(TUITheme::BORDER_NORMAL) | bgcolor(TUITheme::BG_PANEL);
}

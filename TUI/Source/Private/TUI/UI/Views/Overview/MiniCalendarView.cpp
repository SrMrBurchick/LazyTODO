#include "TUI/UI/Views/Overview/MiniCalendarView.h"
#include "TUI/UI/Style/Theme.h"
#include <chrono>
#include <ctime>
#include <format>

ftxui::Element CMiniCalendarView::OnRender()
{
	using namespace ftxui;
	using namespace std::chrono;
	const auto Now = std::time(nullptr);
	const auto Local = *std::localtime(&Now);
	const year_month_day Today{year{Local.tm_year + 1900}, month{static_cast<unsigned>(Local.tm_mon + 1)},
		day{static_cast<unsigned>(Local.tm_mday)}};
	const auto First = Today.year() / Today.month() / 1;
	const unsigned Offset = weekday{sys_days{First}}.iso_encoding() - 1;
	const unsigned Days = static_cast<unsigned>((Today.year() / Today.month() / last).day());
	char Month[40];
	std::strftime(Month, sizeof(Month), "%B %Y", &Local);
	Elements Rows{text("Mo Tu We Th Fr Sa Su") | color(TUITheme::TEXT_SECONDARY)};
	for (unsigned Week = 0; Week < (Offset + Days + 6) / 7; ++Week) {
		Elements Cells;
		for (unsigned Column = 0; Column < 7; ++Column) {
			const int Day = static_cast<int>(Week * 7 + Column) - static_cast<int>(Offset) + 1;
			auto Cell = text(Day > 0 && Day <= static_cast<int>(Days) ? std::format("{:2}", Day) : "  ");
			if (Day == Local.tm_mday)
				Cell = TUITheme::Selected(std::move(Cell));
			else
				Cell = Cell | color(TUITheme::TEXT_PRIMARY);
			Cells.push_back(std::move(Cell));
			if (Column != 6)
				Cells.push_back(text(" "));
		}
		Rows.push_back(hbox(std::move(Cells)));
	}
	return window(text(std::string(" ") + Month + " ") | color(TUITheme::ACCENT_PRIMARY),
			   hbox({text(" "), vbox(std::move(Rows)) | xflex, text(" ")}), LIGHT) |
		   color(TUITheme::BORDER_NORMAL) | bgcolor(TUITheme::BG_PANEL);
}

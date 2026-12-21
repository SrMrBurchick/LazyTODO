#include "TUI/UI/Views/Overview/MiniCalendarView.h"
#include "TUI/UI/Style/Icons.h"
#include "Core/UI/ViewModel/Domain/EntityViewModel.h"
#include <algorithm>
#include <format>

void CMiniCalendarView::SetDate(std::chrono::year_month_day Date, std::chrono::year_month_day LocalToday)
{
	SelectedDate = Date;
	Today = LocalToday;
}

void CMiniCalendarView::SetIndicators(const TScheduledOccurrences& Occurrences)
{
	Indicators.fill(EIndicator::None);
	for (const auto& Occurrence : Occurrences) {
		const auto Date = Occurrence.Date;
		if (!Date.ok() || Date.year() != SelectedDate.year() || Date.month() != SelectedDate.month()) continue;
		const auto Model = Occurrence.Task.lock();
		if (!Model || !Model->HasSource()) continue;

		// A day is green only if every supplied occurrence is complete.
		auto& Indicator = Indicators[unsigned(Date.day()) - 1];
		auto Mark = EIndicator::Completed;
		if (Occurrence.State != EEntityState::Completed) {
			if (Model->Priority.GetData() == EPriority::High) Mark = EIndicator::High;
			else Mark = Occurrence.Type == EScheduleType::Periodic ? EIndicator::Periodic : EIndicator::Delayed;
		}
		Indicator = std::max(Indicator, Mark);
	}
}

bool CMiniCalendarView::OnEvent(ftxui::Event Input)
{
	using namespace std::chrono;
	using ftxui::Event;
	if (!Focused() || !SelectedDate.ok()) return false;
	auto Date = SelectedDate;
	if (Input == Event::Character('h')) Date = sys_days(Date) - days{1};
	else if (Input == Event::Character('l')) Date = sys_days(Date) + days{1};
	else if (Input == Event::Character('j')) Date = sys_days(Date) + weeks{1};
	else if (Input == Event::Character('k')) Date = sys_days(Date) - weeks{1};
	else if (Input == Event::Character('t')) Date = Today;
	else if (Input == Event::Character('[') || Input == Event::Character(']')) {
		Date += months{Input == Event::Character(']') ? 1 : -1};
		if (!Date.ok()) Date = Date.year() / Date.month() / last;
	} else return false;
	if (OnDateSelected) OnDateSelected(Date);
	return true;
}

ftxui::Element CMiniCalendarView::OnRender()
{
	using namespace ftxui;
	using namespace std::chrono;
	if (!SelectedDate.ok()) return text("");
	const auto Month = SelectedDate.year() / SelectedDate.month();
	const unsigned Offset = weekday{sys_days{Month / 1}}.iso_encoding() - 1;
	const unsigned Days = unsigned((Month / last).day());
	Elements Rows{text("Mo Tu We Th Fr Sa Su") | color(TUITheme::TEXT_SECONDARY)};
	for (unsigned Week = 0; Week < (Offset + Days + 6) / 7; ++Week) {
		Elements Cells;
		for (unsigned Column = 0; Column < 7; ++Column) {
			const int Day = static_cast<int>(Week * 7 + Column) - static_cast<int>(Offset) + 1;
			if (Day < 1 || Day > static_cast<int>(Days)) {
				Cells.push_back(text("   "));
				continue;
			}
			const auto Date = Month / Day;
			auto Cell = text(std::format("{:2}", Day));
			if (Date == SelectedDate) Cell = TUITheme::Selected(std::move(Cell));
			else Cell = std::move(Cell) | color(TUITheme::TEXT_PRIMARY);
			if (Date == Today) Cell = std::move(Cell) | color(TUITheme::ACCENT_BRIGHT) | underlined;
			Cells.push_back(std::move(Cell));

			auto Mark = text(TUIIcons::Occurrence);
			switch (Indicators[Day - 1]) {
			case EIndicator::None: Mark = text(" "); break;
			case EIndicator::Completed: Mark |= color(TUITheme::STATUS_COMPLETED); break;
			case EIndicator::Periodic: Mark |= color(TUITheme::PERIODIC_COLOR); break;
			case EIndicator::Delayed: Mark |= color(TUITheme::DELAYED_COLOR); break;
			case EIndicator::High: Mark = text(TUIIcons::HighPriority) | color(TUITheme::HIGH_PRIORITY_COLOR); break;
			}
			Cells.push_back(std::move(Mark));
		}
		Rows.push_back(hbox(std::move(Cells)));
	}
	return window(text(std::format(" {:%B %Y} ", SelectedDate)) | color(TUITheme::ACCENT_PRIMARY),
		hbox({text(" "), vbox(std::move(Rows)) | xflex}), LIGHT)
		| color(Focused() ? TUITheme::BORDER_ACTIVE : TUITheme::BORDER_NORMAL) | bgcolor(TUITheme::BG_PANEL);
}

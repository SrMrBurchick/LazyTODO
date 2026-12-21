#pragma once
#include "TUI/UI/Views/Overview/ScheduledOccurrence.h"
#include <array>

class CMiniCalendarView : public ftxui::ComponentBase {
public:
	void SetDate(std::chrono::year_month_day Date, std::chrono::year_month_day Today);
	void SetIndicators(const TScheduledOccurrences& Occurrences);
	std::function<void(std::chrono::year_month_day)> OnDateSelected;

private:
	bool Focusable() const override { return true; }
	bool OnEvent(ftxui::Event Input) override;
	ftxui::Element OnRender() override;
	enum class EIndicator { None, Completed, Periodic, Delayed, High };
	std::array<EIndicator, 31> Indicators{};
	std::chrono::year_month_day SelectedDate{};
	std::chrono::year_month_day Today{};
};

#pragma once
#include "ftxui/component/component_base.hpp"
#include <chrono>

class CDailySummaryView : public ftxui::ComponentBase {
public:
	void SetSummary(std::chrono::year_month_day Date, std::size_t Today, std::size_t Overdue, std::size_t Upcoming);

private:
	ftxui::Element OnRender() override;
	std::string Title;
	std::size_t TodayCount = 0;
	std::size_t OverdueCount = 0;
	std::size_t UpcomingCount = 0;
};

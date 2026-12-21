#pragma once
#include "TUI/UI/Views/Overview/ScheduledOccurrence.h"

class CUpcomingEventsView : public ftxui::ComponentBase {
public:
	CUpcomingEventsView();
	void SetOccurrences(TScheduledOccurrences Occurrences);
	std::function<void(std::chrono::year_month_day)> OnDateSelected;

private:
	ftxui::Element OnRender() override;
	std::shared_ptr<TListView<SScheduledOccurrence>> List;
};

#pragma once
#include "TUI/UI/Views/Overview/ScheduledOccurrence.h"

class CTodayAgendaView : public ftxui::ComponentBase {
public:
	CTodayAgendaView();
	void SetOccurrences(std::chrono::year_month_day Date, bool bToday, TScheduledOccurrences Occurrences);
	std::function<void(SScheduledOccurrence)> OnOpen;
	std::function<void(SScheduledOccurrence)> OnComplete;

private:
	ftxui::Element OnRender() override;
	bool OnEvent(ftxui::Event Input) override;
	std::shared_ptr<TListView<SScheduledOccurrence>> List;
	std::string Title = "Today's Agenda";
	bool bIsToday = true;
};

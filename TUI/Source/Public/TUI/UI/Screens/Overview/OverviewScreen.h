#pragma once
#include "TUI/UI/Screens/Workspace/Panels/WorkspaceBottomPanel.h"
#include "TUI/UI/Screens/Workspace/Panels/WorkspaceTopPanel.h"
#include "ftxui/component/component_base.hpp"
#include "TUI/UI/Views/Overview/ScheduledOccurrence.h"
#include "Core/System/Error.h"
#include <functional>
class CNavigationView;
class CDailySummaryView;
class CTodayAgendaView;
class CActiveProjectsView;
class CMiniCalendarView;
class CUpcomingEventsView;
class CWorkspaceViewModel;
class CSavingComponentViewModel;

class COverviewScreen : public ftxui::ComponentBase {
public:
	COverviewScreen();
	// Both ViewModels must outlive this binding.
	void BindToSource(CWorkspaceViewModel* Source, CSavingComponentViewModel* SavingSource);
	void RefreshScheduledContent();
	std::function<void()> OnWorkspaceRequested;
	std::function<void()> OnMainMenuRequested;

private:
	TScheduledOccurrences GetScheduledTasksForDate(std::chrono::year_month_day Date) const;
	TScheduledOccurrences GetScheduledTasksForRange(std::chrono::year_month_day StartDate, std::chrono::year_month_day EndDate) const;
	TScheduledOccurrences GetOverdueTasks() const;
	TResult<void> CompleteScheduledTask(const SScheduledOccurrence& Occurrence);
	void OpenScheduledTask(const SScheduledOccurrence& Occurrence);
	void SelectDate(std::chrono::year_month_day Date);
	void RefreshCalendarIndicators();
	bool OnEvent(ftxui::Event Input) override;
	ftxui::Element OnRender() override;

	std::chrono::year_month_day Today{};
	std::chrono::year_month_day SelectedDate{};
	std::shared_ptr<CNavigationView> Navigation;
	std::shared_ptr<CDailySummaryView> Summary;
	std::shared_ptr<CTodayAgendaView> Agenda;
	std::shared_ptr<CActiveProjectsView> Projects;
	std::shared_ptr<CMiniCalendarView> Calendar;
	std::shared_ptr<CUpcomingEventsView> Upcoming;
	CWorkspaceTopPanel TopPanel;
	CWorkspaceBottomPanel BottomPanel;
};

#pragma once
#include "TUI/UI/Screens/Workspace/Panels/WorkspaceBottomPanel.h"
#include "TUI/UI/Screens/Workspace/Panels/WorkspaceTopPanel.h"
#include "ftxui/component/component_base.hpp"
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
	std::function<void()> OnWorkspaceRequested;
	std::function<void()> OnMainMenuRequested;

private:
	ftxui::Element OnRender() override;
	std::shared_ptr<CNavigationView> Navigation;
	std::shared_ptr<CDailySummaryView> Summary;
	std::shared_ptr<CTodayAgendaView> Agenda;
	std::shared_ptr<CActiveProjectsView> Projects;
	std::shared_ptr<CMiniCalendarView> Calendar;
	std::shared_ptr<CUpcomingEventsView> Upcoming;
	CWorkspaceTopPanel TopPanel;
	CWorkspaceBottomPanel BottomPanel;
};

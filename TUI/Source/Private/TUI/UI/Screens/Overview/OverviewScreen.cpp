#include "TUI/UI/Screens/Overview/OverviewScreen.h"
#include "TUI/UI/Style/Theme.h"
#include "TUI/UI/Views/Overview/ActiveProjectsView.h"
#include "TUI/UI/Views/Overview/DailySummaryView.h"
#include "TUI/UI/Views/Overview/MiniCalendarView.h"
#include "TUI/UI/Views/Overview/NavigationView.h"
#include "TUI/UI/Views/Overview/TodayAgendaView.h"
#include "TUI/UI/Views/Overview/UpcomingEventsView.h"
#include "ftxui/component/component.hpp"
#include "ftxui/dom/node.hpp"
#include <algorithm>
#include <ctime>

namespace {
std::chrono::year_month_day LocalDate()
{
	using namespace std::chrono;
	const auto Now = std::time(nullptr);
	const auto Local = *std::localtime(&Now);
	return year{Local.tm_year + 1900} / (Local.tm_mon + 1) / Local.tm_mday;
}

// Workspace dimensions, rather than child content, bound every Overview section.
class COverviewLayout : public ftxui::Node {
public:
	explicit COverviewLayout(ftxui::Elements Views) : Node(std::move(Views))
	{
	}
	void ComputeRequirement() override
	{
		Node::ComputeRequirement();
		requirement_.min_x = 0;
		requirement_.min_y = 0;
		requirement_.flex_grow_x = requirement_.flex_grow_y = 1;
	}
	void SetBox(ftxui::Box Area) override
	{
		Node::SetBox(Area);
		const int Width = std::max(0, Area.x_max - Area.x_min + 1);
		const int Height = std::max(0, Area.y_max - Area.y_min + 1);
		const int Gap = Width >= 6 ? 1 : 0;
		const int Left = std::min(std::max(8, Width * 15 / 100), Width / 4);
		const int Right = std::min(std::max(24, Width * 30 / 100), Width * 2 / 5);
		const int Middle = std::max(0, Width - Left - Right - Gap * 2);
		const int Summary = std::min(4, Height / 3);
		const int Projects = std::min(8, Height / 3);
		const int Agenda = Height - Summary - Projects;
		const int Calendar = std::min(9, std::max(0, Height - 3));
		auto Place = [&](int Index, int X, int Y, int W, int H) {
			children_[Index]->SetBox({Area.x_min + X, Area.x_min + X + W - 1, Area.y_min + Y, Area.y_min + Y + H - 1});
		};
		Place(0, 0, 0, Left, Height);
		Place(1, Left + Gap, 0, Middle, Summary);
		Place(2, Left + Gap, Summary, Middle, Agenda);
		Place(3, Left + Gap, Summary + Agenda, Middle, Projects);
		Place(4, Left + Gap + Middle + Gap, 0, Right, Calendar);
		Place(5, Left + Gap + Middle + Gap, Calendar, Right, Height - Calendar);
	}
};
} // namespace

COverviewScreen::COverviewScreen()
	: Navigation(ftxui::Make<CNavigationView>()), Summary(ftxui::Make<CDailySummaryView>()),
	  Agenda(ftxui::Make<CTodayAgendaView>()), Projects(ftxui::Make<CActiveProjectsView>()),
	  Calendar(ftxui::Make<CMiniCalendarView>()), Upcoming(ftxui::Make<CUpcomingEventsView>())
{
	Add(ftxui::Container::Horizontal({Navigation, Projects, Agenda, Calendar, Upcoming}));
	Calendar->OnDateSelected = [this](auto Date) { SelectDate(Date); };
	Upcoming->OnDateSelected = [this](auto Date) {
		SelectDate(Date);
		Calendar->TakeFocus();
	};
	Agenda->OnOpen = [this](const SScheduledOccurrence& Occurrence) { OpenScheduledTask(Occurrence); };
	Agenda->OnComplete = [this](const SScheduledOccurrence& Occurrence) {
		if (CompleteScheduledTask(Occurrence)) RefreshScheduledContent();
	};
	Navigation->OnNavigate = [this](EOverviewDestination Destination) {
		if (Destination == EOverviewDestination::Workspace && OnWorkspaceRequested)
			OnWorkspaceRequested();
		else if (Destination == EOverviewDestination::Calendar)
			Calendar->TakeFocus();
		else if (Destination == EOverviewDestination::MainMenu && OnMainMenuRequested)
			OnMainMenuRequested();
	};
}

void COverviewScreen::BindToSource(CWorkspaceViewModel* Source, CSavingComponentViewModel* SavingSource)
{
	TopPanel.BindToSource(Source, SavingSource);
	Projects->BindToSource(Source);
	RefreshScheduledContent();
}

TScheduledOccurrences COverviewScreen::GetScheduledTasksForDate(std::chrono::year_month_day Date) const
{
	// TODO: Request Core occurrences for this local date in display order.
	return {};
}

TScheduledOccurrences COverviewScreen::GetScheduledTasksForRange(std::chrono::year_month_day StartDate,
	std::chrono::year_month_day EndDate) const
{
	// TODO: Request Core occurrences for the inclusive local date range, preserving repeated tasks.
	return {};
}

TScheduledOccurrences COverviewScreen::GetOverdueTasks() const
{
	// TODO: Request active overdue occurrences as determined by Core.
	return {};
}

TResult<void> COverviewScreen::CompleteScheduledTask(const SScheduledOccurrence& Occurrence)
{
	// TODO: Ask Core to complete only this occurrence and return its result.
	return TError(SError{EErrorCode::Unknown, "Scheduled occurrence completion is unavailable."});
}

void COverviewScreen::OpenScheduledTask(const SScheduledOccurrence& Occurrence)
{
	// TODO: Route through CTUIUserInterface when Workspace can select a scheduled task by ViewModel.
}

void COverviewScreen::RefreshCalendarIndicators()
{
	using namespace std::chrono;
	const auto Month = SelectedDate.year() / SelectedDate.month();
	Calendar->SetIndicators(GetScheduledTasksForRange(Month / 1, Month / last));
}

void COverviewScreen::RefreshScheduledContent()
{
	using namespace std::chrono;
	const bool bFollowToday = !SelectedDate.ok() || SelectedDate == Today;
	Today = LocalDate();
	if (bFollowToday) SelectedDate = Today;

	auto Daily = GetScheduledTasksForDate(Today);
	auto NextWeek = GetScheduledTasksForRange(sys_days{Today} + days{1}, sys_days{Today} + days{7});
	Summary->SetSummary(Today, Daily.size(), GetOverdueTasks().size(), NextWeek.size());
	Upcoming->SetOccurrences(std::move(NextWeek));
	Agenda->SetOccurrences(SelectedDate, SelectedDate == Today,
		SelectedDate == Today ? std::move(Daily) : GetScheduledTasksForDate(SelectedDate));
	Calendar->SetDate(SelectedDate, Today);
	RefreshCalendarIndicators();
}

void COverviewScreen::SelectDate(std::chrono::year_month_day Date)
{
	if (!Date.ok()) return;
	const bool bMonthChanged = Date.year() != SelectedDate.year() || Date.month() != SelectedDate.month();
	SelectedDate = Date;
	Calendar->SetDate(Date, Today);
	Agenda->SetOccurrences(Date, Date == Today, GetScheduledTasksForDate(Date));
	if (bMonthChanged) RefreshCalendarIndicators();
}

bool COverviewScreen::OnEvent(ftxui::Event Input)
{
	if (!Focused()) return false;
	if (LocalDate() != Today) RefreshScheduledContent();
	return ComponentBase::OnEvent(Input);
}

ftxui::Element COverviewScreen::OnRender()
{
	using namespace ftxui;
	auto Content = std::make_shared<COverviewLayout>(Elements{Navigation->Render(), Summary->Render(), Agenda->Render(),
		Projects->Render(), Calendar->Render(), Upcoming->Render()});
	const char* NavigationHints = "j/k scroll  ";
	if (Navigation->Focused()) NavigationHints = "j/k navigate  Enter open  ";
	else if (Calendar->Focused()) NavigationHints = "h/l day  j/k week  [ ] month  t today  ";
	else if (Agenda->Focused()) NavigationHints = "j/k move  Enter open  Space complete  ";
	else if (Upcoming->Focused()) NavigationHints = "j/k move  Enter show date  ";
	return vbox({TopPanel.Render(), std::move(Content) | flex,
			   BottomPanel.Render(NavigationHints, "Tab switch  Esc menu  Ctrl+S Save  q quit")}) |
		   bgcolor(TUITheme::APP_BG) | color(TUITheme::TEXT_PRIMARY);
}

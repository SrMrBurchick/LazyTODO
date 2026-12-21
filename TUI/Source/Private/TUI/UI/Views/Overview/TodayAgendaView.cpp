#include "TUI/UI/Views/Overview/TodayAgendaView.h"
#include "ftxui/component/component.hpp"
#include <format>

CTodayAgendaView::CTodayAgendaView() : List(ftxui::Make<TListView<SScheduledOccurrence>>())
{
	List->SetRenderer([](const auto& Item, const auto& State) { return RenderOccurrence(Item.Data, State, false); });
	Add(List);
}

void CTodayAgendaView::SetOccurrences(std::chrono::year_month_day Date, bool bToday, TScheduledOccurrences Occurrences)
{
	bIsToday = bToday;
	Title = bToday ? "Today's Agenda" : std::format("{:%A, %B} {} — Agenda", Date, unsigned(Date.day()));
	List->SetItems(OccurrenceItems(std::move(Occurrences)));
}

bool CTodayAgendaView::OnEvent(ftxui::Event Input)
{
	using ftxui::Event;
	if (!Focused()) return false;
	if (Input == Event::Return || Input == Event::Character(' ')) {
		const auto* Item = List->GetSelectedItem();
		auto& Callback = Input == Event::Return ? OnOpen : OnComplete;
		if (Item && !Item->Data.Task.expired() && Callback) Callback(Item->Data);
		return true;
	}
	return ComponentBase::OnEvent(Input);
}

ftxui::Element CTodayAgendaView::OnRender()
{
	using namespace ftxui;
	auto Body = List->GetState().bEmpty
		? TUITheme::Muted(paragraph(bIsToday ? "Nothing scheduled for today" : "Nothing scheduled for this date"))
		: List->Render();
	return window(text(" " + Title + " ") | color(TUITheme::ACCENT_PRIMARY),
		hbox({text(" "), std::move(Body) | flex, text(" ")}), LIGHT)
		| color(Focused() ? TUITheme::BORDER_ACTIVE : TUITheme::BORDER_NORMAL) | bgcolor(TUITheme::BG_PANEL);
}

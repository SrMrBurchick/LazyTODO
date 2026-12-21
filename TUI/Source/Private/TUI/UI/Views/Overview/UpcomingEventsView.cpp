#include "TUI/UI/Views/Overview/UpcomingEventsView.h"
#include "ftxui/component/component.hpp"

CUpcomingEventsView::CUpcomingEventsView() : List(ftxui::Make<TListView<SScheduledOccurrence>>())
{
	List->SetRenderer([](const auto& Item, const auto& State) { return RenderOccurrence(Item.Data, State, true); });
	List->OnActivated = [this](const auto&) {
		const auto* Item = List->GetSelectedItem();
		if (Item && !Item->Data.Task.expired() && OnDateSelected) OnDateSelected(Item->Data.Date);
	};
	Add(List);
}

void CUpcomingEventsView::SetOccurrences(TScheduledOccurrences Occurrences)
{
	List->SetItems(OccurrenceItems(std::move(Occurrences)));
}

ftxui::Element CUpcomingEventsView::OnRender()
{
	using namespace ftxui;
	auto Body = List->GetState().bEmpty ? TUITheme::Muted(paragraph("No upcoming events")) : List->Render();
	return window(text(" Upcoming ") | color(TUITheme::ACCENT_PRIMARY),
		hbox({text(" "), std::move(Body) | flex, text(" ")}), LIGHT)
		| color(Focused() ? TUITheme::BORDER_ACTIVE : TUITheme::BORDER_NORMAL) | bgcolor(TUITheme::BG_PANEL);
}

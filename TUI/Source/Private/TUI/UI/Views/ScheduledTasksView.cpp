#include "TUI/UI/Views/ScheduledTasksView.h"
#include "TUI/UI/Style/Icons.h"
#include "Core/UI/ViewModel/Domain/EntityViewModel.h"
#include "ftxui/component/component.hpp"

namespace {
ftxui::Element RenderTask(const TListItem<SScheduledTaskListEntry>& Item, const SViewState& State)
{
	using namespace ftxui;
	const auto& Entry = Item.Data;
	const auto Model = Entry.ViewModel.lock();
	if (!Model || !Model->HasSource()) return TUITheme::Muted(text("<unavailable>"));

	const bool bPeriodic = Entry.IsPeriodic();
	const bool bHigh = Model->Priority.GetData() == EPriority::High;
	auto Schedule = std::visit([](const auto& View) { return View.Summary(); }, Entry.Inspector);
	auto Row = hbox({
		text(State.bSelected ? "> " : "  "),
		TUIIcons::Column(bPeriodic ? TUIIcons::PeriodicTask : TUIIcons::DelayedTask, TUITheme::ACCENT_PRIMARY),
		text(Model->Title.GetData()) | xflex, text(" "),
		TUIIcons::Column(bHigh ? TUIIcons::HighPriority : "", TUITheme::HIGH_PRIORITY_COLOR),
		text(std::move(Schedule)) | color(TUITheme::TEXT_SECONDARY) | notflex
	});
	return TUITheme::ListRow(std::move(Row), State.bSelected, State.bFocused);
}
}

std::string SScheduledTaskListEntry::TypeLabel() const
{
	return IsPeriodic() ? std::string(TUIIcons::PeriodicTask) + " Periodic" : std::string(TUIIcons::DelayedTask) + " Delayed";
}

CScheduledTasksView::CScheduledTasksView()
{
	for (auto& List : Lists) {
		List = ftxui::Make<TListView<SScheduledTaskListEntry>>();
		List->SetRenderer(RenderTask);
		Add(List);
	}
}

void CScheduledTasksView::SetItems(std::vector<SScheduledTaskListEntry> Entries)
{
	std::array<std::vector<TListItem<SScheduledTaskListEntry>>, Count> Items;
	for (auto& Entry : Entries) {
		auto Model = Entry.ViewModel.lock();
		if (!Model || !Model->HasSource() || Model->GetType() != EEntityType::Scheduled) continue;
		Items[All].push_back({Entry});
		Items[Entry.IsPeriodic() ? Periodic : Delayed].push_back({std::move(Entry)});
	}
	for (int Index = 0; Index < Count; ++Index) Lists[Index]->SetItems(std::move(Items[Index]));
}

const SScheduledTaskListEntry* CScheduledTasksView::GetSelectedItem() const
{
	const auto* Item = Lists[Tab]->GetSelectedItem();
	return Item ? &Item->Data : nullptr;
}

ftxui::Component CScheduledTasksView::ActiveChild()
{
	return Lists[Tab];
}

bool CScheduledTasksView::OnEvent(ftxui::Event Input)
{
	using ftxui::Event;
	if (!Focused()) return false;
	if (Input == Event::Character('[') || Input == Event::Character(']')) {
		Tab = (Tab + (Input == Event::Character(']') ? 1 : Count - 1)) % Count;
		return true;
	}
	return ActiveChild()->OnEvent(Input);
}

ftxui::Element CScheduledTasksView::OnRender()
{
	using namespace ftxui;
	static const std::array<std::string, Count> Labels{
		"All", std::string(TUIIcons::PeriodicTask) + " Periodic", std::string(TUIIcons::DelayedTask) + " Delayed"
	};
	static constexpr std::array Empty{"No scheduled tasks", "No periodic tasks", "No delayed tasks"};
	Elements Tabs;
	for (int Index = 0; Index < Count; ++Index) {
		auto Label = text(" " + Labels[Index] + " ");
		Tabs.push_back(Index == Tab ? TUITheme::Selected(std::move(Label)) : TUITheme::Muted(std::move(Label)));
	}
	auto Body = GetSelectedItem() ? ActiveChild()->Render() : TUITheme::Muted(text(Empty[Tab]));
	return vbox({hbox(std::move(Tabs)), std::move(Body) | flex});
}

#include "TUI/UI/Views/Overview/ScheduledOccurrence.h"
#include "TUI/UI/Style/Icons.h"
#include "Core/UI/ViewModel/Domain/EntityViewModel.h"
#include "ftxui/dom/node.hpp"
#include "ftxui/screen/string.hpp"
#include <algorithm>
#include <format>

namespace {
using namespace ftxui;

std::string Fit(std::string Value, int Width)
{
	if (Width <= 0) return {};
	std::ranges::replace(Value, '\n', ' ');
	auto Glyphs = Utf8ToGlyphs(Value);
	if (std::ssize(Glyphs) <= Width) return Value;
	// FTXUI stores an empty continuation cell after each double-width glyph.
	int End = Width - 1;
	if (End && Glyphs[End].empty()) --End;
	Value.clear();
	for (int Index = 0; Index < End; ++Index) Value += Glyphs[Index];
	return Value + "…";
}

std::string Duration(std::chrono::seconds Time)
{
	const auto Minutes = std::chrono::duration_cast<std::chrono::minutes>(Time).count();
	if (Minutes <= 0) return {};
	if (Minutes < 60) return std::format("{}m", Minutes);
	return std::format("{}h {}m", Minutes / 60, Minutes % 60);
}

// Use the actual list viewport, including after a terminal resize.
class COccurrenceRow : public Node {
public:
	COccurrenceRow(const SScheduledOccurrence& Item, bool Upcoming) : Occurrence(Item), bUpcoming(Upcoming) {}

	void ComputeRequirement() override
	{
		requirement_.min_y = 1;
		requirement_.flex_grow_x = 1;
	}

	void SetBox(Box Area) override
	{
		Node::SetBox(Area);
		const auto Model = Occurrence.Task.lock();
		if (!Model || !Model->HasSource()) {
			children_.clear();
			return;
		}
		const int Width = Area.x_max - Area.x_min + 1;
		const bool bPeriodic = Occurrence.Type == EScheduleType::Periodic;
		const bool bHigh = Model->Priority.GetData() == EPriority::High;
		const bool bTracked = !bUpcoming && Width >= 59;
		const bool bSchedule = !bUpcoming && Width >= 48;
		const bool bMissed = !bUpcoming && Width >= 32;
		const int DateWidth = bUpcoming && Width >= 18 ? 7 : 0;
		const int TitleWidth = Width - 10 - DateWidth - (bTracked ? 10 : 0) - (bSchedule ? 12 : 0) - (bMissed ? 5 : 0);

		Elements Cells;
		if (DateWidth) {
			Cells.push_back(text(std::format("{:2} {:%b} ", unsigned(Occurrence.Date.day()), Occurrence.Date))
				| color(TUITheme::TEXT_SECONDARY));
		}
		Cells.push_back(TUIIcons::Column(bPeriodic ? TUIIcons::PeriodicTask : TUIIcons::DelayedTask,
			bPeriodic ? TUITheme::PERIODIC_COLOR : TUITheme::DELAYED_COLOR));
		if (bSchedule) {
			Cells.push_back(text(Fit(bPeriodic ? Occurrence.Schedule : "Once", 11))
				| color(TUITheme::TEXT_SECONDARY) | size(WIDTH, EQUAL, 12));
		}
		Cells.push_back(text(Fit(Model->Title.GetData(), TitleWidth)) | xflex);
		Cells.push_back(text(" "));
		Cells.push_back(TUIIcons::Column(bHigh ? TUIIcons::HighPriority : "", TUITheme::HIGH_PRIORITY_COLOR));
		if (bTracked) {
			Cells.push_back(text(bPeriodic ? Duration(Occurrence.TimeSpent) : "") | color(TUITheme::TEXT_SECONDARY)
				| align_right | size(WIDTH, EQUAL, 9));
			Cells.push_back(text(" "));
		}
		if (bMissed) {
			auto Missed = bPeriodic && Occurrence.MissedCount > 0 ? std::format("×{}", Occurrence.MissedCount) : "";
			Cells.push_back(text(std::move(Missed)) | color(TUITheme::STATUS_ACTIVE) | align_right | size(WIDTH, EQUAL, 4));
			Cells.push_back(text(" "));
		}
		Cells.push_back(text(Occurrence.PreferredTime ? std::format("{:%H:%M}", *Occurrence.PreferredTime) : "")
			| color(TUITheme::TEXT_SECONDARY) | size(WIDTH, EQUAL, 5));
		children_ = {hbox(std::move(Cells))};
		children_.front()->ComputeRequirement();
		children_.front()->SetBox(Area);
	}

private:
	SScheduledOccurrence Occurrence;
	bool bUpcoming;
};
}

std::vector<TListItem<SScheduledOccurrence>> OccurrenceItems(TScheduledOccurrences Occurrences)
{
	std::vector<TListItem<SScheduledOccurrence>> Items;
	Items.reserve(Occurrences.size());
	for (auto& Occurrence : Occurrences) {
		const auto Model = Occurrence.Task.lock();
		if (Model && Model->HasSource() && Occurrence.Date.ok()) Items.push_back({std::move(Occurrence)});
	}
	return Items;
}

ftxui::Element RenderOccurrence(const SScheduledOccurrence& Occurrence, const SViewState& State, bool bUpcoming)
{
	return TUITheme::ListRow(std::make_shared<COccurrenceRow>(Occurrence, bUpcoming), State.bSelected, State.bFocused);
}

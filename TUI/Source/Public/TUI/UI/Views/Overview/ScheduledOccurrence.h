#pragma once

#include "Core/Domain/Scheduled/Types.h"
#include "Core/Domain/Types.h"
#include "TUI/UI/Components/ListView.h"

class CEntityViewModel;

// A row represents one occurrence. The same task can appear on multiple dates.
struct SScheduledOccurrence {
	std::weak_ptr<CEntityViewModel> Task;
	EScheduleType Type{};
	std::chrono::year_month_day Date{};
	std::optional<std::chrono::seconds> PreferredTime;
	std::string Schedule;
	std::optional<EEntityState> State;
	std::chrono::seconds TimeSpent{};
	int MissedCount = 0;
};

using TScheduledOccurrences = std::vector<SScheduledOccurrence>;

std::vector<TListItem<SScheduledOccurrence>> OccurrenceItems(TScheduledOccurrences Occurrences);
ftxui::Element RenderOccurrence(const SScheduledOccurrence& Occurrence, const SViewState& State, bool bUpcoming);

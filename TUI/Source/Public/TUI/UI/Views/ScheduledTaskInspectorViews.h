#pragma once

#include "Core/Domain/Scheduled/Types.h"
#include "ftxui/dom/elements.hpp"
#include <functional>
#include <vector>

// Presentation callbacks read the selected ViewModel without retaining its source.
class CPeriodicTaskInspectorView {
public:
	std::function<std::vector<SPeriod>()> Periods;
	std::function<int()> TotalCount;
	std::function<int()> MissedCount;
	std::function<std::chrono::seconds()> TimeSpent;

	std::string Summary() const;
	ftxui::Element Render() const;
};

class CDelayedTaskInspectorView {
public:
	std::function<SScheduleDate()> Date;

	std::string Summary() const;
	ftxui::Element Render() const;
};

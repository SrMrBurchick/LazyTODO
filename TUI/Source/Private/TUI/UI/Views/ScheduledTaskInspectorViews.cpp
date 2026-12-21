#include "TUI/UI/Views/ScheduledTaskInspectorViews.h"
#include "TUI/UI/Style/Theme.h"
#include <algorithm>
#include <format>

namespace {
using namespace ftxui;

std::string Time(const SScheduleDate& Date)
{
	return Date.PreferredTime ? std::format("{:%H:%M}", *Date.PreferredTime) : "";
}

std::string PeriodLabel(const SPeriod& Period, bool bCompact)
{
	const auto Date = Period.Date.Date;
	switch (Period.Type) {
	case EPeriodType::Day:
		return "Daily";
	case EPeriodType::Week:
		if (!Date.ok()) return "Weekly";
		return bCompact ? std::format("{:%a}", Date) : std::format("{:%A}", Date);
	case EPeriodType::Month:
		return Date.ok() ? std::format("Monthly · {}", unsigned(Date.day())) : "Monthly";
	}
	return {};
}

Element Detail(std::string Label, std::string Value, Color ValueColor = TUITheme::TEXT_PRIMARY)
{
	return hbox({text(std::move(Label)) | color(TUITheme::TEXT_SECONDARY) | xflex,
		text(std::move(Value)) | color(ValueColor)});
}
}

std::string CPeriodicTaskInspectorView::Summary() const
{
	if (!Periods) return {};
	const auto Rules = Periods();
	if (Rules.empty()) return {};
	const auto& First = Rules.front().Date;
	const bool bCommonTime = std::ranges::all_of(Rules, [&](const SPeriod& Rule) {
		return Rule.Date.PreferredTime == First.PreferredTime;
	});
	std::string Result;
	// Keep the short summary bounded. The Inspector lists every rule.
	const std::size_t Visible = std::min<std::size_t>(Rules.size(), bCommonTime ? 2 : 1);
	for (std::size_t Index = 0; Index < Visible; ++Index) {
		if (Index) Result += ", ";
		Result += PeriodLabel(Rules[Index], true);
	}
	if (First.PreferredTime) Result += " · " + Time(First);
	if (Rules.size() > Visible) Result += std::format(" +{}", Rules.size() - Visible);
	return Result;
}

ftxui::Element CPeriodicTaskInspectorView::Render() const
{
	using namespace ftxui;
	Elements Rows{TUITheme::Title(text("Schedule"))};
	if (Periods) {
		for (const auto& Period : Periods()) {
			Rows.push_back(Detail(PeriodLabel(Period, false), Time(Period.Date)));
		}
	}
	if (TotalCount || MissedCount || TimeSpent) Rows.push_back(TUITheme::Title(text("Statistics")));
	if (TotalCount) Rows.push_back(Detail("Total", std::to_string(TotalCount())));
	if (MissedCount) {
		const int Missed = MissedCount();
		Rows.push_back(Detail("Missed", std::to_string(Missed), Missed ? TUITheme::STATUS_ACTIVE : TUITheme::TEXT_PRIMARY));
	}
	if (TimeSpent) {
		const auto Minutes = std::chrono::duration_cast<std::chrono::minutes>(TimeSpent()).count();
		Rows.push_back(Detail("Time spent", std::format("{}h {}m", Minutes / 60, Minutes % 60)));
	}
	return vbox(std::move(Rows));
}

std::string CDelayedTaskInspectorView::Summary() const
{
	if (!Date) return {};
	const auto Schedule = Date();
	if (!Schedule.Date.ok()) return {};
	auto Result = std::format("{} {:%b}", unsigned(Schedule.Date.day()), Schedule.Date);
	if (Schedule.PreferredTime) Result += " · " + Time(Schedule);
	return Result;
}

ftxui::Element CDelayedTaskInspectorView::Render() const
{
	using namespace ftxui;
	Elements Rows{TUITheme::Title(text("Schedule"))};
	if (Date) {
		const auto Schedule = Date();
		if (Schedule.Date.ok()) {
			Rows.push_back(Detail("Date", std::format("{} {:%b %Y}", unsigned(Schedule.Date.day()), Schedule.Date)));
		}
		if (Schedule.PreferredTime) Rows.push_back(Detail("Time", Time(Schedule)));
	}
	return vbox(std::move(Rows));
}

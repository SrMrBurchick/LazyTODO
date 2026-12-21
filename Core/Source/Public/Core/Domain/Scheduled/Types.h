#pragma once
#include <chrono>
#include <optional>

enum class EScheduleType {
	Periodic = 0,
	Delayed
};

enum class ESchedulePolicy {
	Skip = 0,
	Wait
};

enum class EPeriodType {
	Day,
	Week,
	Month
};

struct SScheduleDate {
	std::chrono::year_month_day Date{};
	std::optional<std::chrono::seconds> PreferredTime;

	bool operator==(const SScheduleDate&) const = default;
};

struct SPeriod {
	int Id = -1;
	EPeriodType Type;
	SScheduleDate Date;

	bool operator==(const SPeriod& Other) const {
		return Type == Other.Type
		&& Date == Other.Date;
	}

	SPeriod& operator=(const SPeriod& Other) = default;
};

struct STimeSession {
	int Id = -1;
	int TaskId = -1;

	std::chrono::sys_seconds StartTime;
	std::optional<std::chrono::sys_seconds> EndTime;

	bool IsValid() const {
		return TaskId > 0;
	}
};

#pragma once
#include "Core/Domain/Scheduled/Base/ScheduledTask.h"
#include "Core/Domain/Scheduled/Types.h"
#include "Core/System/Error.h"
#include <vector>

class CPeriodicTask : public CScheduledTask {
public:
	using TSessionsArray = std::vector<STimeSession>;
	using TPeriodsArray = std::vector<SPeriod>;
public:
	CPeriodicTask();
	virtual ~CPeriodicTask() = default;

public:
	int GetTotalCount() const { return TotalCount; }
	int GetMissedCount() const { return MissedCount; }
	const TSessionsArray& GetSessions() const { return TimeSessions; }
	const TPeriodsArray& GetPeriods() const { return Periods; }

	TResult<void> StartSession();
	TResult<void> StopSession();

	TResult<void> AddPeriod(SPeriod NewPeriod);
	TResult<void> RemovePeriod(int PeriodId);

protected:
	bool HasActiveSession() const;

private:
	int TotalCount = 0;
	int MissedCount = 0;
	TSessionsArray TimeSessions;
	TPeriodsArray Periods;
};

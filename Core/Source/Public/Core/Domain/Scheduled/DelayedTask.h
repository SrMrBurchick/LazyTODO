#pragma once
#include "Core/Domain/Scheduled/Base/ScheduledTask.h"

class CDelayedTask : CScheduledTask {
public:
	CDelayedTask();
	virtual ~CDelayedTask() = default;

public:
	const SScheduleDate& GetDate() const { return Date; }
	void SetDate(SScheduleDate NewDate);

private:
	SScheduleDate Date;
};

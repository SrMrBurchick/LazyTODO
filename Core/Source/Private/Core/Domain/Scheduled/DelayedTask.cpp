#include "Core/Domain/Scheduled/DelayedTask.h"

CDelayedTask::CDelayedTask() : CScheduledTask(EScheduleType::Delayed) {}

void CDelayedTask::SetDate(SScheduleDate NewDate)
{
	bIsDirty |= Date != NewDate;
	Date = NewDate;
}

#include "Core/Domain/Scheduled/Base/ScheduledTask.h"

CScheduledTask::CScheduledTask(EScheduleType InScheduleType)
	: CEntity(EEntityType::Scheduled), ScheduleType(InScheduleType)
{
}

void CScheduledTask::SetSchedulePolicy(ESchedulePolicy NewPolicy)
{
	bIsDirty |= NewPolicy != Policy;
	Policy = NewPolicy;
}

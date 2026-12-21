#pragma once
#include "Core/Domain/Base/Entity.h"
#include "Core/Domain/Scheduled/Types.h"

class CScheduledTask : public CEntity {
public:
	explicit CScheduledTask(EScheduleType InScheduleType);
	virtual ~CScheduledTask() = default;

public:
	void SetSchedulePolicy(ESchedulePolicy NewPolicy);

	EScheduleType GetScheduleType() const { return ScheduleType; }
	ESchedulePolicy GetSchedulePolicy() const { return Policy; }

protected:
	EScheduleType ScheduleType;
	ESchedulePolicy Policy = ESchedulePolicy::Skip;
};

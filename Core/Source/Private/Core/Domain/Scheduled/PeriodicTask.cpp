#include "Core/Domain/Scheduled/PeriodicTask.h"

CPeriodicTask::CPeriodicTask() : CScheduledTask(EScheduleType::Periodic) {}

TResult<void> CPeriodicTask::StartSession()
{
	if (HasActiveSession()) {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = "Session is already active"
		});
	}

	const auto Now = std::chrono::floor<std::chrono::seconds>(
		std::chrono::system_clock::now()
	);

	TimeSessions.push_back(STimeSession{
		.TaskId = Id,
		.StartTime = Now,
		.EndTime = std::nullopt
	});

	bIsDirty = true;

	return {};
}

TResult<void> CPeriodicTask::StopSession()
{
	if (!HasActiveSession()) {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = "No active session"
		});
	}

	TimeSessions.back().EndTime = std::chrono::floor<std::chrono::seconds>(
		std::chrono::system_clock::now()
	);

	bIsDirty = true;

	return {};
}

TResult<void> CPeriodicTask::AddPeriod(SPeriod NewPeriod)
{
	return {};
}

TResult<void> CPeriodicTask::RemovePeriod(int PeriodId)
{
	return {};
}

bool CPeriodicTask::HasActiveSession() const
{
	return !TimeSessions.empty() && !TimeSessions.back().EndTime.has_value();
}

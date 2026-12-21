#pragma once

enum class EEntityType {
	Project = 0,
	Task,
	SubTask,
	Scheduled,
	Unknown
};

enum class EEntityState {
	TODO = 0,
	InProgress,
	Completed
};

enum class EPriority {
	Normal = 0,
	High
};

struct SEntityRef {
	int Id = -1;
	EEntityType Type = EEntityType::Unknown;
};

struct SEntityMetrics {
    int TotalCount = 0;
    int InProgressCount = 0;
    int TODOCount = 0;
    int CompletedCount = 0;

    float GetCompletedPercentage() const
    {
        return GetPercentage(CompletedCount);
    }

    float GetInProgressPercentage() const
    {
        return GetPercentage(InProgressCount);
    }

    float GetTODOPercentage() const
    {
        return GetPercentage(TODOCount);
    }

    void Add(EEntityState InState)
    {
        ++TotalCount;

        switch (InState) {
            case EEntityState::TODO:
                ++TODOCount;
                break;
            case EEntityState::InProgress:
                ++InProgressCount;
                break;
            case EEntityState::Completed:
                ++CompletedCount;
                break;
        }
    }

    SEntityMetrics& operator+=(const SEntityMetrics& Other)
    {
        TotalCount += Other.TotalCount;
        InProgressCount += Other.InProgressCount;
        TODOCount += Other.TODOCount;
        CompletedCount += Other.CompletedCount;

        return *this;
    }

private:
    float GetPercentage(int InCount) const
    {
        return TotalCount > 0 ? static_cast<float>(InCount) * 100.0f / TotalCount : 0.0f;
    }
};

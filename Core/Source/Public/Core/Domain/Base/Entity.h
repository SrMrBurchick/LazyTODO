#pragma once
#include <string>
#include <cstring>
#include <functional>
#include "Core/Domain/Types.h"

class CEntity {
public:
	using FOnBeginDestroyDelegate = std::function<void()>;
public:
	explicit CEntity(EEntityType InType)
	: Type{InType}
	{}

	virtual ~CEntity() {
		if (OnBeginDestroy) {
			OnBeginDestroy();
		}
	}

	const EEntityType GetType() const { return Type; }
	static inline EEntityType EntityTypeFromString(const char* String)
	{
		if (!String) {
			return EEntityType::Unknown;
		}

		if (strcmp(String, "project") == 0) {
			return EEntityType::Project;
		}

		if (strcmp(String, "task") == 0) {
			return EEntityType::Task;
		}

		if (strcmp(String, "subtask") == 0) {
			return EEntityType::SubTask;
		}

		return EEntityType::Unknown;
	}

	void SetName(const std::string& NewName)
	{
		bIsDirty |= Name != NewName;
		Name = NewName;
	}

	void SetDescription(const std::string& NewDescription)
	{
		bIsDirty |= Description != NewDescription;
		Description = NewDescription;
	}

	void SetState(const EEntityState& NewState)
	{
		bIsDirty |= State != NewState;
		State = NewState;
	}

	void SetPrioruty(const EPriority NewPriority)
	{
		bIsDirty |= Priority != NewPriority;
		Priority = NewPriority;
	}

	inline bool IsDirty() const { return bIsDirty; }
	void ResetDirty()
	{
		bIsDirty = false;
	}


public:
	virtual SEntityMetrics GetMetrics() const {
		SEntityMetrics Metrics;
		Metrics.Add(State);
		return Metrics;
	}

	virtual SEntityMetrics GetChildrenMetrics() const = 0;

public:
	FOnBeginDestroyDelegate OnBeginDestroy;

public:
	int Id = -1;
	std::string Name;
	std::string Description;
	EEntityState State = EEntityState::TODO;
	EPriority Priority = EPriority::Normal;

protected:
	EEntityType Type;
	bool bIsDirty = false;

};

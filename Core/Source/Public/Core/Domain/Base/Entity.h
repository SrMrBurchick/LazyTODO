#pragma once
#include <string>
#include <cstring>
#include <functional>

enum class EEntityType {
	Project = 0,
	Task,
	SubTask,
	Unknown
};

enum class EEntityState {
	TODO = 0,
	InProgress,
	Completed
};

struct SEntityRef {
	int Id = -1;
	EEntityType Type = EEntityType::Unknown;
};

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

	inline bool IsDirty() const { return bIsDirty; }
	void ResetDirty()
	{
		bIsDirty = false;
	}

public:
	FOnBeginDestroyDelegate OnBeginDestroy;

public:
	int Id = -1;
	std::string Name;
	std::string Description;
	EEntityState State = EEntityState::TODO;

private:
	EEntityType Type;
	bool bIsDirty = false;

};

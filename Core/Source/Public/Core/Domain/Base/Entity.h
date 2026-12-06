#pragma once
#include <string>
#include <cstring>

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
	explicit CEntity(EEntityType InType)
	: Type{InType}
	{}

	virtual ~CEntity() = default;
	virtual void PrintInfo() const {}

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

public:
	int Id = -1;
	std::string Name;
	std::string Description;
	EEntityState State = EEntityState::TODO;

private:
	EEntityType Type;

};

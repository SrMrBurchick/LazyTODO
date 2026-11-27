#pragma once
#include <string>

enum class EEntityType {
	Project = 0,
	Task,
	SubTask
};

enum class EEntityState {
	TODO = 0,
	InProgress,
	Completed
};


class Entity {
public:
	explicit Entity(EEntityType InType)
	: Type{InType}
	{}

	virtual ~Entity() = default;
	virtual void PrintInfo() const {}

	const EEntityType GetType() const { return Type; }

public:
	int Id = -1;
	std::string Name;
	std::string Description;
	EEntityState State = EEntityState::TODO;

private:
	EEntityType Type;

};

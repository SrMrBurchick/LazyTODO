#pragma once
#include <string>
#include <vector>
#include "App/Base/Entity.h"
#include "App/Base/Task.h"

class Project : public Entity {
public:
	Project();
	virtual ~Project();

	virtual void PrintInfo() const override;

	std::vector<Task> Tasks;
};

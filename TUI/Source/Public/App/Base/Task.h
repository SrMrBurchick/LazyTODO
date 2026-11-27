#pragma once
#include <vector>
#include "App/Base/Entity.h"
#include "App/Base/SubTask.h"

class Task : public Entity {
public:
	Task();
	virtual ~Task();

	virtual void PrintInfo() const override;
public:
	int ProjectId = -1;
	std::vector<SubTask> SubTasks;
};

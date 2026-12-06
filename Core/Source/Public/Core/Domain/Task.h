#pragma once
#include <vector>
#include <memory>
#include "Core/Domain/Base/Entity.h"
#include "Core/Domain/SubTask.h"

class CTask : public CEntity {
public:
	CTask();
	virtual ~CTask();

	virtual void PrintInfo() const override;
public:
	int ProjectId = -1;
	std::vector<std::shared_ptr<CSubTask>> SubTasks;
};

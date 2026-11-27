#pragma once
#include "App/Base/Entity.h"

class SubTask : public Entity {
public:
	SubTask();
	virtual ~SubTask();

	virtual void PrintInfo() const override;
public:
	int ParentTaskId = -1;
};

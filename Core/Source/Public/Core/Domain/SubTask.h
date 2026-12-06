#pragma once
#include "Core/Domain/Base/Entity.h"

class CSubTask : public CEntity {
public:
	CSubTask();
	virtual ~CSubTask();

	virtual void PrintInfo() const override;
public:
	int ParentTaskId = -1;
};

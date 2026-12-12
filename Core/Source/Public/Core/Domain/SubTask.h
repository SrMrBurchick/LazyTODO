#pragma once
#include "Core/Domain/Base/Entity.h"

class CSubTask : public CEntity {
public:
	CSubTask();
	virtual ~CSubTask();

public:
	virtual SEntityMetrics GetChildrenMetrics() const { return {}; }

public:
	int ParentTaskId = -1;
};

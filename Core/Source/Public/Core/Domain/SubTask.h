#pragma once
#include "Core/Domain/Base/Entity.h"

class CSubTask : public CEntity {
public:
	CSubTask();
	virtual ~CSubTask();

public:
	virtual SEntityMetrics GetChildrenMetrics() const { return {}; }

	void SetNewParentTaskId(const int NewParentTaskIdId)
	{
		// bIsDirty |= ParentTaskId != NewParentTaskIdId;
		ParentTaskId = NewParentTaskIdId;
	}

public:
	int ParentTaskId = -1;
};

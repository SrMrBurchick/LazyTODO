#pragma once
#include <vector>
#include <memory>
#include <functional>
#include "Core/Domain/Base/Entity.h"
#include "Core/Domain/SubTask.h"
#include "Core/System/Error.h"

class CTask : public CEntity {
public:
	CTask();
	virtual ~CTask();
public:
	using FOnSubTaskAddedDelegate = std::function<void(std::weak_ptr<CSubTask>)>;
	using FOnSubTaskRemovedDelegate = std::function<void(std::weak_ptr<CSubTask>)>;

	TResult<void> AddSubTask(const CSubTask& SubTask);
	TResult<void> DeleteSubTask(const SEntityRef& Ref);
	TResult<void> CaptureSubTask(std::weak_ptr<CSubTask> SubTask);

	void SetNewProjectId(const int NewProjectId)
	{
		// bIsDirty |= ProjectId != NewProjectId;
		ProjectId = NewProjectId;
	}

public:
	virtual SEntityMetrics GetChildrenMetrics() const override;

public:
	FOnSubTaskAddedDelegate OnSubTaskAdded;
	FOnSubTaskRemovedDelegate OnSubTaskRemoved;

public:
	int ProjectId = -1;
	std::vector<std::shared_ptr<CSubTask>> SubTasks;
};

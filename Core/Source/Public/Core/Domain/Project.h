#pragma once
#include <memory>
#include <vector>
#include "Core/Domain/Base/Entity.h"
#include "Core/Domain/Task.h"

class CProject : public CEntity {
public:
	using FOnTaskAddedDelegate = std::function<void(std::weak_ptr<CTask>)>;
	using FOnTaskRemovedDelegate = std::function<void(std::weak_ptr<CTask>)>;
public:

	CProject();
	virtual ~CProject();

	TResult<void> AddTask(const CTask& Task);
	TResult<void> DeleteTask(const SEntityRef& Ref);
	TResult<void> CaptureTask(std::weak_ptr<CTask> Task);

public:
	virtual SEntityMetrics GetChildrenMetrics() const override;

public:
	FOnTaskAddedDelegate OnTaskAdded;
	FOnTaskRemovedDelegate OnTaskRemoved;

public:
	std::vector<std::shared_ptr<CTask>> Tasks;
};

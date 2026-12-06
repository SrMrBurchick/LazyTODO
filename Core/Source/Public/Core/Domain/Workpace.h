#pragma once
#include <vector>
#include "Core/Domain/Project.h"
#include "Core/Domain/Task.h"
#include "Core/System/Error.h"

class CWorkspace {
public:	
	using FOnBeginDestroyDelegate = std::function<void()>;
public:
	CWorkspace();
	~CWorkspace();

	TResult<void> AddProject(CProject& Entity);
	TResult<void> AddTask(CTask& Entity);
	TResult<void> AddSubTask(CSubTask& Entity);
	TResult<void> Delete(const SEntityRef& Entity);

	TResult<void> LoadProjects(const std::vector<CProject>& Projects);
	TResult<void> LoadTasks(const std::vector<CTask>& Tasks);
	TResult<void> LoadSubTasks(const std::vector<CSubTask>& SubTasks);
public:
	FOnBeginDestroyDelegate OnBeginDestroy;

protected:
	TResult<std::shared_ptr<CTask>> FindTask(int Id);
	TResult<std::shared_ptr<CProject>> FindProject(int Id);

private:
	std::vector<std::shared_ptr<CProject>> Projects;
	std::vector<std::shared_ptr<CTask>> StandaloneTasks;
};

#pragma once
#include <vector>
#include "Core/Domain/Project.h"
#include "Core/Domain/Task.h"
#include "Core/System/Error.h"
#include "Core/System/Connection/Types.h"

class CWorkspace {
public:	
	using FOnBeginDestroyDelegate = std::function<void()>;
	using FOnResetDelegate = std::function<void()>;
	using FOnProjectAddedDelegate = std::function<void(std::weak_ptr<CProject>)>;
	using FOnProjectRemovedDelegate = std::function<void(std::weak_ptr<CProject>)>;

public:
	CWorkspace();
	~CWorkspace();

	TResult<void> AddProject(const CProject& Entity);
	TResult<void> AddTask(const CTask& Entity);
	TResult<void> AddSubTask(const CSubTask& Entity);
	TResult<void> Delete(const SEntityRef& Entity);

	TResult<void> LoadProjects(const std::vector<CProject>& Projects);
	TResult<void> LoadTasks(const std::vector<CTask>& Tasks);
	TResult<void> LoadSubTasks(const std::vector<CSubTask>& SubTasks);

	TResult<void> MoveTask(const int TaskId, const int ProjectId);
	TResult<void> MoveSubTask(const int SubTaskId, const int ParentTaskId);

	void Clear();
	void Reset();

public:
	FOnBeginDestroyDelegate OnBeginDestroy;
	CProject::FOnTaskAddedDelegate OnStandaloneTaskAdded;
	CProject::FOnTaskRemovedDelegate OnStandaloneTaskRemoved;
	FOnProjectAddedDelegate OnProjectAdded;
	FOnProjectRemovedDelegate OnProjectRemoved;
	FOnResetDelegate OnReset;

protected:
	TResult<std::shared_ptr<CTask>> FindTask(int Id);
	TResult<std::shared_ptr<CSubTask>> FindSubTask(int Id);
	TResult<std::shared_ptr<CProject>> FindProject(int Id);

	friend class CApplication;
public:
	std::vector<std::shared_ptr<CProject>> Projects;
	std::vector<std::shared_ptr<CTask>> StandaloneTasks;
	std::string Name;
	EConnectionState ActiveConectionState;
	EDatabaseType ActiveDatabaseType;
	EConnectionType ActiveConnectionType;
};

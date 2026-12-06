#include "Core/Domain/Task.h"
#include <cstdio>

CTask::CTask()
	: CEntity(EEntityType::Task)
{
	
}

CTask::~CTask()
{
	
}

void CTask::PrintInfo() const
{
	printf("Task[%d]: %s\n\t%s\n\t%d\n", Id, Name.c_str(), Description.c_str(), State);
	for (const auto& Subtask : SubTasks) {
		Subtask->PrintInfo();
	}
}

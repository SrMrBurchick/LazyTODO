#include "App/Base/Task.h"
#include <cstdio>

Task::Task()
	: Entity(EEntityType::Task)
{
	
}

Task::~Task()
{
	
}

void Task::PrintInfo() const
{
	printf("Task: %s\n\t%s\n\t%d\n", Name.c_str(), Description.c_str(), State);
	for (const auto& Subtask : SubTasks) {
		Subtask.PrintInfo();
	}
}

#include "App/Base/SubTask.h"
#include <cstdio>

SubTask::SubTask()
	: Entity(EEntityType::SubTask)
{
	
}

SubTask::~SubTask()
{
	
}

void SubTask::PrintInfo() const
{	
	printf("Subtask[%d]: %s\n\t%s\n\t%d\n", Id, Name.c_str(), Description.c_str(), State);
}

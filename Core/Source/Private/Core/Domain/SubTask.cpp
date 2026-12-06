#include "Core/Domain/SubTask.h"
#include <cstdio>

CSubTask::CSubTask()
	: CEntity(EEntityType::SubTask)
{
	
}

CSubTask::~CSubTask()
{
	
}

void CSubTask::PrintInfo() const
{	
	printf("Subtask[%d]: %s\n\t%s\n\t%d\n", Id, Name.c_str(), Description.c_str(), State);
}

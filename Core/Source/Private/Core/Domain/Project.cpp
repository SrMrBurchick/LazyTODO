#include "Core/Domain/Project.h"

CProject::CProject()
	: CEntity(EEntityType::Project)
{
	
}

CProject::~CProject()
{
	
}

void CProject::PrintInfo() const
{
	printf("CProject[%d]: %s\n\t%s\n\t%d\n", Id, Name.c_str(), Description.c_str(), State);
	for (const auto& Task : Tasks) {
		Task->PrintInfo();
	}
}

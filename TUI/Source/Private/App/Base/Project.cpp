#include "App/Base/Project.h"

Project::Project()
	: Entity(EEntityType::Project)
{
	
}

Project::~Project()
{
	
}

void Project::PrintInfo() const
{
	printf("Project[%d]: %s\n\t%s\n\t%d\n", Id, Name.c_str(), Description.c_str(), State);
	for (const auto& Task : Tasks) {
		Task.PrintInfo();
	}
}

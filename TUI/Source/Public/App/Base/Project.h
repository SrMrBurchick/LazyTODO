#pragma once
#include <string>
#include <vector>
#include "App/Base/Task.h"

class Project {
public:
	Project();
	~Project();

private:
	int Id = -1;
	std::string Name;
	std::string Description;
	std::vector<Task> Tasks;
};

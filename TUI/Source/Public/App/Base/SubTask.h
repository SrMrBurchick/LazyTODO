#pragma once
#include <string>

class SubTask {
public:
	SubTask();
	~SubTask();

private:
	int Id = -1;
	int ParentTaskId = -1;
	std::string Name;
	std::string Description;
};

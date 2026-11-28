#pragma once
#include "App/Interfaces/UserInterface.h"
#include "Core/Database/DatabaseManager.h"
#include <memory>

class Application {
public:
	Application();
	~Application();

	void Initialize();
	void Run(int argc, char* argv[]);

protected:
	ApplicationParams ParseArgs(int argc, char* argv[]);

private:
	std::unique_ptr<IUserInterface> UserInterface;
	DatabaseManager Manager;
};

#pragma once

#include "App/Interfaces/ApplicationInterface.h"

class CLIApplication : public IApplication {
public:
	virtual ~CLIApplication();
	virtual void Run(int argc, char* argv[]) override;
};

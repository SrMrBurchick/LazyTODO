#pragma once

#include "App/ApplicationTypes.h"

class DatabaseManager;

class IUserInterface {
public:
	explicit IUserInterface(const ApplicationContext& AppContext) : Context{AppContext} {};
	virtual ~IUserInterface() {};
	virtual void Run(const ApplicationParams& Params) = 0;

protected:
	ApplicationContext Context;
};

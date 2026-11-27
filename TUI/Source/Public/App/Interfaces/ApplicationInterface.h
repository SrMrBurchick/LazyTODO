#pragma once

class IApplication {
public:
	virtual ~IApplication() {};
	virtual void Run(int argc, char* argv[]) = 0;
};

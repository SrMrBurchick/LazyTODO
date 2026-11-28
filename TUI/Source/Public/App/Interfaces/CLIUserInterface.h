#pragma once

#include "App/Interfaces/UserInterface.h"
#include <unordered_map>

class CLIUserInterface : public IUserInterface {
public:
	CLIUserInterface(const ApplicationContext& AppContext);
	virtual ~CLIUserInterface();
	virtual void Run(const ApplicationParams& Params) override;
protected:
	void PrintHelper();

    void Connect(const ApplicationParams& Params);
    void Add(const ApplicationParams& Params);
    void Delete(const ApplicationParams& Params);
    void Update(const ApplicationParams& Params);
    void List(const ApplicationParams& Params);

private:
    using CommandHandler = void (CLIUserInterface::*)(const ApplicationParams&);
    std::unordered_map<std::string_view, CommandHandler> Commands;
};

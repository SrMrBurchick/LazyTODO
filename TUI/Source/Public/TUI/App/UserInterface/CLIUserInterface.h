#pragma once

#include "TUI/App/UserInterface/Base/UserInterface.h"
#include <unordered_map>
#include <memory>
class IConnection;

class CCLIUserInterface : public IUserInterface {
public:
	CCLIUserInterface(const SApplicationContext& AppContext);
	virtual ~CCLIUserInterface();
	virtual void Run(const SApplicationParams& Params) override;
protected:
	void PrintHelper();

    void Connect(const SApplicationParams& Params);
    void Add(const SApplicationParams& Params);
    void Delete(const SApplicationParams& Params);
    void Update(const SApplicationParams& Params);
    void List(const SApplicationParams& Params);

private:
    using TCommandHandler = void (CCLIUserInterface::*)(const SApplicationParams&);
    std::unordered_map<std::string_view, TCommandHandler> Commands;
	IConnection* ActiveConnection;
};

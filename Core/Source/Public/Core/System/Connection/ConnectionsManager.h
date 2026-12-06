#pragma once
#include <vector>
#include <memory>
#include "Core/System/Connection/Types.h"
#include "Core/System/Connection/Base/IConnection.h"
#include "Core/System/Error.h"

class CConnectionsManager {
public:
	CConnectionsManager();
	~CConnectionsManager();

	TResult<IConnection*> Connect(const SConnection& Connection);
	TResult<void> AddConnection(const SConnection& Connection);
	TResult<IConnection*> GetActiveConnection();
	TResult<void> RemoveConnection(const SConnection& Connection);
	
private:
	TResult<std::unique_ptr<IConnection>> CreateConnectionInstance(const SConnection& Connection);
private:
	std::unique_ptr<IConnection> ActiveConnection;
	std::vector<SConnection> Connections;
};

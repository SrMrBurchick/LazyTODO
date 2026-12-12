#pragma once

#include "Core/System/Connection/Base/IConnection.h"
#include "Core/System/Connection/Types.h"
#include "Core/System/Database/Base/IDatabase.h"

class CDatabaseManager;

class CLocalConnection : public IConnection {
public:
	explicit CLocalConnection(const SConnection& Connection, CDatabaseManager* Manager);
	virtual ~CLocalConnection();

	virtual TResult<void> Connect() override;
	virtual TResult<void> Disconnect() override;
	virtual TResult<int> Add(const CEntity& Entity) override;
	virtual TResult<void> Update(const CEntity& Entity) override;
	virtual TResult<void> Delete(const SEntityRef& EntityRef) override;
	virtual TResult<void> LoadWorkspace(CWorkspace& Workspace) override;
	virtual TResult<void> Move(const SEntityRef& EntityRef, const int NewId) override;

	TResult<void> ConnectDatabase(std::weak_ptr<IDatabase>& DatabasePtr);

private:
	std::weak_ptr<IDatabase> Database;
	CDatabaseManager* DatabaseManager;
};

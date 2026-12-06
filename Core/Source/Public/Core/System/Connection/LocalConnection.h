#pragma once

#include "Core/System/Connection/Base/IConnection.h"
#include "Core/System/Connection/Types.h"
#include "Core/System/Database/Base/IDatabase.h"

class CLocalConnection : public IConnection {
public:
	explicit CLocalConnection(const SConnection& Connection);
	virtual ~CLocalConnection();

	virtual TResult<void> Connect() override;
	virtual TResult<void> Disconnect() override;
	virtual TResult<void> Add(const CEntity& Entity) override;
	virtual TResult<void> Update(const CEntity& Entity) override;
	virtual TResult<void> Delete(const SEntityRef& EntityRef) override;
	virtual TResult<void> LoadWorkspace(CWorkspace& Workspace) override;

	TResult<void> ConnectDatabase(std::weak_ptr<IDatabase>& DatabasePtr);

private:
	std::weak_ptr<IDatabase> Database;
};

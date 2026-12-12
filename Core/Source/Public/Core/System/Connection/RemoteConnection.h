#pragma once

#include "Core/System/Connection/Base/IConnection.h"

class CRemoteConnection : public IConnection {
public:
	CRemoteConnection(const SConnection& Connection);
	virtual ~CRemoteConnection();

	virtual TResult<void> Connect() override;
	virtual TResult<void> Disconnect() override;
	virtual TResult<int> Add(const CEntity& Entity) override;
	virtual TResult<void> Update(const CEntity& Entity) override;
	virtual TResult<void> Delete(const SEntityRef& EntityRef) override;
	virtual TResult<void> LoadWorkspace(CWorkspace& Workspace) override;
	virtual TResult<void> Move(const SEntityRef& EntityRef, const int NewId) override;
} ;

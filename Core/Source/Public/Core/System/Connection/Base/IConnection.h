#pragma once
#include "Core/System/Connection/Types.h"
#include "Core/Domain/Base/Entity.h"
#include "Core/System/Error.h"

class CWorkspace;

class IConnection {
public:
	explicit IConnection(const SConnection& Con, const EConnectionType ConType)
	: Connection(Con), Type(ConType) {}
	virtual ~IConnection() = default;

	virtual TResult<void> Connect() = 0;
	virtual TResult<void> Disconnect() = 0;
	virtual TResult<int> Add(const CEntity& Entity) = 0;
	virtual TResult<void> Update(const CEntity& Entity) = 0;
	virtual TResult<void> Delete(const SEntityRef& EntityRef) = 0;
	virtual TResult<void> LoadWorkspace(CWorkspace& Workspace) = 0;
	virtual TResult<void> Move(const SEntityRef& EntityRef, const int NewId) = 0;

protected:
	SConnection Connection;

private:
	EConnectionType Type = EConnectionType::Local;
};

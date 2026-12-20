#include "Core/System/Connection/RemoteConnection.h"
#include "Core/Domain/Workspace.h"

CRemoteConnection::CRemoteConnection(const SConnection& Connection)
	: IConnection(Connection, EConnectionType::Remote)
{
	
}

CRemoteConnection::~CRemoteConnection()
{
	
}

TResult<void> CRemoteConnection::Connect()
{
	return {};
}

TResult<void> CRemoteConnection::Disconnect()
{
	return {};
}

TResult<int> CRemoteConnection::Add(const CEntity& Entity)
{
	return { -1 };
}

TResult<void> CRemoteConnection::Update(const CEntity& Entity)
{
	return {};
}

TResult<void> CRemoteConnection::Delete(const SEntityRef& EntityRef)
{
	return {};
}

TResult<void> CRemoteConnection::LoadWorkspace(CWorkspace& Workspace)
{
	return {};
}

TResult<void> CRemoteConnection::Move(const SEntityRef &EntityRef, const int NewId)
{
	return {};
}

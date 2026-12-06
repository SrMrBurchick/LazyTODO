#include "Core/System/Connection/RemoteConnection.h"
#include "Core/Domain/Workpace.h"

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

TResult<void> CRemoteConnection::Add(const CEntity& Entity)
{
	return {};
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

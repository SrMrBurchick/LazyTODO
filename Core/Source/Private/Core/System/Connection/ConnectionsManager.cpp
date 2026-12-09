#include "Core/System/Connection/ConnectionsManager.h"
#include "Core/System/Connection/LocalConnection.h"
#include "Core/System/Connection/RemoteConnection.h"
#include <format>
#include <algorithm>

CConnectionsManager::CConnectionsManager()
{
	
}

CConnectionsManager::~CConnectionsManager()
{
	Connections.clear();
}


TResult<void> CConnectionsManager::Initialize(const std::vector<SConnection>& Connections, CDatabaseManager* Manager)
{
	DatabaseManager = Manager;
	for (const auto& Connection : Connections) {
		auto ConnectionResult = AddConnection(Connection);
		if (!ConnectionResult) {
			return ConnectionResult;
		}
	}
	return {};
}

TResult<std::unique_ptr<IConnection>> CConnectionsManager::CreateConnectionInstance(const SConnection& Connection)
{
	auto It = std::ranges::find(Connections, Connection);
	if (It == Connections.end()) {
		return TError(SError {
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Uknown connection"
		});
	}

	switch(Connection.Connection.Type) {
		case EConnectionType::Local:
			return std::make_unique<CLocalConnection>(Connection, DatabaseManager);
			break;
		case EConnectionType::Remote:
			return std::make_unique<CRemoteConnection>(Connection);
			break;
		default:
			break;
	}

	return nullptr;
}

TResult<IConnection*> CConnectionsManager::Connect(const SConnection& Connection)
{
	if (ActiveConnection) {
		auto Result = ActiveConnection->Disconnect();
		if (!Result) {
			return TError(SError {
				.Code = EErrorCode::ConnectionFailed,
				.Message = std::format("Failed to disconnect. {}", Result.error().Message)
			});
		}
	}

	auto Result = AddConnection(Connection);
	if (!Result && Result.error().Code != EErrorCode::AlreadyExists) {
		return TError(SError {
			.Code = EErrorCode::ConnectionFailed,
			.Message = std::format("Failed to add new connection. {}", Result.error().Message)
		});
	}

	auto CreationResult = CreateConnectionInstance(Connection);
	if (!CreationResult) {
		return TError(CreationResult.error());
	}

	ActiveConnection = std::move(CreationResult.value());
	
	if (!ActiveConnection) {
		return TError(SError {
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Uknown connection"
		});
	}

	auto ConnectionResult = ActiveConnection->Connect();
	if (!ConnectionResult) {
		return TError(SError {
			.Code = EErrorCode::ConnectionFailed,
			.Message = std::format("Failed to connect. {}", ConnectionResult.error().Message)
		});
	}

	return ActiveConnection.get();
}

TResult<void> CConnectionsManager::AddConnection(const SConnection& Connection)
{
	auto It = std::ranges::find(Connections, Connection);
	if (It != Connections.end()) {
		return std::unexpected(SError {
			.Code = EErrorCode::AlreadyExists,
			.Message = "Connection already exists"
		});
	}

	Connections.push_back(Connection);
	
	return {};
}

TResult<IConnection*> CConnectionsManager::GetActiveConnection()
{
	if (!ActiveConnection && HasAnyConnection()) {
		auto Result = CreateConnectionInstance(*Connections.begin());
		if (Result) {
			ActiveConnection = std::move(Result.value());
		}
	}
	return ActiveConnection.get();
}

TResult<void> CConnectionsManager::RemoveConnection(const SConnection& Connection)
{
	auto It = std::ranges::find(Connections, Connection);
	if (It == Connections.end()) {
		return std::unexpected(SError {
			.Code = EErrorCode::NotFound,
			.Message = "Connection is not exists"
		});
	}

	auto Result_ = std::ranges::remove(Connections, Connection);

	return {};
}


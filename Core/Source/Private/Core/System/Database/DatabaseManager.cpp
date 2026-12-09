#include "Core/System/Database/DatabaseManager.h"
#include <format>
#include <algorithm>

CDatabaseManager::~CDatabaseManager() {
	Deinitialize();
}

void CDatabaseManager::Initialize()
{
	
}

void CDatabaseManager::Deinitialize()
{
	for (auto& Item : Connections) {
		Item.second->Disconnect();
	}

	Connections.clear();
}

TResult<std::weak_ptr<IDatabase>> CDatabaseManager::CreateNewConnection(EDatabaseType Type, SDatabaseConnectionParams Params)
{
    auto FactoryIt = Factories.find(Type);

    if (FactoryIt == Factories.end()) {
        return TError(SError{
            .Code = EErrorCode::DatabaseError,
            .Message = "Database type is not registered"
        });
    }

    auto ExistingIt = Connections.find(Type);

    // Already connected to exactly this database.
    if (ExistingIt != Connections.end() &&
        ExistingIt->second->IsConnectedTo(Params)) {
        return std::weak_ptr<IDatabase>{ExistingIt->second};
    }

    auto CreationResult = FactoryIt->second();

    if (!CreationResult) {
        return TError(CreationResult.error());
    }

    auto NewDatabase = CreationResult.value();

	auto ConnectionResult = NewDatabase->Connect(Params);
    if (!ConnectionResult) {
        return TError(SError{
            .Code = EErrorCode::DatabaseError,
            .Message = std::format("Failed to connect to database: {}", ConnectionResult.error().Message)
        });
    }

    // New database is already successfully connected.
    // Now old instance of the same type can safely be replaced.
    if (ExistingIt != Connections.end()) {
        ExistingIt->second->Disconnect();
    }

    Connections.insert_or_assign(Type, NewDatabase);

    return std::weak_ptr<IDatabase>{NewDatabase};}

TResult<void> CDatabaseManager::CloseConnection(EDatabaseType Type)
{
    auto It = Connections.find(Type);

    if (It == Connections.end()) {
        return {};
    }

    auto Result = It->second->Disconnect();
    if (!Result) {
        return TError(Result.error());
    }

    Connections.erase(It);

    return {};}

TResult<std::weak_ptr<IDatabase>> CDatabaseManager::GetConnection(EDatabaseType Type) const
{
	auto Elem = Connections.find(Type);
	if (Elem != Connections.end()) {
		return Elem->second;
	}

	return TError(SError {
		.Code = EErrorCode::DatabaseError,
		.Message = "Connection not found"
	});
}

TResult<std::weak_ptr<IDatabase>> CDatabaseManager::GetLastConnection() const
{
	if (Connections.empty()) {
		return TError(SError {
			.Code = EErrorCode::DatabaseError,
			.Message = "No connections"
		});
	}

	//TODO: should return last active connection

	return Connections.begin()->second;
}

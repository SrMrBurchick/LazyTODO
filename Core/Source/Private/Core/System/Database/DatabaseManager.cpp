#include "Core/System/Database/DatabaseManager.h"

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
        return std::unexpected(SError{
            .Code = EErrorCode::DatabaseError,
            .Message = "Database type is not registered"
        });
    }

    if (Connections.contains(Type)) {
        return std::unexpected(SError{
            .Code = EErrorCode::DatabaseError,
            .Message = "Database connection already exists"
        });
    }

    auto Database = FactoryIt->second();

    if (!Database.value()->Connect(Params)) {
        return std::unexpected(SError{
            .Code = EErrorCode::DatabaseError,
            .Message = "Failed to connect to database"
        });
    }

    Connections.emplace(Type, Database.value());

    return std::weak_ptr<IDatabase>{Database.value()};
}

TResult<void> CDatabaseManager::CloseConnection(EDatabaseType Type)
{
	if (Connections.contains(Type)) {
		Connections[Type]->Disconnect();
	}

	return {};
}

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

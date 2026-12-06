#pragma once
#include <unordered_map>
#include <functional>
#include "Core/System/Error.h"
#include "Core/System/Database/Types.h"
#include "Core/System/Database/Base/IDatabase.h"


class CDatabaseManager {
public:
	~CDatabaseManager();

	/** API */
	void Initialize();
	void Deinitialize();
	TResult<std::weak_ptr<IDatabase>> CreateNewConnection(EDatabaseType Type, SDatabaseConnectionParams Params);
	TResult<void> CloseConnection(EDatabaseType Type);
	TResult<std::weak_ptr<IDatabase>> GetConnection(EDatabaseType Type) const;
	TResult<std::weak_ptr<IDatabase>> GetLastConnection() const;
	template<typename T>
	void RegisterDatabaseType()
	{
		static_assert(std::derived_from<T, IDatabase>);
		Factories[T::Type] = []() -> std::shared_ptr<IDatabase> {
			return std::make_shared<T>();
		};
	}
	
	/** ~API */

private:
	std::unordered_map<EDatabaseType, std::shared_ptr<IDatabase>> Connections;

	using TDatabaseFactory = std::function<TResult<std::shared_ptr<IDatabase>>()>;
	std::unordered_map<EDatabaseType, TDatabaseFactory> Factories;
};

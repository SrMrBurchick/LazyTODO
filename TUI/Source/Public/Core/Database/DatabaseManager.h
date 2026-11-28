#pragma once
#include <map>
#include "Core/Database/Interfaces/DatabaseInterface.h"

enum class EDatabaseType {
	SQLite = 0,
	Unknown
};

class DatabaseManager {
public:
	~DatabaseManager();

	/** API */
	void Initialize();
	void Deinitialize();
	IDatabase* CreateNewConnection(EDatabaseType Type, DatabaseConnectionParams Params);
	void CloseConnection(EDatabaseType Type);
	const IDatabase* GetConnection(EDatabaseType Type) const;
	const IDatabase* GetLastConnection() const;
	/** ~API */

private:
	std::map<EDatabaseType, IDatabase*> Connections;
};

#pragma once

#include "DatabaseInterface.h"
#include "sqlite3.h"

class SQLiteDatabase : public IDatabase {
public:
	/** IDatabse interface */
	virtual bool Connect(const DatabaseConnectionParams& Params) override;
	virtual void Disconnect() override;

	virtual std::vector<Project> GetProjects() override;
	virtual std::vector<Task> GetStandaloneTasks() override;

	/** ~IDatabse interface */

	virtual ~SQLiteDatabase();

private:
	sqlite3* Connection = nullptr;
};

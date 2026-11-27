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
	virtual std::vector<Task> GetTasks(int ProjectId) override;
	virtual std::vector<SubTask> GetSubTasks(int ParentTaskId) override;

	virtual bool Update(const Entity& InEntity) override;
	virtual bool Add(const Entity& InEntity) override;
	virtual bool Delete(const Entity& InEntity) override;

	/** ~IDatabse interface */

	virtual ~SQLiteDatabase();
protected:
	static int ParseProjects(void* Context, int ColumnCount, char** Values, char** ColumnNames);
	static int ParseTasks(void* Context, int ColumnCount, char** Values, char** ColumnNames);

	static Task ParseTask(sqlite3_stmt* Statement);
	static SubTask ParseSubTask(sqlite3_stmt* Statement);

private:
	sqlite3* Connection = nullptr;
};

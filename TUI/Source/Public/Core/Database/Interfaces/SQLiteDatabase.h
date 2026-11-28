#pragma once

#include "DatabaseInterface.h"
#include "sqlite3.h"

class SQLiteDatabase : public IDatabase {
public:
	/** IDatabse interface */
	virtual bool Connect(const DatabaseConnectionParams& Params) override;
	virtual void Disconnect() override;

	virtual std::vector<Project> GetProjects() const override;
	virtual std::vector<Task> GetStandaloneTasks() const override;
	virtual std::vector<Task> GetTasks(int ProjectId) const override;
	virtual std::vector<SubTask> GetSubTasks(int ParentTaskId) const override;
	virtual Project GetProject(int Id) const override;
	virtual Task GetTask(int Id, int ProjectId) const override;
	virtual SubTask GetSubTask(int Id, int ParentTaskId) const override;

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

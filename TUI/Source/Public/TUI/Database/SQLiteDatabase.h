#pragma once

#include "Core/System/Database/Base/IDatabase.h"
#include "Core/System/Connection/Types.h"
#include "sqlite3.h"

class CSQLiteDatabase : public IDatabase {
public:
	/** IDatabse interface */
	virtual TResult<void> Connect(const SDatabaseConnectionParams& Params) override;
	virtual bool IsConnectedTo(const SDatabaseConnectionParams& Params) const override;
	virtual TResult<void> Disconnect() override;

	virtual std::vector<CProject> GetProjects() const override;
	virtual std::vector<CTask> GetStandaloneTasks() const override;
	virtual std::vector<CTask> GetTasks(int ProjectId) const override;
	virtual std::vector<CSubTask> GetSubTasks(int ParentTaskId) const override;
	virtual CProject GetProject(int Id) const override;
	virtual CTask GetTask(int Id, int ProjectId) const override;
	virtual CSubTask GetSubTask(int Id, int ParentTaskId) const override;

	virtual TResult<void> Update(const CEntity& InEntity) override;
	virtual TResult<int64_t> Add(const CEntity& InEntity) override;
	virtual TResult<void> Delete(const SEntityRef& InEntity) override;
	virtual TResult<void> Move(const SEntityRef& EntityRef, const int NewId) override;

	EDatabaseType GetType() const override
	{
		return Type;
	}
	/** ~IDatabse interface */

	virtual ~CSQLiteDatabase();
protected:
	static int ParseProjects(void* Context, int ColumnCount, char** Values, char** ColumnNames);
	static int ParseTasks(void* Context, int ColumnCount, char** Values, char** ColumnNames);

	static CTask ParseTask(sqlite3_stmt* Statement);
	static CSubTask ParseSubTask(sqlite3_stmt* Statement);

	TResult<void> InitializeSchema();

private:
	sqlite3* Connection = nullptr;
	SDatabaseConnectionParams ConnectionParams;

public:
	static constexpr EDatabaseType Type = EDatabaseType::SQLite;
};

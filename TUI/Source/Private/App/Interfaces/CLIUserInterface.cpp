#include "App/Interfaces/CLIUserInterface.h"
#include "App/Config.h"
#include "App/Base/Entity.h"
#include <cstdio>


CLIUserInterface::CLIUserInterface(const ApplicationContext& AppContext)
	: IUserInterface(AppContext)
{
	Commands = {
		{"connect", &CLIUserInterface::Connect},
		{"add", &CLIUserInterface::Add},
		{"delete", &CLIUserInterface::Delete},
		{"update", &CLIUserInterface::Update},
		{"list", &CLIUserInterface::List},
	};
}

CLIUserInterface::~CLIUserInterface()
{
	
}

void CLIUserInterface::Connect(const ApplicationParams& Params)
{
	
}

void CLIUserInterface::Add(const ApplicationParams& Params)
{
	
}

void CLIUserInterface::Delete(const ApplicationParams& Params)
{
	
}

void CLIUserInterface::Update(const ApplicationParams& Params)
{
	
}

void CLIUserInterface::List(const ApplicationParams& Params)
{
	const IDatabase* Database = Context.DBManager.GetLastConnection();
	if (!Database) {
		return;
	}

	EEntityType Type = EEntityType::Project;
	int Id = -1;
	bool bPrintAll = false;

	for (auto Args : Params.CLIArgs) {
		if (Args.first == "-t") {
			Type = Entity::EntityTypeFromString(Args.second.c_str());
			bPrintAll = Args.second == "all";
		} else if (Args.first == "-i") {
			Id = std::atoi(Args.second.c_str());
		}
	}

	if (Type == EEntityType::Unknown && !bPrintAll) {
		printf("Unknown type\n");
		return;
	}

	auto Projects = Database->GetProjects();
	auto Tasks= Database->GetStandaloneTasks();
	if (bPrintAll) {
		for (const auto& Project : Projects) {
			Project.PrintInfo();
		}
		for (const auto& Task : Tasks) {
			Task.PrintInfo();
		}
		return;
	}

	switch(Type) {
	case EEntityType::Project:
		for (const auto& Project : Projects) {
			if (Project.Id == Id) {
				Project.PrintInfo();
				break;
			}
		}
		break;
	case EEntityType::Task:
		for (const auto& Project : Projects) {
			for (const auto& Task : Project.Tasks) {
				if (Task.Id == Id) {
					Task.PrintInfo();
					return;
				}
			}
		}

		for (const auto Task : Tasks) {
			if (Task.Id == Id) {
				Task.PrintInfo();
				return;
			}
		}
		break;
	case EEntityType::SubTask:
		for (const auto& Project : Projects) {
			for (const auto& Task : Project.Tasks) {
				for (const auto& Subtask : Task.SubTasks) {
					if (Subtask.Id == Id) {
						Subtask.PrintInfo();
						return;
					}
				}
			}
		}

		for (const auto Task : Tasks) {
			for (const auto& Subtask : Task.SubTasks) {
				if (Subtask.Id == Id) {
					Subtask.PrintInfo();
					return;
				}
			}
		}

		break;
	default:
		break;
	}
}

void CLIUserInterface::PrintHelper()
{
	printf("Usage: LazyTODO <command> <args>\n");
	printf("Commands:\n");
	printf("\tconnect - Creates database connection\n");
	printf("\t\tExample:\n");
	printf("\t\t\tconnect -t sqlite -p ./MySQLiteDatabase.db\n");
	printf("\tadd - Add item to database\n");
	printf("\t\tExample:\n");
	printf("\t\t\tadd -t project -n MyProject -d \"My Dscription\"\n");
	printf("\t\t\tadd -t task -n MyTask -d \"My Dscription\" -p <projectId>\n");
	printf("\t\t\tadd -t subtask -n MySubTask -d \"My Dscription\" -p <parentTaskId>\n");
	printf("\tdelete - Delete item from database\n");
	printf("\t\tExample:\n");
	printf("\t\t\tdelete -t project -i <id>\n");
	printf("\tUpdate - Update item from database\n");
	printf("\t\tExample:\n");
	printf("\t\t\tupdate -t project -i <id> -n NewName\n");
	printf("\t\t\tupdate -t project -i <id> -d \"New Description\"\n");
	printf("\t\t\tupdate -t task -i <id> -s <New State>\n");
	printf("\tlist - prints item info from database\n");
	printf("\t\tExample:\n");
	printf("\t\t\tlist -t project -i <id>\n");
	printf("Arguments:\n");
	printf("\t-t - item type: [project, task, subtask] / database type: [sqlite, mysql]\n");
	printf("\t-n - name\n");
	printf("\t-d - description\n");
	printf("\t-i - item id\n");
	printf("\t-p - project id for task (can be skipped), parentTaskId for subtask cannot be skipped, database path\n");
}

/**
 * Command example:
 * ./LazyTODO add -t project -t MyProject -d "My descritpion"
 */
void CLIUserInterface::Run(const ApplicationParams& Params)
{
	if (Context.DBManager.GetLastConnection() == nullptr) {
		printf("Database is not connected!\n");
		PrintHelper();
		return;
	}

	if (Params.CLIArgs.empty() || Params.Command.empty()) {
		printf("Invalid params\n");
		PrintHelper();
		return;
	}

	auto Command = Commands.find(Params.Command);
	if (Command == Commands.end()) {
		printf("Unknown command: %s\n", Params.Command.c_str());
		PrintHelper();
		return;
	}

	(this->*Command->second)(Params);
}

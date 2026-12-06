#include "TUI/App/UserInterface/CLIUserInterface.h"
#include "Core/Domain/Base/Entity.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "TUI/System/Logger.h"
#include <cstdio>


CCLIUserInterface::CCLIUserInterface(const SApplicationContext& AppContext)
	: IUserInterface(AppContext)
{
	Commands = {
		{"connect", &CCLIUserInterface::Connect},
		{"add", &CCLIUserInterface::Add},
		{"delete", &CCLIUserInterface::Delete},
		{"update", &CCLIUserInterface::Update},
		{"list", &CCLIUserInterface::List},
	};
}

CCLIUserInterface::~CCLIUserInterface()
{
	
}

void CCLIUserInterface::Connect(const SApplicationParams& Params)
{
}

void CCLIUserInterface::Add(const SApplicationParams& Params)
{
	
}

void CCLIUserInterface::Delete(const SApplicationParams& Params)
{
	
}

void CCLIUserInterface::Update(const SApplicationParams& Params)
{
	
}

void CCLIUserInterface::List(const SApplicationParams& Params)
{
	EEntityType Type = EEntityType::Project;
	int Id = -1;
	bool bPrintAll = false;

	for (auto Args : Params.CLIArgs) {
		if (Args.first == "-t") {
			Type = CEntity::EntityTypeFromString(Args.second.c_str());
			bPrintAll = Args.second == "all";
		} else if (Args.first == "-i") {
			Id = std::atoi(Args.second.c_str());
		}
	}

	if (Type == EEntityType::Unknown && !bPrintAll) {
		printf("Unknown type\n");
		return;
	}

	LOG_INFO("Loaded: Projects: %d", Context.WorkspaceViewModel.Projects.size());
	if (bPrintAll) {
		for (const auto& Project : Context.WorkspaceViewModel.Projects) {
			if (Project) {
				LOG_INFO("Print Project");
				printf("%s\n", Project->GetInfo().c_str());
			}
		}
		for (const auto& Task : Context.WorkspaceViewModel.StandaloneTasks) {
			if (Task) {
				printf("%s\n", Task->GetInfo().c_str());
			}
		}
		return;
	}

}

void CCLIUserInterface::PrintHelper()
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
void CCLIUserInterface::Run(const SApplicationParams& Params)
{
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

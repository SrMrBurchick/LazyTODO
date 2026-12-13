#include "TUI/App/UserInterface/CLIUserInterface.h"
#include "Core/App/Application.h"
#include "Core/Domain/Base/Entity.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "TUI/System/Logger.h"
#include "TUI/Utils/ApplicationPaths.h"
#include <charconv>
#include <cstdio>
#include <optional>

namespace {

std::optional<int> ParseId(const std::string& Value)
{
	int Id = 0;
	const auto End = Value.data() + Value.size();
	const auto Result = std::from_chars(Value.data(), End, Id);
	if (Result.ec != std::errc{} || Result.ptr != End || Id <= 0) {
		return std::nullopt;
	}
	return Id;
}

std::optional<SEntityRef> ParseEntityRef(const SApplicationParams& Params)
{
	const auto TypeArg = Params.CLIArgs.find("-t");
	const auto IdArg = Params.CLIArgs.find("-i");
	if (TypeArg != Params.CLIArgs.end() && IdArg != Params.CLIArgs.end()) {
		const auto Type = CEntity::EntityTypeFromString(TypeArg->second.c_str());
		const auto Id = ParseId(IdArg->second);
		if (Type != EEntityType::Unknown && Id) {
			return SEntityRef{.Id = *Id, .Type = Type};
		}
	}
	LOG_WARNING("Expected -t project|task|subtask and -i <positive id>");
	return std::nullopt;
}

}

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

void CCLIUserInterface::Connect(const SApplicationParams&)
{
	LOG_WARNING("Select the SQLite connection in %s before starting LazyTODO.", ApplicationPaths::ToUtf8(ApplicationPaths::GetConfigPath()).c_str());
}

void CCLIUserInterface::Add(const SApplicationParams& Params)
{
	const auto TypeArg = Params.CLIArgs.find("-t");
	const auto Name = Params.CLIArgs.find("-n");
	const auto Description = Params.CLIArgs.find("-d");
	const auto Parent = Params.CLIArgs.find("-p");
	if (TypeArg == Params.CLIArgs.end() || Name == Params.CLIArgs.end() || Name->second.empty()) {
		LOG_WARNING("Expected -t project|task|subtask and -n <name>");
		return;
	}

	const auto Type = CEntity::EntityTypeFromString(TypeArg->second.c_str());
	const auto ParentId = Parent == Params.CLIArgs.end() ? std::nullopt : ParseId(Parent->second);
	if ((Parent != Params.CLIArgs.end() && (!ParentId || Type == EEntityType::Project)) ||
		(Type == EEntityType::SubTask && !ParentId)) {
		LOG_WARNING("Use -p <positive project id> for a project task or -p <positive task id> for a subtask.");
		return;
	}

	auto Populate = [&](CEntity& Entity) {
		Entity.Name = Name->second;
		if (Description != Params.CLIArgs.end()) {
			Entity.Description = Description->second;
		}
	};

	TResult<void> Result;
	switch (Type) {
	case EEntityType::Project: {
		CProject Project;
		Populate(Project);
		Result = Context.Application.AddProject(Project);
		break;
	}
	case EEntityType::Task: {
		CTask Task;
		Populate(Task);
		if (ParentId) {
			Task.ProjectId = *ParentId;
		}
		Result = Context.Application.AddTask(Task);
		break;
	}
	case EEntityType::SubTask: {
		CSubTask SubTask;
		Populate(SubTask);
		SubTask.ParentTaskId = *ParentId;
		Result = Context.Application.AddSubTask(SubTask);
		break;
	}
	default:
		LOG_WARNING("Unknown entity type: %s", TypeArg->second.c_str());
		return;
	}
	if (!Result) {
		LOG_CRITICAL("Add failed: %s", Result.error().Message.c_str());
	}
}

void CCLIUserInterface::Delete(const SApplicationParams& Params)
{
	auto Ref = ParseEntityRef(Params);
	if (!Ref) {
		return;
	}
	const auto Result = Context.Application.Delete(*Ref);
	if (!Result) {
		LOG_CRITICAL("Delete failed: %s", Result.error().Message.c_str());
	}
}

void CCLIUserInterface::Update(const SApplicationParams& Params)
{
	const auto Ref = ParseEntityRef(Params);
	if (!Ref) {
		return;
	}
	if (Params.CLIArgs.contains("-s") || Ref->Type == EEntityType::SubTask) {
		LOG_WARNING("Task state and subtask updates are unavailable through the SQLite save path.");
		return;
	}
	const auto Name = Params.CLIArgs.find("-n");
	const auto Description = Params.CLIArgs.find("-d");
	if ((Name == Params.CLIArgs.end() && Description == Params.CLIArgs.end()) ||
		(Name != Params.CLIArgs.end() && Name->second.empty())) {
		LOG_WARNING("Expected -n <nonempty name> or -d <description>");
		return;
	}

	std::shared_ptr<CEntity> Entity;
	for (const auto& ProjectVM : Context.WorkspaceViewModel.Projects) {
		auto Source = ProjectVM->GetSource().lock();
		if (!Source) {
			continue;
		}
		if (Ref->Type == EEntityType::Project && Source->Id == Ref->Id) {
			Entity = Source;
			break;
		}
		if (Ref->Type == EEntityType::Task) {
			const auto& Tasks = static_cast<const CProject&>(*Source).Tasks;
			const auto Task = std::ranges::find(Tasks, Ref->Id, &CTask::Id);
			if (Task != Tasks.end()) {
				Entity = *Task;
				break;
			}
		}
	}
	if (!Entity && Ref->Type == EEntityType::Task) {
		for (const auto& TaskVM : Context.WorkspaceViewModel.StandaloneTasks) {
			auto Source = TaskVM->GetSource().lock();
			if (Source && Source->Id == Ref->Id) {
				Entity = Source;
				break;
			}
		}
	}
	if (!Entity) {
		LOG_WARNING("Entity %d not found", Ref->Id);
		return;
	}
	if (Name != Params.CLIArgs.end()) {
		Entity->SetName(Name->second);
	}
	if (Description != Params.CLIArgs.end()) {
		Entity->SetDescription(Description->second);
	}
	const auto Result = Context.Application.Save();
	if (!Result) {
		LOG_CRITICAL("Save failed: %s", Result.error().Message.c_str());
	}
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

	if (bPrintAll) {
		for (const auto& Project : Context.WorkspaceViewModel.Projects) {
			if (Project) {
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

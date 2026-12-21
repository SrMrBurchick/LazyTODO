#include "TUI/Serialization/JSONWorkspaceSerialzier.h"
#include "Core/Domain/Workspace.h"
#include "TUI/Utils/ApplicationPaths.h"
#include "nlohmann/json.hpp"
#include <algorithm>
#include <fstream>
#include <system_error>

namespace {
using nlohmann::json;

TError InvalidData(std::string Message)
{
	return TError(SError{EErrorCode::InvalidData, std::move(Message)});
}

json SerializeEntity(const CEntity& Entity)
{
	json Object = {
		{"title", Entity.Name},
		{"description", Entity.Description},
		{"priority", static_cast<int>(Entity.Priority)}
	};
	if (Entity.GetType() != EEntityType::Project) {
		Object["state"] = static_cast<int>(Entity.State);
	}
	return Object;
}

TResult<json> SerializeTask(const CTask& Task)
{
	auto Object = SerializeEntity(Task);
	auto& SubTasks = Object["subTasks"] = json::array();
	for (const auto& SubTask : Task.SubTasks) {
		if (!SubTask) return InvalidData("Missing SubTask");
		SubTasks.push_back(SerializeEntity(*SubTask));
	}
	return Object;
}

TResult<json> SerializeProject(const CProject& Project)
{
	auto Object = SerializeEntity(Project);
	auto& Tasks = Object["tasks"] = json::array();
	for (const auto& Task : Project.Tasks) {
		if (!Task) return InvalidData("Missing Task");
		auto Item = SerializeTask(*Task);
		if (!Item) return TError(Item.error());
		Tasks.push_back(std::move(*Item));
	}
	return Object;
}

TResult<void> ValidateFields(const json& Object, std::initializer_list<std::string_view> Fields)
{
	if (!Object.is_object()) return InvalidData("Expected a JSON object");
	for (const auto& [Key, Value] : Object.items()) {
		if (std::ranges::find(Fields, Key) == Fields.end()) {
			return InvalidData("Unexpected workspace field: " + Key);
		}
		if ((Key == "tasks" || Key == "subTasks" || Key == "projects") && !Value.is_array()) {
			return InvalidData(Key + " must be an array");
		}
	}
	return {};
}

TResult<void> DeserializeEntity(const json& Object, CEntity& Entity, std::initializer_list<std::string_view> Fields)
{
	if (auto Result = ValidateFields(Object, Fields); !Result) return Result;
	if (!Object.contains("title") || !Object.at("title").is_string()) return InvalidData("Expected a string title");
	Object.at("title").get_to(Entity.Name);
	if (Object.contains("description")) {
		if (!Object.at("description").is_string()) return InvalidData("Expected a string description");
		Object.at("description").get_to(Entity.Description);
	}
	if (Object.contains("priority")) {
		const auto& Priority = Object.at("priority");
		if (!Priority.is_number_integer() ||
			(Priority != static_cast<int>(EPriority::Normal) && Priority != static_cast<int>(EPriority::High))) {
			return InvalidData("Invalid priority");
		}
		Entity.Priority = Priority.get<EPriority>();
	}
	if (Object.contains("state")) {
		const auto& State = Object.at("state");
		if (!State.is_number_integer() ||
			(State != static_cast<int>(EEntityState::TODO) && State != static_cast<int>(EEntityState::InProgress) &&
			 State != static_cast<int>(EEntityState::Completed))) {
			return InvalidData("Invalid state");
		}
		Entity.State = State.get<EEntityState>();
	}
	return {};
}

TResult<std::shared_ptr<CSubTask>> DeserializeSubTask(const json& Object)
{
	auto SubTask = std::make_shared<CSubTask>();
	auto Result = DeserializeEntity(Object, *SubTask, {"title", "description", "priority", "state"});
	if (!Result) return TError(Result.error());
	return SubTask;
}

TResult<std::shared_ptr<CTask>> DeserializeTask(const json& Object)
{
	auto Task = std::make_shared<CTask>();
	auto Result = DeserializeEntity(Object, *Task, {"title", "description", "priority", "state", "subTasks"});
	if (!Result) return TError(Result.error());
	if (Object.contains("subTasks")) {
		for (const auto& Item : Object.at("subTasks")) {
			auto SubTask = DeserializeSubTask(Item);
			if (!SubTask) return TError(SubTask.error());
			Task->SubTasks.push_back(std::move(*SubTask));
		}
	}
	return Task;
}

TResult<std::shared_ptr<CProject>> DeserializeProject(const json& Object)
{
	auto Project = std::make_shared<CProject>();
	auto Result = DeserializeEntity(Object, *Project, {"title", "description", "priority", "tasks"});
	if (!Result) return TError(Result.error());
	if (Object.contains("tasks")) {
		for (const auto& Item : Object.at("tasks")) {
			auto Task = DeserializeTask(Item);
			if (!Task) return TError(Task.error());
			Project->Tasks.push_back(std::move(*Task));
		}
	}
	return Project;
}
}

TResult<void> CJSONWorkspaceSerializer::Serialize(const CWorkspace& Workspace, const char* Path)
{
	if (!Path || !*Path) return InvalidData("Missing workspace path");
	try {
		json Document = {{"format", "LazyTODO"}, {"version", 1}, {"projects", json::array()}};
		for (const auto& Project : Workspace.Projects) {
			if (!Project) return InvalidData("Missing Project");
			auto Item = SerializeProject(*Project);
			if (!Item) return TError(Item.error());
			Document["projects"].push_back(std::move(*Item));
		}

		const auto Content = Document.dump(4);
		std::ofstream File(ApplicationPaths::FromUtf8(Path), std::ios::binary);
		if (!File) return TError(SError{EErrorCode::Unknown, "Cannot open workspace file for writing"});
		File << Content << '\n';
		File.close();
		if (!File) return TError(SError{EErrorCode::Unknown, "Cannot write workspace file"});
	} catch (const json::exception& Error) {
		return InvalidData(Error.what());
	} catch (const std::system_error& Error) {
		return TError(SError{EErrorCode::Unknown, Error.what()});
	}
	return {};
}

TResult<void> CJSONWorkspaceSerializer::Deserialize(CWorkspace& Workspace, const char* Path)
{
	if (!Path || !*Path) return InvalidData("Missing workspace path");
	try {
		std::ifstream File(ApplicationPaths::FromUtf8(Path), std::ios::binary);
		if (!File) return TError(SError{EErrorCode::Unknown, "Cannot open workspace file for reading"});
		const auto Document = json::parse(File, nullptr, false);
		if (File.bad()) return TError(SError{EErrorCode::Unknown, "Cannot read workspace file"});
		if (Document.is_discarded()) return InvalidData("Invalid workspace JSON");
		auto Result = ValidateFields(Document, {"format", "version", "projects"});
		if (!Result) return Result;
		if (!Document.contains("format") || Document.at("format") != "LazyTODO") {
			return InvalidData("Invalid workspace format");
		}
		if (!Document.contains("version") || !Document.at("version").is_number_integer() || Document.at("version") != 1) {
			return InvalidData("Unsupported workspace version");
		}
		if (!Document.contains("projects")) return InvalidData("Missing projects array");

		// Imported siblings share the unassigned ID until confirmation. Core's Add methods require unique IDs.
		std::vector<std::shared_ptr<CProject>> Projects;
		Projects.reserve(Document.at("projects").size());
		for (const auto& Item : Document.at("projects")) {
			auto Project = DeserializeProject(Item);
			if (!Project) return TError(Project.error());
			Projects.push_back(std::move(*Project));
		}

		Workspace.Projects.insert(Workspace.Projects.end(), Projects.begin(), Projects.end());
		for (const auto& Project : Projects) {
			if (Workspace.OnProjectAdded) Workspace.OnProjectAdded(Project);
		}
	} catch (const json::exception& Error) {
		return InvalidData(Error.what());
	} catch (const std::system_error& Error) {
		return TError(SError{EErrorCode::Unknown, Error.what()});
	}

	return {};
}

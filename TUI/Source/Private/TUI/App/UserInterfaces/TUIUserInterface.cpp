#include "TUI/App/UserInterface/TUIUserInterface.h"
#include "TUI/System/Logger.h"
#include "TUI/UI/PopUps/Base/PopUp.h"
#include "TUI/UI/Components/Controls/ComboBoxView.h"
#include "TUI/UI/Components/Controls/TextInputView.h"
#include "TUI/UI/PopUps/Views/ConfirmPopUpView.h"
#include "TUI/UI/PopUps/Views/ExportProjectsPopUpView.h"
#include "TUI/UI/PopUps/Views/ImportProjectsPopUpView.h"
#include "TUI/UI/PopUps/Views/SaveChangesPopUpView.h"
#include "TUI/UI/PopUps/Views/CreateEntityPopUpView.h"
#include "TUI/UI/PopUps/Views/DeleteEntityPopUpView.h"
#include "TUI/UI/PopUps/Views/MoveEntityConfirmationPopUpView.h"
#include "TUI/UI/PopUps/Connection/Flow/NewConnectionFlow.h"
#include "TUI/UI/PopUps/Connection/Views/ConfiguredConnectionsPopUpView.h"
#include "TUI/UI/Screens/Workspace/WorkspaceScreen.h"
#include "TUI/UI/Screens/Overview/OverviewScreen.h"
#include "TUI/UI/Views/MainMenuView.h"
#include "TUI/UI/Views/WorkspaceListView.h"
#include "TUI/UI/PopUps/Connection/Model/NewConnectionDraft.h"
#include "Core/System/Connection/Types.h"
#include "ftxui/component/app.hpp"
#include "ftxui/component/component.hpp"
#include "Core/App/Application.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "Core/UI/ViewModel/Components/SavingComponentViewModel.h"
#include "TUI/UI/PopUps/Views/ExitConfirmationPopUpView.h"
#include <algorithm>
#include <format>
#include <type_traits>
#include <utility>

namespace {

std::vector<SSaveChangesEntry> BuildUnsavedEntityEntries(const CSavingComponentViewModel& Saving)
{
	std::vector<SSaveChangesEntry> Entries;
	for (const auto& WeakEntity : Saving.GetEntities()) {
		if (const auto Entity = WeakEntity.lock()) {
			std::string Type;
			switch (Entity->GetType()) {
			case EEntityType::Project: Type = "Project"; break;
			case EEntityType::Task: Type = "Task"; break;
			case EEntityType::SubTask: Type = "SubTask"; break;
			default: Type = "Unknown"; break;
			}
			Entries.push_back({std::move(Type), Entity->Name});
		}
	}
	return Entries;
}

SCreateEntityData BuildCreateEntityData(const CWorkspaceViewModel& Workspace)
{
	SCreateEntityData Data;
	auto AppendTasks = [&Data](const auto& Tasks, std::optional<int> ProjectId) {
		for (const auto& Task : Tasks) {
			const auto Source = Task ? Task->GetSource().lock() : nullptr;
			if (Source && Source->Id > 0) {
				Data.Tasks.push_back({Source->Id, Task->Title.GetData(), ProjectId});
			}
		}
	};
	for (const auto& Project : Workspace.Projects) {
		const auto Source = Project ? Project->GetSource().lock() : nullptr;
		if (Source && Source->Id > 0) {
			Data.Projects.push_back({Source->Id, Project->Title.GetData()});
			AppendTasks(Project->Tasks, Source->Id);
		}
	}
	AppendTasks(Workspace.StandaloneTasks, std::nullopt);
	return Data;
}

SCreateEntityContext BuildCreateEntityContext(const SWorkspaceNavigationContext& Navigation)
{
	SCreateEntityContext Context{};
	Context.InitialType = Navigation.Root == EWorkspaceContentRoot::StandaloneTasks ? EEntityType::Task : EEntityType::Project;
	if (const auto Project = Navigation.Project.lock()) {
		if (const auto Source = Project->GetSource().lock()) {
			Context.InitialType = EEntityType::Task;
			Context.ProjectId = Source->Id;
		}
	}
	if (const auto ParentTask = Navigation.ParentTask.lock()) {
		if (const auto Source = ParentTask->GetSource().lock()) {
			Context.InitialType = EEntityType::SubTask;
			Context.ParentTaskId = Source->Id;
		}
	}
	return Context;
}

std::size_t CountSubTasks(const CTaskViewModel& Task)
{
	return std::ranges::count_if(Task.SubTasks, [](const auto& SubTask) { return SubTask != nullptr; });
}

std::optional<SDeleteEntityInfo> BuildDeleteEntityInfo(const SWorkspaceEntityContext& Selection)
{
	return std::visit([&Selection](const auto& WeakModel) -> std::optional<SDeleteEntityInfo> {
		const auto Model = WeakModel.lock();
		const auto Source = Model ? Model->GetSource().lock() : nullptr;
		if (!Source) {
			return std::nullopt;
		}

		SDeleteEntityInfo Info{};
		Info.Target = {.Id = Source->Id, .Type = Source->GetType()};
		Info.Name = Model->Title.GetData();
		Info.Description = Model->Description.GetData();

		using TModel = std::decay_t<decltype(*Model)>;
		if constexpr (std::is_same_v<TModel, CProjectViewModel>) {
			for (const auto& Task : Model->Tasks) {
				if (Task) {
					++Info.TaskCount;
					Info.SubTaskCount += CountSubTasks(*Task);
				}
			}
		} else {
			if (const auto Project = Selection.Project.lock()) {
				Info.ProjectName = Project->Title.GetData();
			}
			if constexpr (std::is_same_v<TModel, CTaskViewModel>) {
				Info.SubTaskCount = CountSubTasks(*Model);
			} else if (const auto ParentTask = Selection.ParentTask.lock()) {
				Info.ParentTaskName = ParentTask->Title.GetData();
			}
		}
		return Info;
	}, Selection.Entity);
}

}

CTUIUserInterface::CTUIUserInterface(const SApplicationContext& AppContext, const CConfig& NewConfig)
	: IUserInterface(AppContext), Config(NewConfig)
{
	
}

CTUIUserInterface::~CTUIUserInterface()
{
	
}

TResult<void> CTUIUserInterface::OnMoveTaskConfirmed(const int TaskId, const int ProjectId)
{
	return Context.Application.MoveTask(TaskId, ProjectId);
}

TResult<void> CTUIUserInterface::OnMoveSubTaskConfirmed(const int SubTaskId, const int ParentTaskId)
{
	return Context.Application.MoveSubTask(SubTaskId, ParentTaskId);
}

void CTUIUserInterface::Run(const SApplicationParams&)
{
	auto Screen = ftxui::App::Fullscreen();
	enum { MainMenuScreen, OverviewScreen, WorkspaceScreen };
	int ActiveScreen = MainMenuScreen;
	bool bWorkspaceLoaded = false;
	auto MainMenu = ftxui::Make<CMainMenuView>();
	MainMenu->RefreshItems(Config.LastActiveConnection.IsValid());
	auto Workspace = ftxui::Make<CWorkspaceScreen>();
	auto Overview = ftxui::Make<COverviewScreen>();
	const auto OpenOverview = [&] {
		Overview->RefreshScheduledContent();
		ActiveScreen = OverviewScreen;
	};
	const auto OpenMainMenu = [&] {
		MainMenu->RefreshItems(Config.LastActiveConnection.IsValid());
		ActiveScreen = MainMenuScreen;
	};
	Overview->OnWorkspaceRequested = [&ActiveScreen] { ActiveScreen = WorkspaceScreen; };
	Overview->OnMainMenuRequested = OpenMainMenu;
	auto Root = ftxui::Container::Tab({MainMenu, Overview, Workspace}, &ActiveScreen);
	auto PopUp = ftxui::Make<CPopUp>(Root);
	auto& ContextRef = Context;
	auto* NotificationViewPtr = &NotificationView;
	CNewConnectionFlow NewConnectionFlow(*PopUp);
	NewConnectionFlow.OnConfirmed = [NotificationViewPtr, ContextRef](const SNewConnectionDraft& DraftConnection){
		SConnection NewConnection;
		NewConnection.Connection.Type = DraftConnection.Type;
		switch(DraftConnection.Type) {
		case EConnectionType::Local:
			{
				SLocalParams Params;
				Params.Path = DraftConnection.LocalPath;
				NewConnection.Connection.Params.emplace<SLocalParams>(Params);
				NewConnection.Database.Type = DraftConnection.LocalDatabaseType;
				NewConnection.Database.Params.Type = EConnectionType::Local;
				NewConnection.Database.Params.Params.emplace<SLocalParams>(Params);
				NewConnection.Database.SecurityParams = {};
			}
			break;
		case EConnectionType::Remote:
			{
				SRemoteParams Params;
				Params.Port = DraftConnection.RemotePort;
				Params.URL = DraftConnection.RemoteUrl;
				NewConnection.Connection.Params.emplace<SRemoteParams>(Params);
			}
			break;
		default:
			break;
		}

		auto Result = ContextRef.Application.AddConnection(NewConnection);
		if (!Result) {
			LOG_WARNING("Failed to add connection! %s", Result.error().Message.c_str());
			NotificationViewPtr->ShowWarning("Failed to add Connection", Result.error().Message);
		} else {
			auto ConfigResult = ContextRef.Application.Save();
			if (!ConfigResult) {
				LOG_WARNING("Failed to save! %s", ConfigResult.error().Message.c_str());
				NotificationViewPtr->ShowWarning("Failed to update config", ConfigResult.error().Message);
			} else {
				NotificationViewPtr->ShowSuccess("Connection", "New connection added successfuly");
			}
		}
	};

	Workspace->OnWorkspaceChanged = [&ContextRef, &NotificationViewPtr]() {
		auto Result = ContextRef.Application.CheckHealth();
		if (!Result) {
			LOG_WARNING("Failed to check health: %s", Result.error().Message.c_str());
			NotificationViewPtr->ShowWarning("Failed to check health", Result.error().Message);
			return;
		}
	};

	OnConnectionSelected = [NotificationViewPtr, &OpenOverview, &Workspace, &bWorkspaceLoaded, ContextRef](const SConnection& Connection) {
		bWorkspaceLoaded = false;
		auto Result = ContextRef.Application.Connect(Connection);
		if (!Result) {
			LOG_WARNING("Failed to connect: %s", Result.error().Message.c_str());
			NotificationViewPtr->ShowWarning("Failed to connect", Result.error().Message);
			return;
		}

		Result = ContextRef.Application.LoadActiveConnectionWorkspace();
		if (!Result) {
			LOG_WARNING("Failed to load workspace: %s", Result.error().Message.c_str());
			NotificationViewPtr->ShowWarning("Failed to load workspace", Result.error().Message);
			return;
		}
		
		Workspace->Refresh();
		bWorkspaceLoaded = true;
		OpenOverview();
		ContextRef.Application.Save();
	};

	Workspace->OnNewConnectionRequested = [&] { NewConnectionFlow.Start(); };
	Workspace->OnExportProjectsRequested = [&PopUp, &ContextRef, &NotificationViewPtr](std::optional<int> SelectedProjectId) {
		if (PopUp->IsOpen()) return;
		auto Dialog = std::make_shared<CExportProjectsPopUpView>(ContextRef.WorkspaceViewModel, SelectedProjectId);
		Dialog->OnExportRequested = [&](std::string DestinationPath, std::vector<int> SelectedProjectIds) {
			auto Result = ContextRef.Application.ExportWorkspaceProjects(DestinationPath.c_str(), SelectedProjectIds);
			if (!Result) {
				NotificationViewPtr->ShowError("Export", Result.error().Message);
			} else {
				NotificationViewPtr->ShowSuccess("Export", std::format("Exported successfuly to file {}", DestinationPath));
			}
		};
		PopUp->Open(std::move(Dialog));
	};
	Workspace->OnImportProjectsRequested = [&PopUp, &ContextRef, &NotificationViewPtr] {
		if (PopUp->IsOpen()) return;
		auto ImportedWorkspace = std::make_shared<CWorkspace>();
		auto Dialog = std::make_shared<CImportProjectsPopUpView>();
		Dialog->OnImportPreviewRequested = [ImportedWorkspace, &ContextRef, NotificationViewPtr](std::string SourcePath) -> std::optional<SImportProjectsPreview> {
			ImportedWorkspace->Clear();
			auto Result = ContextRef.Application.ImportWorkspace(*ImportedWorkspace, SourcePath.c_str());
			if (!Result) {
				NotificationViewPtr->ShowError("Import", std::format("Failed to import: {}", Result.error().Message));
				return std::nullopt;
			}

			SImportProjectsPreview Preview;
			Preview.ProjectTitles.reserve(ImportedWorkspace->Projects.size());
			for (const auto& Project : ImportedWorkspace->Projects) {
				Preview.ProjectTitles.push_back(Project->Name);
				Preview.TaskCount += Project->Tasks.size();
				for (const auto& Task : Project->Tasks) {
					Preview.SubTaskCount += Task->SubTasks.size();
				}
			}
			return Preview;
		};
		Dialog->OnImportConfirmed = [ImportedWorkspace, &ContextRef, NotificationViewPtr](
			std::string, std::vector<std::size_t> SelectedProjectIndices) {
			for (const auto Index : SelectedProjectIndices) {
				if (Index >= ImportedWorkspace->Projects.size()) {
					NotificationViewPtr->ShowError("Import", "Invalid project selection.");
					return;
				}
				const auto& Project = ImportedWorkspace->Projects[Index];
				// Core copies each parent on insertion. Add its children separately with the assigned IDs.
				auto Tasks = std::exchange(Project->Tasks, {});
				auto Result = ContextRef.Application.AddProject(*Project);
				if (!Result) {
					NotificationViewPtr->ShowError("Import", Result.error().Message);
					return;
				}

				for (const auto& Task : Tasks) {
					Task->SetNewProjectId(Project->Id);
					auto SubTasks = std::exchange(Task->SubTasks, {});
					Result = ContextRef.Application.AddTask(*Task);
					if (!Result) {
						NotificationViewPtr->ShowError("Import", Result.error().Message);
						return;
					}
					for (const auto& SubTask : SubTasks) {
						SubTask->SetNewParentTaskId(Task->Id);
						Result = ContextRef.Application.AddSubTask(*SubTask);
						if (!Result) {
							NotificationViewPtr->ShowError("Import", Result.error().Message);
							return;
						}
					}
				}
			}
		};
		PopUp->Open(std::move(Dialog));
	};
	Workspace->OnMoveRequested = [this, &PopUp, &NotificationViewPtr](SMoveEntityInfo Info) {
		if (PopUp->IsOpen()) return;
		const auto Target = Info.Target;
		const int DestinationId = Info.DestinationId;
		PopUp->Open(std::make_shared<CMoveEntityConfirmationPopUpView>(std::move(Info), [this, Target, DestinationId, &NotificationViewPtr] {
			if (Target.Type == EEntityType::Task) {
				auto Result = OnMoveTaskConfirmed(Target.Id, DestinationId);
				if (!Result) {
					NotificationViewPtr->ShowError("Entity Move", Result.error().Message);
				} else {
					NotificationViewPtr->ShowSuccess("Entity Move", "Successfulyy moved");
				}
			} else if (Target.Type == EEntityType::SubTask) {
				auto Result = OnMoveSubTaskConfirmed(Target.Id, DestinationId);
				if (!Result) {
					NotificationViewPtr->ShowError("Entity Move", Result.error().Message);
				} else {
					NotificationViewPtr->ShowSuccess("Entity Move", "Successfulyy moved");
				}
			}
		}));
	};
	auto OpenCreateEntityPopUp = [&](SCreateEntityContext CreationContext) {
		if (PopUp->IsOpen()) {
			return;
		}
		auto Dialog = std::make_shared<CCreateEntityPopUpView>(BuildCreateEntityData(Context.WorkspaceViewModel), CreationContext);
		Dialog->OnConfirmed = [&ContextRef, &NotificationViewPtr](CEntity* Entity) {
			auto Result = ContextRef.Application.AddEntity(Entity);
			if (!Result) {
				NotificationViewPtr->ShowError("New entity creation", Result.error().Message);
			} else {
				NotificationViewPtr->ShowSuccess("New entity creation", "Enity succesfully created");
			}
		};
		PopUp->Open(std::move(Dialog));
	};
	Workspace->OnCreateEntityRequested = [&] { OpenCreateEntityPopUp({}); };
	Workspace->OnContextCreateEntityRequested = [&](const SWorkspaceNavigationContext& Navigation) {
		OpenCreateEntityPopUp(BuildCreateEntityContext(Navigation));
	};
	Workspace->OnDeleteRequested = [&PopUp, &ContextRef, &NotificationViewPtr](const SWorkspaceEntityContext& Selection) {
		if (PopUp->IsOpen()) {
			return;
		}
		if (auto Info = BuildDeleteEntityInfo(Selection)) {
			PopUp->Open(std::make_shared<CDeleteEntityPopUpView>(std::move(*Info), [&ContextRef, &NotificationViewPtr](const SDeleteEntityInfo& EntityInfo) {
				if (auto Result = ContextRef.Application.Delete(EntityInfo.Target)) {
					NotificationViewPtr->ShowSuccess("Delete Result", std::format("Entity {}, deleted successfully", EntityInfo.Name));
				} else {
					NotificationViewPtr->ShowError("Delete result", std::format("Failed to delete entity: {}. Reason: {}", EntityInfo.Name, Result.error().Message));
				}
			}));
		}
	};
	Workspace->BindToSource(&Context.WorkspaceViewModel, &Context.SavingComponentViewModel);
	Overview->BindToSource(&Context.WorkspaceViewModel, &Context.SavingComponentViewModel);

	MainMenu->OnAction = [&](EMainMenuAction Action) {
		switch (Action) {
		case EMainMenuAction::Continue:
			if (bWorkspaceLoaded) {
				OpenOverview();
			} else if (Config.LastActiveConnection.IsValid() && OnConnectionSelected) {
				OnConnectionSelected(Config.LastActiveConnection);
			}
			break;
		case EMainMenuAction::Open: {
			const auto Configured = Config.GetConfiguredConnections();
			const auto Connections = Configured
				? std::span<const SConnection>(Configured->get())
				: std::span<const SConnection>{};
			auto Dialog = std::make_shared<CConfiguredConnectionsPopUpView>(Connections);
			Dialog->OnConnectionSelected = [this, Menu = MainMenu.get()](const SConnection& Connection) {
				if (OnConnectionSelected) {
					OnConnectionSelected(Connection);
				}
				Menu->RefreshItems(Config.LastActiveConnection.IsValid());
			};
			PopUp->Open(std::move(Dialog));
			break;
		}
		case EMainMenuAction::CreateNew:
			NewConnectionFlow.Start();
			break;
		case EMainMenuAction::Import:
			LOG_INFO("Import selected");
			break;
		}
	};
	const auto RequestSave = [&ContextRef, &NotificationViewPtr] {
		auto Result = ContextRef.Application.Save();
		if (!Result) {
			NotificationViewPtr->ShowError("Save", Result.error().Message);
		} else {
			NotificationViewPtr->ShowSuccess("Save", "Succesfully saved");
		}
		
	};
	// Restore once, before the first frame. Later visits to Main Menu do not restore again.
	if (Config.LastActiveConnection.IsValid()) {
		OnConnectionSelected(Config.LastActiveConnection);
	}
	Screen.Loop(CTextInputView::WithInputModes(ftxui::CatchEvent(NotificationView.Wrap(CComboBoxView::WithOverlays(PopUp)), [&](ftxui::Event Input) {
		if (PopUp->IsOpen()) {
			return false;
		}
		if (Input == ftxui::Event::CtrlS) {
			auto Entries = BuildUnsavedEntityEntries(Context.SavingComponentViewModel);
			if (!Entries.empty()) {
				PopUp->Open(std::make_shared<CSaveChangesPopUpView>(std::move(Entries), RequestSave));
			}
			return true;
		}
		if (ActiveScreen == WorkspaceScreen &&
			(Input == ftxui::Event::Character('q') || Input == ftxui::Event::Escape) &&
			Workspace->DispatchInspectorInput(Input)) {
			return true;
		}
		if (Input == ftxui::Event::Character('q')) {
			auto Result = Context.Application.CheckHealth();
			if (Result && Context.SavingComponentViewModel.bHasUnsaved.GetData()) {
				PopUp->Open(std::make_shared<CExitConfirmationPopUpView>(BuildUnsavedEntityEntries(Context.SavingComponentViewModel),
					[&]() {
						PopUp->Close();
						Screen.ExitLoopClosure()();
					},
					[&]() {
						auto Result = Context.Application.Save();
						if (!Result) {
							NotificationViewPtr->ShowError("Save", Result.error().Message);
						} else {
							PopUp->Close();
							Screen.ExitLoopClosure()();
						}
					}
				));

				return true;
			}
			PopUp->Open(std::make_shared<CConfirmPopUpView>(SConfirmPopUpParams{
				.Title = "Exit LazyTODO",
				.Message = "Are you sure you want to exit?",
				.ConfirmLabel = "Exit",
				.OnConfirmed = Screen.ExitLoopClosure(),
				.OnCancelled = {}
			}));
			return true;
		}
		if (ActiveScreen == WorkspaceScreen && Input == ftxui::Event::Escape) {
			OpenOverview();
			return true;
		}
		if (ActiveScreen == OverviewScreen && Input == ftxui::Event::Escape) {
			OpenMainMenu();
			return true;
		}
		return false;
	})));
	NewConnectionFlow.OnConfirmed = {};
	NewConnectionFlow.Cancel();
	OnConnectionSelected = {};
}

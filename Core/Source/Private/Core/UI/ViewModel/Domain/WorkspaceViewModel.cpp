#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "Core/Domain/Workspace.h"
#include <algorithm>

CWorkspaceViewModel::~CWorkspaceViewModel()
{
	Projects.clear();
	StandaloneTasks.clear();
}

void CWorkspaceViewModel::BindToSource(CWorkspace* Source)
{
	if (Workspace) {
		UnbindFromSource();
	}

	Workspace = Source;
	Name.SetData(Workspace->Name);
	DatabaseType.SetData(DatabaseTypeToString(Workspace->ActiveDatabaseType));
	ConnectionType.SetData(ConnectionTypeToString(Workspace->ActiveConnectionType));
	ConnectionState.BindGetter([&]() -> std::string {
		return ConnectionStateToString(Workspace->ActiveConectionState);
	});

	Workspace->OnReset = [this]() {
		Projects.clear();
		StandaloneTasks.clear();
		InitWorkspace();
	};

	Workspace->OnProjectAdded = [this](std::weak_ptr<CProject> Project) {
		auto It = std::ranges::find_if(Projects, [&Project](const std::shared_ptr<CProjectViewModel>& Elem) {
			auto TargetProject = Project.lock();
			if (!Elem->HasSource() || !TargetProject) {
				return false;
			}

			auto ProjectSource = Elem->GetSource().lock();
			return ProjectSource->Id == TargetProject->Id;
		});

		if (It == Projects.end()) {
			auto NewProjectVM = std::make_shared<CProjectViewModel>();
			NewProjectVM->BindToSource(Project.lock());
			Projects.push_back(NewProjectVM);
			if (OnContentChanged) {
				OnContentChanged();
			}
		}
	};

	Workspace->OnProjectRemoved = [this](std::weak_ptr<CProject> Project) {
		auto It = std::ranges::find_if(Projects, [&Project](const std::shared_ptr<CProjectViewModel>& Elem) {
			auto TargetProject = Project.lock();
			if (!Elem->HasSource() || !TargetProject) {
				return false;
			}

			auto ProjectSource = Elem->GetSource().lock();
			return ProjectSource->Id == TargetProject->Id;
		});

		if (It != Projects.end()) {
			auto ProjectVM = *It;
			ProjectVM->UnbindFromSource();
			Projects.erase(It);
			if (OnContentChanged) {
				OnContentChanged();
			}
		}
	};

	Workspace->OnStandaloneTaskAdded = [this](std::weak_ptr<CTask> Task) {
		auto It = std::ranges::find_if(StandaloneTasks, [&Task](const std::shared_ptr<CTaskViewModel>& Elem) {
			auto TargetTask = Task.lock();
			if (!Elem->HasSource() || !TargetTask) {
				return false;
			}

			auto TaskSource = Elem->GetSource().lock();
			return TaskSource->Id == TargetTask->Id;
		});

		if (It == StandaloneTasks.end()) {
			auto NewTaskVM = std::make_shared<CTaskViewModel>();
			NewTaskVM->BindToSource(Task.lock());
			StandaloneTasks.push_back(NewTaskVM);
			if (OnContentChanged) {
				OnContentChanged();
			}
		}
	};

	Workspace->OnStandaloneTaskRemoved = [this](std::weak_ptr<CTask> Task) {
		auto It = std::ranges::find_if(StandaloneTasks, [&Task](const std::shared_ptr<CTaskViewModel>& Elem) {
			auto TargetTask = Task.lock();
			if (!Elem->HasSource() || !TargetTask) {
				return false;
			}

			auto TaskSource = Elem->GetSource().lock();
			return TaskSource->Id == TargetTask->Id;
		});

		if (It != StandaloneTasks.end()) {
			auto TaskVM = *It;
			TaskVM->UnbindFromSource();
			StandaloneTasks.erase(It);

			if (OnContentChanged) {
				OnContentChanged();
			}
		}
	};

	Projects.clear();
	StandaloneTasks.clear();

	InitWorkspace();
}

void CWorkspaceViewModel::UnbindFromSource()
{
	ConnectionState.Unbind();

	if (Workspace) {
		Workspace->OnProjectAdded = {};
		Workspace->OnProjectRemoved = {};
		Workspace->OnStandaloneTaskAdded = {};
		Workspace->OnStandaloneTaskRemoved = {};
		Workspace->OnReset = {};
		Workspace = nullptr;
	}

	for (auto& Project : Projects) {
		Project->UnbindFromSource();
	}

	for (auto& Task : StandaloneTasks) {
		Task->UnbindFromSource();
	}

	Projects.clear();
	StandaloneTasks.clear();

	if (OnContentChanged) {
		OnContentChanged();
	}
}

void CWorkspaceViewModel::InitWorkspace()
{
	for (const auto& Project : Workspace->Projects) {
		auto NewVM = std::make_shared<CProjectViewModel>();
		NewVM->BindToSource(Project);
		Projects.push_back(NewVM);
	}

	for (const auto& Task : Workspace->StandaloneTasks) {
		auto NewVM = std::make_shared<CTaskViewModel>();
		NewVM->BindToSource(Task);
		StandaloneTasks.push_back(NewVM);
	}

	if (OnContentChanged) {
		OnContentChanged();
	}
}

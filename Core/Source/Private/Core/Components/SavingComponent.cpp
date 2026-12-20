#include "Core/Components/SavingComponent.h"
#include "Core/Domain/Workspace.h"
#include "Core/System/Connection/Base/IConnection.h"
#include <format>

CSavingComponent::~CSavingComponent()
{
}

TResult<void> CSavingComponent::Initialize()
{
	return {};
}

void CSavingComponent::SearchForDirtyEntities(const CWorkspace& Workspace)
{
	DirtyEntities.clear();
	for (const auto& Project : Workspace.Projects) {
		if (Project->IsDirty()) {
			DirtyEntities.insert(Project);
		}

		for (const auto& Task : Project->Tasks) {
			if (Task->IsDirty()) {
				DirtyEntities.insert(Task);
			}

			for (const auto& SubTask : Task->SubTasks) {
				if (SubTask->IsDirty()) {
					DirtyEntities.insert(SubTask);
				}
			}
		}
	}

	for (const auto& Task : Workspace.StandaloneTasks) {
		if (Task->IsDirty()) {
			DirtyEntities.insert(Task);
		}

		for (const auto& SubTask : Task->SubTasks) {
			if (SubTask->IsDirty()) {
				DirtyEntities.insert(SubTask);
			}
		}
	}
}

TResult<void> CSavingComponent::SaveChanges(const CWorkspace& Workspace, IConnection* Connection)
{
	SearchForDirtyEntities(Workspace);
	if (!HasUnsavedChanges()) {
		return {};
	}

	if (!Connection) {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = "Invalid connection"
		});
	}

    for (auto It = DirtyEntities.begin(); It != DirtyEntities.end();) {
        auto Entity = It->lock();

        if (!Entity) {
            It = DirtyEntities.erase(It);
            continue;
        }

        auto SaveResult = Connection->Update(*Entity);
        if (!SaveResult) {
            return TError(SError{
                .Code = EErrorCode::ConnectionFailed,
                .Message = std::format(
                    "Failed to update entity! {}",
                    SaveResult.error().Message
                )
            });
        }

        Entity->ResetDirty();
        It = DirtyEntities.erase(It);
    }

	return {};
}


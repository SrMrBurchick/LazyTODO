#pragma once
#include <filesystem>
#include <vector>
#include "Core/System/Serialization/WorkspaceSerializer.h"
#include "Core/Domain/Base/Entity.h"
#include <memory>

class CJSONWorkspaceSerializer : public CWorkspaceSerializer {
public:
	virtual ~CJSONWorkspaceSerializer() = default;

	virtual TResult<void> Serialize(const CWorkspace& Workspace, const char* Path) override;
	virtual TResult<void> Deserialize(CWorkspace& Workspace, const char* Path) override;

private:
};

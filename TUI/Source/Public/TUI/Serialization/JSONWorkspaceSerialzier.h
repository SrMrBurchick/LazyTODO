#pragma once
#include <filesystem>
#include "Core/System/Serialization/WorkspaceSerializer.h"

class CJSONWorkspaceSerializer : public CWorkspaceSerializer {
public:
	virtual ~CJSONWorkspaceSerializer() = default;

	virtual TResult<void> Serialize(const CWorkspace& Workspace, const char* Path) override;
	virtual TResult<void> Deserialize(CWorkspace& Workspace, const char* Path) override;

private:
};

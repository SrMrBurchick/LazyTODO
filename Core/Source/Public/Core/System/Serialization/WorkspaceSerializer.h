#pragma once
#include "Core/System/Error.h"
#include "Core/System/Serialization/Serializer.h"

class CWorkspace;

class CWorkspaceSerializer : public ISerializer{
public:
	virtual ~CWorkspaceSerializer() = default;

	virtual TResult<void> Serialize(const CWorkspace& Workspace, const char* Path) = 0;
	virtual TResult<void> Deserialize(CWorkspace& Workspace, const char* Path) = 0;
};

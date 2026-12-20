#pragma once
#include "Core/System/Serialization/Serializer.h"

class CConfig;

class CConfigSerializer : public ISerializer {
public:
	virtual ~CConfigSerializer() = default;

	virtual void Serialize(const CConfig& Config) = 0;
	virtual void Deserialize(CConfig& Config) = 0;
};

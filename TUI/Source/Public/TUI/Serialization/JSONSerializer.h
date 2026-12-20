#pragma once
#include <filesystem>
#include "Core/System/Serialization/Serializer.h"

class CJSONSerializer : public ISerializer {
public:
	explicit CJSONSerializer(std::filesystem::path ConfigPath);
	virtual ~CJSONSerializer() = default;

	virtual void Serialize(const CConfig& Config) override;
	virtual void Deserialize(CConfig& Config) override;

private:
	std::filesystem::path ConfigPath;
};

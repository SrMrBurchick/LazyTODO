#pragma once
#include <filesystem>
#include "Core/System/Serialization/ConfigSerializer.h"

class CJSONConfigSerializer : public CConfigSerializer {
public:
	explicit CJSONConfigSerializer(std::filesystem::path ConfigPath);
	virtual ~CJSONConfigSerializer() = default;

	virtual void Serialize(const CConfig& Config) override;
	virtual void Deserialize(CConfig& Config) override;

private:
	std::filesystem::path ConfigPath;
};

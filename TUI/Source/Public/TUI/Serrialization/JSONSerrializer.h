#pragma once
#include <filesystem>
#include "Core/System/Serialization/Serializer.h"

class CJSONSerrializer : public ISerrializer {
public:
	explicit CJSONSerrializer(std::filesystem::path ConfigPath);
	virtual ~CJSONSerrializer() = default;

	virtual void Serrialize(const CConfig& Config) override;
	virtual void Deserrialize(CConfig& Config) override;

private:
	std::filesystem::path ConfigPath;
};

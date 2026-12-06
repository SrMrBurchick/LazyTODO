#pragma once
#include "Core/System/Serialization/Serializer.h"

class CJSONSerrializer : public ISerrializer {
public:
	virtual ~CJSONSerrializer() = default;

	virtual void Serrialize(const CConfig& Config) override;
	virtual void Deserrialize(CConfig& Config) override;

};

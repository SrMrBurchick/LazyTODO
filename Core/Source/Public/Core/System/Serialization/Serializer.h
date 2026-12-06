#pragma once

class CConfig;

class ISerrializer {
public:
	virtual ~ISerrializer() = default;

	virtual void Serrialize(const CConfig& Config) = 0;
	virtual void Deserrialize(CConfig& Config) = 0;
};

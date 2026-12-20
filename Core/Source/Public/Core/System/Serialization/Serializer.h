#pragma once

class CConfig;

class ISerializer {
public:
	virtual ~ISerializer() = default;

	virtual void Serialize(const CConfig& Config) = 0;
	virtual void Deserialize(CConfig& Config) = 0;
};

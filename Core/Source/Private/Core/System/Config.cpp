#include "Core/System/Config.h"
#include <algorithm>

TResult<void> CConfig::Initialize(CConfigSerializer* NewSerrializer)
{
	Serrializer.reset(NewSerrializer);
	return {};
}

TResult<void> CConfig::Save()
{
	if (Serrializer.get() == nullptr) {
		return TError(SError{
			.Code = EErrorCode::ConfigError,
			.Message = "Serrializer is not provided"
		});
	}

	Serrializer->Serialize(*this);

	return {};
}

TResult<void> CConfig::Load()
{
	if (Serrializer.get() == nullptr) {
		return TError(SError{
			.Code = EErrorCode::ConfigError,
			.Message = "Serrializer is not provided"
		});
	}

	Serrializer->Deserialize(*this);

	return {};
}

TResult<TConnectionsRef> CConfig::GetConfiguredConnections() const
{
	if (!Serrializer) {
		return TError(SError{
			.Code = EErrorCode::ConfigError,
			.Message = "Serrializer is not configured"
		});
	}

	return std::ref(Connections);
}

TResult<void> CConfig::AddNewConnection(const SConnection& Connection)
{
	auto It = std::ranges::find(Connections, Connection);
	if (It != Connections.end()) {
		return {};
	}

	Connections.push_back(Connection);

	return {};
}


TResult<void> CConfig::SetConnections(const std::vector<SConnection>& NewConnections)
{
	if (!Connections.empty()) {
		Connections.clear();
	}

	Connections = NewConnections;

	return {};
}

void CConfig::SetActiveConnection(const SConnection& Connection)
{
	LastActiveConnection = Connection;
}

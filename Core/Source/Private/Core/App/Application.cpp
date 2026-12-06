#include "Core/App/Application.h"

CApplication::CApplication()
{
	
}

CApplication::~CApplication()
{
	
}


TResult<void> CApplication::Initialize()
{
	auto Result = InitializePlatform();
	if (!Result) {
		return Result;
	}

	auto ConfigResult = Config.GetConfiguredConnections();
	if (!ConfigResult) {
		return TError(ConfigResult.error());
	}

	for (const auto& Connection : ConfigResult.value().get()) {
		if (!ConnectionsManager.AddConnection(Connection)) {
			return TError(SError {
				.Code = EErrorCode::ConnectionFailed,
				.Message = "Failed to create connection"
			});
		}
	}

	return {};
}

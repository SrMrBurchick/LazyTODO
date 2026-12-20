#pragma once
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include "Core/System/Connection/Types.h"
#include "Core/System/Error.h"
#include "Core/System/Serialization/ConfigSerializer.h"

namespace NConfigFields {
	inline constexpr const char* CONNECTIONS_FIELD = "Connections";
	inline constexpr const char* CONNECTION_FIELD = "Connection";
	inline constexpr const char* LAST_CONNECTION_FIELD = "LastConnection";
	inline constexpr const char* DATABASE_FIELD = "Database";
	inline constexpr const char* PATH_FIELD = "Path";
	inline constexpr const char* PORT_FIELD = "Port";
	inline constexpr const char* URL_FIELD = "URL";
	inline constexpr const char* PARAMS_FIELD = "Params";
	inline constexpr const char* TYPE_FIELD = "Type";
	inline constexpr const char* USER_FIELD = "User";
	inline constexpr const char* PASS_FIELD = "Password";
	inline constexpr const char* SECURITY_FIELD = "Security";
};


class CConfig {
public:
	TResult<void> Initialize(CConfigSerializer* NewSerrializer);

	TResult<void> Save();
	TResult<void> Load();
	TResult<TConnectionsRef> GetConfiguredConnections() const;
	TResult<void> AddNewConnection(const SConnection& Connection);
	void SetActiveConnection(const SConnection& Connection);

public:
	/** Serrializer API */
	TResult<void> SetConnections(const std::vector<SConnection>& NewConnections);
	/** ~Serrializer API */

public:
	SConnection LastActiveConnection;

private:
	std::vector<SConnection> Connections;
	std::unique_ptr<CConfigSerializer> Serrializer;
};

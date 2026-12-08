#include "TUI/Serrialization/JSONSerrializer.h"
#include "Core/System/Config.h"
#include "nlohmann/json.hpp"
#include <fstream>
#include "TUI/System/Logger.h"

using namespace nlohmann;

static void ParseConnectionParams(SConnectionParams* Params, const json::value_type& Object)
{
	if (Object.contains(NConfigFields::TYPE_FIELD)) {
		Params->Type = (EConnectionType)Object[NConfigFields::TYPE_FIELD].get<int>();
	}

	switch(Params->Type) {
	case EConnectionType::Local:
		{
			SLocalParams LocalParams;
			if (Object.contains(NConfigFields::PATH_FIELD)) {
				LocalParams.Path = Object[NConfigFields::PATH_FIELD].get<std::string>();
			}
			Params->Params.emplace<SLocalParams>(LocalParams);
		}
		break;
	case EConnectionType::Remote:
		{
			SRemoteParams RemoteParams{};

			if (Object.contains(NConfigFields::URL_FIELD)) {
				RemoteParams.URL = Object[NConfigFields::URL_FIELD].get<std::string>();
			}
			if (Object.contains(NConfigFields::PORT_FIELD)) {
				RemoteParams.Port = Object[NConfigFields::PORT_FIELD].get<int>();
			}

			Params->Params.emplace<SRemoteParams>(RemoteParams);
		}
		break;
	default:
		break;
	}
}

static void ParseDatabaseConnectionParams(SDatabaseConnectionParams* Params, const json::value_type& Object)
{
	if (Object.contains(NConfigFields::TYPE_FIELD)) {
		Params->Type = (EDatabaseType)Object[NConfigFields::TYPE_FIELD].get<int>();
	}

	if (Object.contains(NConfigFields::PARAMS_FIELD)) {
		ParseConnectionParams(&Params->Params, Object[NConfigFields::PARAMS_FIELD]);
	}

	if (Object.contains(NConfigFields::SECURITY_FIELD)) {
		auto SecurityParams = Object[NConfigFields::SECURITY_FIELD];
		if (SecurityParams.contains(NConfigFields::USER_FIELD)) {
			Params->SecurityParams.User = SecurityParams[NConfigFields::USER_FIELD].get<std::string>();
		}
		if (SecurityParams.contains(NConfigFields::PASS_FIELD)) {
			Params->SecurityParams.Password = SecurityParams[NConfigFields::PASS_FIELD].get<std::string>();
		}
	}
}

static json SerializeConnectionParams(const SConnectionParams& Params)
{
	json Object = json::object();

	Object[NConfigFields::TYPE_FIELD] = static_cast<int>(Params.Type);

	switch (Params.Type) {
	case EConnectionType::Local:
		{
			if (const auto* LocalParams = std::get_if<SLocalParams>(&Params.Params)) {
				Object[NConfigFields::PATH_FIELD] = LocalParams->Path;
			}
		}
		break;
	case EConnectionType::Remote:
		{
			if (const auto* RemoteParams = std::get_if<SRemoteParams>(&Params.Params)) {
				Object[NConfigFields::URL_FIELD] = RemoteParams->URL;
				Object[NConfigFields::PORT_FIELD] = RemoteParams->Port;
			}
		}
		break;
	default:
		break;
	}

	return Object;
}

static json SerializeDatabaseConnectionParams(const SDatabaseConnectionParams& Params)
{
	json Object = json::object();

	Object[NConfigFields::TYPE_FIELD] = static_cast<int>(Params.Type);
	Object[NConfigFields::PARAMS_FIELD] = SerializeConnectionParams(Params.Params);
	Object[NConfigFields::SECURITY_FIELD] = {
		{ NConfigFields::USER_FIELD, Params.SecurityParams.User },
		{ NConfigFields::PASS_FIELD, Params.SecurityParams.Password }
	};

	return Object;
}

void CJSONSerrializer::Serrialize(const CConfig& Config)
{
	json NewConfig = json::object();
	NewConfig[NConfigFields::CONNECTIONS_FIELD] = json::array();

	auto Result = Config.GetConfiguredConnections();
	if (!Result) {
		LOG_WARNING("Failed to get configured connections! %d:%s",
			static_cast<int>(Result.error().Code),
			Result.error().Message.c_str()
		);
		return;
	}

	for (const auto& Connection : Result.value().get()) {
		json ConnectionObject = json::object();

		ConnectionObject[NConfigFields::CONNECTION_FIELD] = SerializeConnectionParams(Connection.Connection);
		ConnectionObject[NConfigFields::DATABASE_FIELD] = SerializeDatabaseConnectionParams(Connection.Database);
		NewConfig[NConfigFields::CONNECTIONS_FIELD].push_back(std::move(ConnectionObject));
	}

	if (Config.LastActiveConnection.IsValid()) {
		json ConnectionObject = json::object();
		ConnectionObject[NConfigFields::CONNECTION_FIELD] = SerializeConnectionParams(Config.LastActiveConnection.Connection);
		ConnectionObject[NConfigFields::DATABASE_FIELD] = SerializeDatabaseConnectionParams(Config.LastActiveConnection.Database);
		NewConfig[NConfigFields::LAST_CONNECTION_FIELD] = ConnectionObject;
	}

	std::ofstream File(DEFAULT_CONFIG);

	if (!File.is_open()) {
		LOG_WARNING("Failed to open config for writing!");
		return;
	}

	File << std::setw(4) << NewConfig << '\n';}

void CJSONSerrializer::Deserrialize(CConfig& Config)
{
	Config.LastActiveConnection = {
		.Connection = {.Type = EConnectionType::Remote, .Params = SRemoteParams{}},
		.Database = {
			.Type = EDatabaseType::Unknown,
			.Params = {.Type = EConnectionType::Remote, .Params = SRemoteParams{}}
		}
	};
	std::ifstream f(DEFAULT_CONFIG);
	if (!f.is_open()) {
		LOG_WARNING("Failed to open config!");
		return;
	}
	json Content = json::parse(f);
	if (Content.is_null()) {
		LOG_WARNING("Config is empty!");
		return;
	}

	if (Content[NConfigFields::CONNECTIONS_FIELD].is_array()) {
		for (const auto& ConnectionItem : Content[NConfigFields::CONNECTIONS_FIELD]) {
			SConnection Connection{};
			if (ConnectionItem.contains(NConfigFields::CONNECTION_FIELD)) {
				ParseConnectionParams(&Connection.Connection, ConnectionItem[NConfigFields::CONNECTION_FIELD]);
			}

			if (ConnectionItem.contains(NConfigFields::DATABASE_FIELD)) {
				ParseDatabaseConnectionParams(&Connection.Database, ConnectionItem[NConfigFields::DATABASE_FIELD]);
			}

			if (Connection.IsValid()) {
				auto Result = Config.AddNewConnection(Connection);
				if (!Result) {
					LOG_WARNING("Failed to add connection to config! %d:%s", Result.error().Code, Result.error().Message.c_str());
				}
			} else {
				LOG_WARNING("Invalid connection");
			}
		}
	}

	if (Content.contains(NConfigFields::LAST_CONNECTION_FIELD) && Content[NConfigFields::LAST_CONNECTION_FIELD].is_object()) {
		auto ConnectionItem = Content[NConfigFields::LAST_CONNECTION_FIELD];
		if (ConnectionItem.contains(NConfigFields::CONNECTION_FIELD)) {
			ParseConnectionParams(&Config.LastActiveConnection.Connection, ConnectionItem[NConfigFields::CONNECTION_FIELD]);
		}

		if (ConnectionItem.contains(NConfigFields::DATABASE_FIELD)) {
			ParseDatabaseConnectionParams(&Config.LastActiveConnection.Database, ConnectionItem[NConfigFields::DATABASE_FIELD]);
		}
	}
}

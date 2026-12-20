#include "TUI/Serialization/JSONConfigSerializer.h"
#include "Core/System/Config.h"
#include "nlohmann/json.hpp"
#include <fstream>
#include <chrono>
#include <stdexcept>
#include "TUI/Utils/ApplicationPaths.h"
#ifdef _WIN32
#include <windows.h>
#endif
#include "TUI/System/Logger.h"

using namespace nlohmann;

CJSONConfigSerializer::CJSONConfigSerializer(std::filesystem::path Path) : ConfigPath(std::move(Path)) {}

static void WriteConfig(const std::filesystem::path& Path, const json& Content, bool NewFile)
{
	namespace fs = std::filesystem;
	auto Output = Path;
	if (!NewFile) Output += ".tmp." + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
	try {
		std::ofstream File(Output, std::ios::out | std::ios::noreplace);
		if (!File) throw std::runtime_error("Cannot create configuration file: " + ApplicationPaths::ToUtf8(Output));
		File << std::setw(4) << Content << '\n';
		File.flush();
		if (!File) throw std::runtime_error("Cannot write configuration file: " + ApplicationPaths::ToUtf8(Output));
		File.close();
		if (!File) throw std::runtime_error("Cannot close configuration file");
		if (!NewFile) {
#ifdef _WIN32
			if (!MoveFileExW(Output.c_str(), Path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) throw std::runtime_error("Cannot replace configuration file");
#else
			fs::rename(Output, Path);
#endif
		}
	} catch (...) {
		if (!NewFile) { std::error_code Error; fs::remove(Output, Error); }
		throw;
	}
}

static void NormalizeLocalPaths(json& Object, const std::filesystem::path& LegacyDirectory)
{
	if (Object.is_object()) {
		if (Object.contains("Path") && Object.contains("Type") && Object["Type"] == 0) {
			auto Path = ApplicationPaths::FromUtf8(Object["Path"].get<std::string>());
			if (!Path.empty() && Path.is_relative()) {
				if (LegacyDirectory.empty()) throw std::runtime_error("Relative database path in config.json. Replace it with its original absolute path before launching.");
				Path = LegacyDirectory / Path;
				if (!std::filesystem::is_regular_file(Path)) throw std::runtime_error("Legacy relative database does not exist: " + ApplicationPaths::ToUtf8(Path));
				Object["Path"] = ApplicationPaths::ToUtf8(std::filesystem::canonical(Path));
			}
		}
		for (auto& Value : Object.items()) NormalizeLocalPaths(Value.value(), LegacyDirectory);
	} else if (Object.is_array()) {
		for (auto& Value : Object) NormalizeLocalPaths(Value, LegacyDirectory);
	}
}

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

void CJSONConfigSerializer::Serialize(const CConfig& Config)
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

	WriteConfig(ConfigPath, NewConfig, !std::filesystem::exists(ConfigPath));
}

void CJSONConfigSerializer::Deserialize(CConfig& Config)
{
	Config.LastActiveConnection = {
		.Connection = {.Type = EConnectionType::Remote, .Params = SRemoteParams{}},
		.Database = {
			.Type = EDatabaseType::Unknown,
			.Params = {.Type = EConnectionType::Remote, .Params = SRemoteParams{}}
		}
	};
	const bool NewFile = !std::filesystem::exists(ConfigPath);
	const auto Legacy = std::filesystem::current_path() / "LazyTODO.conf.json";
	const bool Migrate = NewFile && std::filesystem::exists(Legacy);
	if (NewFile && !Migrate) {
		Serialize(Config);
		return;
	}
	std::ifstream File(Migrate ? Legacy : ConfigPath);
	if (!File) throw std::runtime_error("Cannot read configuration file");
	json Content = json::parse(File);
	if (File.bad()) throw std::runtime_error("Failed reading configuration file");
	if (!Content.is_object() || (Content.contains("Connections") && !Content["Connections"].is_array()))
		throw std::runtime_error("Invalid configuration object or Connections array");
	NormalizeLocalPaths(Content, Migrate ? Legacy.parent_path() : std::filesystem::path{});

	if (Content.contains(NConfigFields::CONNECTIONS_FIELD) && Content[NConfigFields::CONNECTIONS_FIELD].is_array()) {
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
				throw std::runtime_error("Invalid configured connection");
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

	if (Migrate) {
		WriteConfig(ConfigPath, Content, true);
	}
}

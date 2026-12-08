#pragma once
#include <string>
#include <variant>
#include <vector>
#include "Core/System/Database/Types.h"

enum class EConnectionType {
	Local = 0,
	Remote
};

enum class EConnectionState {
	Connected,
	Disconnected
};

enum class ESynchronizationState {
	Synchronized,
	NotSynchronized
};

static inline const char* ConnectionTypeToString(EConnectionType Type)
{
	switch (Type) {
	case EConnectionType::Local:
		return "Local";

	case EConnectionType::Remote:
		return "Remote";

	default:
		return "Unknown";
	}
}

static inline const char* ConnectionStateToString(EConnectionState State)
{
	switch (State) {
	case EConnectionState::Connected:
		return "Connected";

	case EConnectionState::Disconnected:
		return "Disconnected";

	default:
		return "Unknown";
	}
}

static inline const char* SynchronizationStateToString(ESynchronizationState State)
{
	switch (State) {
	case ESynchronizationState::Synchronized:
		return "Synchronized";

	case ESynchronizationState::NotSynchronized:
		return "Not Synchronized";

	default:
		return "Unknown";
	}
}

struct SRemoteParams {
	std::string URL;
	int Port;
	bool operator==(const SRemoteParams&) const = default;
};

struct SLocalParams{
	std::string Path;
	bool operator==(const SLocalParams&) const = default;
};

struct SConnectionParams {
	EConnectionType Type;
	std::variant<SLocalParams, SRemoteParams> Params;

	bool operator==(const SConnectionParams&) const = default;
	bool IsValid() const {
		switch(Type) {
		case EConnectionType::Remote:
			return !std::get<SRemoteParams>(Params).URL.empty() && (std::get<SRemoteParams>(Params).Port > 0);
		default:
			return true;
		};
	}
};


struct SSecurityParams {
	std::string User;
	std::string Password;

	bool operator==(const SSecurityParams&) const = default;
	bool IsValid() const {
		return true;
	}

};

struct SDatabaseConnectionParams {
	EDatabaseType Type;
	SConnectionParams Params;
	SSecurityParams SecurityParams;

	bool operator==(const SDatabaseConnectionParams&) const = default;
	bool IsValid() const {
		return Params.IsValid() && SecurityParams.IsValid();
	}

};

struct SConnection {
	SConnectionParams Connection;
	SDatabaseConnectionParams Database;

	bool operator==(const SConnection&) const = default;

	bool IsValid() const {
		return Connection.IsValid() && Database.IsValid();
	}
};


using TConnectionsRef = std::reference_wrapper<const std::vector<SConnection>>;

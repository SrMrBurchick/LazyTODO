#pragma once

enum class EDatabaseType {
	SQLite = 0,
	Unknown
};

static inline const char* DatabaseTypeToString(EDatabaseType Type)
{
	switch (Type) {
	case EDatabaseType::SQLite:
		return "SQLite";

	case EDatabaseType::Unknown:
	default:
		return "Unknown";
	}
}

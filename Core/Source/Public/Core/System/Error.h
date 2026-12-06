#pragma once

#include <string>
#include <expected>

enum class EErrorCode
{
    Unknown,
    NotFound,
    AlreadyExists,

    ConnectionFailed,
    DatabaseError,
    NetworkError,
    Timeout,
	ConfigError,

    InvalidData
};

struct SError
{
    EErrorCode Code = EErrorCode::Unknown;
    std::string Message;
};

template<typename T>
using TResult = std::expected<T, SError>;

using TError = std::unexpected<SError>;

#include "TUI/UI/Platform/FileDialog/SystemDirectoryPicker.h"
#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <string_view>
#include <utility>
#include <vector>
#ifndef _WIN32
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {

std::optional<std::string> RunPicker(std::vector<std::string> Arguments, bool& bStarted)
{
	int Output[2];
	if (pipe2(Output, O_CLOEXEC) != 0) {
		return std::nullopt;
	}

	std::vector<char*> Argv;
	for (auto& Argument : Arguments) {
		Argv.push_back(Argument.data());
	}
	Argv.push_back(nullptr);

	posix_spawn_file_actions_t Actions;
	int Result = posix_spawn_file_actions_init(&Actions);
	pid_t Process = 0;
	if (Result == 0) {
		Result = posix_spawn_file_actions_adddup2(&Actions, Output[1], STDOUT_FILENO);
		if (Result == 0) {
			Result = posix_spawn_file_actions_addopen(&Actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
		}
		if (Result == 0) {
			Result = posix_spawn_file_actions_addopen(&Actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
		}
		if (Result == 0) {
			Result = posix_spawnp(&Process, Argv.front(), &Actions, nullptr, Argv.data(), environ);
		}
		posix_spawn_file_actions_destroy(&Actions);
	}
	close(Output[1]);

	if (Result != 0) {
		close(Output[0]);
		return std::nullopt;
	}
	bStarted = true;

	std::string Path;
	char Buffer[4096];
	ssize_t Count;
	do {
		Count = read(Output[0], Buffer, sizeof(Buffer));
		if (Count > 0) {
			Path.append(Buffer, static_cast<std::size_t>(Count));
		}
	} while (Count > 0 || (Count < 0 && errno == EINTR));
	close(Output[0]);

	int Status = 0;
	pid_t WaitResult;
	do {
		WaitResult = waitpid(Process, &Status, 0);
	} while (WaitResult < 0 && errno == EINTR);
	if (Count < 0 || WaitResult < 0 || !WIFEXITED(Status) || WEXITSTATUS(Status) != 0) {
		return std::nullopt;
	}

	if (Path.ends_with('\n')) {
		Path.pop_back();
	}
	std::error_code Error;
	if (Path.empty() || !std::filesystem::is_directory(Path, Error)) {
		return std::nullopt;
	}
	return Path;
}

}

std::optional<std::string> CSystemDirectoryPicker::PickDirectory(const std::string& InitialDirectory)
{
	const auto* Display = std::getenv("DISPLAY");
	const auto* Wayland = std::getenv("WAYLAND_DISPLAY");
	if ((!Display || !*Display) && (!Wayland || !*Wayland)) {
		return std::nullopt;
	}

	std::error_code Error;
	std::filesystem::path StartPath;
	if (!InitialDirectory.empty() && std::filesystem::is_directory(InitialDirectory, Error)) {
		StartPath = std::filesystem::absolute(InitialDirectory, Error);
		if (Error) {
			StartPath.clear();
		}
	}

	if (StartPath.empty() && !InitialDirectory.empty()) {
		auto Parent = std::filesystem::path(InitialDirectory).parent_path();
		if (std::filesystem::is_directory(Parent, Error)) StartPath = std::move(Parent);
	}

	for (const std::string_view Tool : {"zenity", "kdialog", "yad"}) {
		std::vector<std::string> Arguments{std::string(Tool)};
		if (Tool == "kdialog") {
			Arguments.emplace_back("--getexistingdirectory");
			Arguments.push_back(StartPath.empty() ? "." : StartPath.string());
		} else {
			Arguments.emplace_back(Tool == "zenity" ? "--file-selection" : "--file");
			Arguments.emplace_back("--directory");
			if (!StartPath.empty()) {
				Arguments.push_back("--filename=" + (StartPath / "").string());
			}
		}

		bool bStarted = false;
		auto Path = RunPicker(std::move(Arguments), bStarted);
		if (bStarted) {
			return Path;
		}
	}
	return std::nullopt;
}

#else
// The editable path field remains available on Windows without external picker tools.
std::optional<std::string> CSystemDirectoryPicker::PickDirectory(const std::string&)
{
 return std::nullopt;
}
#endif

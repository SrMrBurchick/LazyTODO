#include "TUI/UI/Platform/FileDialog/SystemDirectoryPicker.h"
#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <string_view>
#include <utility>
#include <vector>

namespace {
enum class EPicker { Directory, Database, OpenJson, SaveJson };
}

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
	return Path;
}

std::optional<std::string> PickPath(const std::string& InitialDirectory, EPicker Mode)
{
	const bool bDirectory = Mode == EPicker::Directory;
	const bool bSave = Mode == EPicker::SaveJson;
	const bool bJson = bSave || Mode == EPicker::OpenJson;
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

	if (bSave) {
		const std::filesystem::path Initial(InitialDirectory);
		if (StartPath.empty()) StartPath = std::filesystem::current_path(Error);
		StartPath /= Initial.filename().empty() || std::filesystem::is_directory(Initial, Error)
			? "LazyTODO.json" : Initial.filename();
	}

	for (const std::string_view Tool : {"zenity", "kdialog", "yad"}) {
		std::vector<std::string> Arguments{std::string(Tool)};
		if (Tool == "kdialog") {
			Arguments.emplace_back(bDirectory ? "--getexistingdirectory" :
				bSave ? "--getsavefilename" : "--getopenfilename");
			Arguments.push_back(StartPath.empty() ? "." : StartPath.string());
			if (bJson) Arguments.emplace_back("JSON files (*.json);;All Files (*)");
			else if (!bDirectory) Arguments.emplace_back("SQLite databases (*.db *.sqlite *.sqlite3);;All Files (*)");
		} else {
			Arguments.emplace_back(Tool == "zenity" ? "--file-selection" : "--file");
			if (bDirectory) {
				Arguments.emplace_back("--directory");
			} else {
				if (bSave) Arguments.emplace_back("--save");
				Arguments.emplace_back(bJson ? "--file-filter=JSON files | *.json"
					: "--file-filter=SQLite databases | *.db *.sqlite *.sqlite3");
				Arguments.emplace_back("--file-filter=All Files | *");
			}
			if (!StartPath.empty()) {
				Arguments.push_back("--filename=" + (bSave ? StartPath : StartPath / "").string());
			}
		}

		bool bStarted = false;
		auto Path = RunPicker(std::move(Arguments), bStarted);
		if (bStarted) {
			if (!Path || Path->empty()) return std::nullopt;
			if (bSave) return Path;
			const bool bValid = bDirectory ? std::filesystem::is_directory(*Path, Error)
										  : std::filesystem::is_regular_file(*Path, Error);
			return bValid ? Path : std::nullopt;
		}
	}
	return std::nullopt;
}

}

#else
#include "TUI/Utils/ApplicationPaths.h"
#include <windows.h>
#include <commdlg.h>

namespace {
std::optional<std::string> PickPath(const std::string& InitialPath, EPicker Mode)
{
	const bool bSave = Mode == EPicker::SaveJson;
	std::error_code Error;
	auto Directory = ApplicationPaths::FromUtf8(InitialPath);
	std::wstring Suggestion = L"LazyTODO.json";
	if (!std::filesystem::is_directory(Directory, Error)) {
		if (Directory.has_filename()) Suggestion = Directory.filename().wstring();
		Directory = Directory.parent_path();
	}

	std::vector<wchar_t> FileName(32768);
	if (bSave && Suggestion.size() < FileName.size()) Suggestion.copy(FileName.data(), Suggestion.size());
	OPENFILENAMEW Dialog{};
	Dialog.lStructSize = sizeof(Dialog);
	Dialog.lpstrFilter = Mode == EPicker::Database
		? L"SQLite databases (*.db, *.sqlite, *.sqlite3)\0*.db;*.sqlite;*.sqlite3\0All Files\0*.*\0"
		: L"JSON files (*.json)\0*.json\0All Files\0*.*\0";
	Dialog.nFilterIndex = 1;
	Dialog.lpstrFile = FileName.data();
	Dialog.nMaxFile = static_cast<DWORD>(FileName.size());
	Dialog.lpstrInitialDir = Directory.empty() ? nullptr : Directory.c_str();
	Dialog.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_NOTESTFILECREATE;
	if (bSave) {
		Dialog.lpstrDefExt = L"json";
		if (!GetSaveFileNameW(&Dialog)) return std::nullopt;
	} else {
		Dialog.Flags |= OFN_FILEMUSTEXIST;
		if (!GetOpenFileNameW(&Dialog)) return std::nullopt;
	}
	return ApplicationPaths::ToUtf8(FileName.data());
}

}
#endif

// The editable path field remains available on Windows without external picker tools.
std::optional<std::string> CSystemDirectoryPicker::PickDirectory(const std::string& InitialDirectory)
{
#ifdef _WIN32
	return std::nullopt;
#else
	return PickPath(InitialDirectory, EPicker::Directory);
#endif
}

std::optional<std::string> CSystemDirectoryPicker::PickDatabaseFile(const std::string& InitialPath)
{
	return PickPath(InitialPath, EPicker::Database);
}

std::optional<std::string> CSystemDirectoryPicker::PickJsonFile(const std::string& InitialPath)
{
	return PickPath(InitialPath, EPicker::OpenJson);
}

std::optional<std::string> CSystemDirectoryPicker::SaveJsonFile(const std::string& InitialPath)
{
	return PickPath(InitialPath, EPicker::SaveJson);
}

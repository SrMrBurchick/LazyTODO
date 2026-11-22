#include "cpptui.hpp"
#include "Core/Database/DatabaseManager.h"
#include "Core/System/Logger.h"
#include "App/Config.h"

using namespace cpptui;

int main() {
	// TUI EXAMPLE
    // // Optional: Set Theme
    // Theme::set_theme(Theme::Dark());

    // App app;
    // auto root = std::make_shared<Vertical>();
    
    // auto btn = std::make_shared<Button>("Click Me", [](){
    //     Theme::set_theme(Theme::Light()); // Toggle theme on click
    // });
    
    // root->add(btn);
    // // Add a spacer
    // root->add(std::make_shared<VerticalSpacer>(1));
    
    // app.run(root);

	// DatabaseManager Manager;
	// if (IDatabase* Database = Manager.CreateNewConnection(EDatabaseType::SQLite, "/home/srmrburchick/Projects/LazyTODO/LazyTODO.db")) {
	// 	Database->GetProjects();
	// }

	DatabaseManager Manager;
	Config::Init();

	if (!Config::IsInitialized()) {
		Config::AddNewConnection(EDatabaseType::SQLite, {"/home/srmrburchick/Projects/LazyTODO/LazyTODO.db"});
		Config::Save();
	} else {
		auto Connections = Config::GetConfiguredDatabases();
		for (auto Connection : Connections) {
			if (IDatabase* Database = Manager.CreateNewConnection(Connection.first, Connection.second)) {
				Database->GetProjects();
			}
		}
	}

	Config::Close();
	Logger::Close();
    return 0;
}

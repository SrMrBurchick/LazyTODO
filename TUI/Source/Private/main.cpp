#include "cpptui.hpp"
#include "Core/Database/DatabaseManager.h"
#include "Core/System/Logger.h"
#include "App/Config.h"
#include "App/Application.h"

using namespace cpptui;

int main(int argc, char* argv[]) {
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

	Application app;
	app.Initialize();
	app.Run(argc, argv);
	// DatabaseManager Manager;

	// LOG_INFO("CLI Arguments: %d", argc);

	// if (argc > 1) {
		
	// } else {
		
	// }

	// if (!Config::IsInitialized()) {
	// 	Config::AddNewConnection(EDatabaseType::SQLite, {"/home/srmrburchick/Projects/LazyTODO/LazyTODO.db"});
	// 	Config::Save();
	// } else {
	// 	auto Connections = Config::GetConfiguredDatabases();
	// 	for (auto Connection : Connections) {
	// 		if (IDatabase* Database = Manager.CreateNewConnection(Connection.first, Connection.second)) {
	// 			auto Projects = Database->GetProjects();
	// 			for (const auto& Project : Projects) {
	// 				Project.PrintInfo();
	// 			}
	// 		}
	// 	}
	// }
    return 0;
}

use std::clone;

use crate::{
    app::{
		cli::commands::create_command,
		events::{Request, Response, SelectionRequest, SelectionResponse},
		ui::app_widget::AppWidget,
		workers::{
			base::worker::Worker,
			database_worker::DatabaseWorker,
			history_worker::HistoryWorker,
			popup_worker::PopupWorker
		}
	},
	core::{config::Config, database_manager::Database}
};

use tokio::sync::mpsc;
use tracing::info;
use std::sync::Arc;

use super::{managers::{config_manager, context_manager::ContextManager}, ui::screens::EScreen, ui::app_widget};

pub struct App {
	active_screen: EScreen
}

impl App {
    pub fn new() -> App {
        App {
			active_screen: EScreen::MainMenu
        }
    }

	fn get_active_screen(&self) {
		
	}

    pub async fn run(&mut self) {
        self.initialize();

        // Test CLI
        let args: Vec<String> = std::env::args().collect();
        if args.len() > 1 {
            let title = env!("CARGO_PKG_NAME");
            let version = env!("CARGO_PKG_VERSION");
            println!("{title} {version}");
            let mut database = Database::default();
            database.initialize();
            let mut command = create_command(args[1].as_str());
            command.construct(&args);
            match command.execute(&mut database) {
                Ok(_) => {
                    println!("Done");
                },
                Err(e) => {
                    eprintln!("Failed {e}");
                },
            }
        } else {
            let (request_tx, request_rx) = mpsc::channel::<Request>(32);
            let (response_tx, response_rx) = mpsc::channel::<Response>(32);

            let mut app_widget = AppWidget::new(request_tx, response_rx);
            let mut terminal = ratatui::init();

            // tokio::spawn(async move {
            //     App::setup_workers(response_tx, request_rx).await;
            // });

            app_widget.initialize();
            app_widget.run(&mut terminal).await;

            ratatui::restore();
        }
    }

	async fn setup_workspace(tx: mpsc::Sender<Response>, mut rx: mpsc::Receiver<Request>) {
	    let mut database = Database::default();
        database.initialize();

		ContextManager::get_mut().init(database.get_projects().unwrap_or(vec![]), database.get_tasks(None).unwrap_or(vec![]));

        let mut database_worker = DatabaseWorker::new(database);
        let mut history_worker = HistoryWorker::new();
        let mut popup_worker = PopupWorker::new();

        while let Some(request) = rx.recv().await {
            match request {
                Request::Database(db_request) => {
                    match database_worker.handle_request(db_request) {
                        Ok(response) => {
                            history_worker.save_response(response.clone());
							ContextManager::get_mut().handle_response(response.clone());
                            tx.send(response).await;
                        },
                        Err(_) => {},
                    }
                },
                Request::History(history_request) => {
                    match history_worker.handle_request(history_request) {
                        Ok(response) => {
                            tx.send(response).await;
                        },
                        Err(_) => {}
                    }
                },
                Request::Selection(selection) => {
                    match selection {
                        SelectionRequest::Selected(target, first, second) => {
                            tx.send(Response::Selection(SelectionResponse::Selected(target, first, second))).await;
                        }
                        _ => {},
                    }
                },
                Request::Popup(popup) => {
                    match popup_worker.handle_request(popup) {
                        Ok(response) => {
                            tx.send(response).await;
                        },
                        Err(_) => {},
                    }
                }
                Request::Exit => {
                    return;
                }
                _ => {

                }
            }
        }
	}

    async fn setup_workers(tx: mpsc::Sender<Response>, mut rx: mpsc::Receiver<Request>) {
        let mut database = Database::default();
        database.initialize();

		ContextManager::get_mut().init(database.get_projects().unwrap_or(vec![]), database.get_tasks(None).unwrap_or(vec![]));

        let mut database_worker = DatabaseWorker::new(database);
        let mut history_worker = HistoryWorker::new();
        let mut popup_worker = PopupWorker::new();

        while let Some(request) = rx.recv().await {
            match request {
                Request::Database(db_request) => {
                    match database_worker.handle_request(db_request) {
                        Ok(response) => {
                            history_worker.save_response(response.clone());
							ContextManager::get_mut().handle_response(response.clone());
                            tx.send(response).await;
                        },
                        Err(_) => {},
                    }
                },
                Request::Popup(popup) => {
                    match popup_worker.handle_request(popup) {
                        Ok(response) => {
                            tx.send(response).await;
                        },
                        Err(_) => {},
                    }
                }
                Request::Exit => {
                    return;
                }
                _ => {

                }
            }
        }
    }

    // Load config data
    fn initialize(&mut self) {
		config_manager::get_mut().init();
    }
}

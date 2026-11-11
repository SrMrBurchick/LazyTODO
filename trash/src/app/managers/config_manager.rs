use tracing::info;

use crate::{app::{base::{
    projects::{projects_to_widget_list, Project}, tasks::{sub_tasks_to_widget_list, tasks_to_widget_list, Task}, Target, TargetInfo, TargetStatusInfo
}, events::{event_listener::EventsListener, Response}, ui::views::list_view::ListViewItem}, core::config::Config};

use std::sync::{Arc, Mutex, OnceLock, RwLock, RwLockReadGuard, RwLockWriteGuard};

static INSTANCE: OnceLock<Arc<RwLock<Config>>> = OnceLock::new();

fn instance() -> &'static Arc<RwLock<Config>> {
	INSTANCE.get_or_init(|| {
		Arc::new(RwLock::new(Config::new()))
	})
}

pub fn get() -> RwLockReadGuard<'static, Config> {
	instance().read().unwrap()
}

pub fn get_mut() -> RwLockWriteGuard<'static, Config> {
	instance().write().unwrap()
}

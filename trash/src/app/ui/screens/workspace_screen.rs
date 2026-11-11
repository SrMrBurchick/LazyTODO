use super::base::screen::Screen;
use crossterm::event::KeyEvent;
use ratatui::{buffer::Buffer, layout::Rect, widgets::Widget, Frame};

use crate::app::events::Request;

pub struct WorkspaceScreen {
	
}

impl WorkspaceScreen {
	pub fn new() -> Self {
		WorkspaceScreen {}
	}
}

impl Screen for WorkspaceScreen {
	
	fn render_frame(&mut self, frame: &mut Frame, area: Rect) {
		
	}

	fn handle_key(&mut self, key: KeyEvent) -> Result<Request, String> {
		Ok(Request::Nothing)
	}
}

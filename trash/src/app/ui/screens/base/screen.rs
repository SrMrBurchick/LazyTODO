use crossterm::event::KeyEvent;
use ratatui::{buffer::Buffer, layout::Rect, widgets::Widget, Frame};

use crate::app::events::Request;

pub trait Screen {
	fn render_frame(&mut self, frame: &mut Frame, area: Rect);
    fn handle_key(&mut self, key: KeyEvent) -> Result<Request, String>;
}

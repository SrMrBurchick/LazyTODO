use super::base::screen::Screen;
use crossterm::event::KeyEvent;
use ratatui::{buffer::Buffer, layout::{Constraint, Rect}, style::Style, widgets::{Block, Borders, Widget}, Frame};
use crate::app::ui::{styles, views::button_view::{ButtonData, ButtonView}};

use crate::app::events::Request;

pub struct MainMenuScreen {
	buttons: Vec<ButtonView>
	
}

impl MainMenuScreen {
	pub fn new() -> Self {
		MainMenuScreen {
			buttons: vec![
				ButtonView::new(ButtonData {
					value: "New workspace".to_string(),
					click_action: None
				})
			]
		}
	}

	fn test(&mut self) {
		
	}

	pub fn initialize(&mut self) {
		let mut button = ButtonView::new(ButtonData {
			value: "New workspace".to_string(),
			click_action: None
		});

		// button.set_on_click(move || {
		// 	self.test();
		// });
	}
}

impl Screen for MainMenuScreen {
	fn render_frame(&mut self, frame: &mut Frame, area: Rect) {
		let title = env!("CARGO_PKG_NAME");
		let version = env!("CARGO_PKG_VERSION");

		let block = Block::new().title(format!("{title}•v{version}"))
			.borders(Borders::ALL)
			.border_style(Style::default().fg(styles::BORDER_ACTIVE));
		let block_area = area.centered(Constraint::Percentage(60), Constraint::Percentage(70));
		let inner = block.inner(block_area);
		block.render(block_area, frame.buffer_mut());
	}

	fn handle_key(&mut self, key: KeyEvent) -> Result<Request, String> {
		Ok(Request::Nothing)
	}
}

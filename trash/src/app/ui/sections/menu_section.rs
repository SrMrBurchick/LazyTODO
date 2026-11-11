use crossterm::event::{self, KeyCode, KeyEvent};
use ratatui::buffer::Buffer;
use ratatui::layout::{Constraint, Layout, Rect};
use ratatui::style::{Color, Modifier, Style, Stylize};
use ratatui::text::Line;
use ratatui::widgets::{
    Block, Borders, HighlightSpacing, List, ListItem, ListState, Padding, Paragraph,
    StatefulWidget, Widget, Wrap,
};
use ratatui::{Frame, symbols};

use crate::app::base::Target;
use crate::app::events::{DatabaseRequest, Request};
use crate::app::managers::context_manager::ContextManager;
use crate::app::ui::sections::ESectionId;
use crate::app::ui::views::base::view::{View, ViewStateController};
use crate::app::ui::views::list_view::ListViewItem;
use crate::app::{events::Response, ui::{sections::base::section::Section, styles, views::list_view::ListView}};

pub struct MenuSection {
    view: ListView,
    focused: bool
}

impl MenuSection {
    pub fn new() -> Self {
        MenuSection {
            view: ListView::new(""),
            focused: true
        }
    }
}

impl Section for MenuSection {
    fn initialize(&mut self) {
    }

    fn handle_response(&mut self, response: &Response) -> Result<Request, String> {
        Ok(Request::Nothing)
    }

    fn reset(&mut self) {
    }

    fn get_id(&self) -> Option<ESectionId> {
        Some(ESectionId::Menu)
    }

    fn handle_key(&mut self, key: crossterm::event::KeyEvent) -> Result<Request, String> {
        self.view.handle_key(key)
    }

    fn render(&mut self, area: Rect, frame: &mut Frame) {
        self.view.render(area, frame.buffer_mut());
    }

    fn mark_selected(&mut self, is_selected: bool) {
        self.view.mark_selected(is_selected);
    }
}

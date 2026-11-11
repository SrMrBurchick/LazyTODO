use ratatui::{Frame, layout::Rect};

pub trait UIComponent {
    fn render_frame(&mut self, frame: &mut Frame, area: Rect);
}

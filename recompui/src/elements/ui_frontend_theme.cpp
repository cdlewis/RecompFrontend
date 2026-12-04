#include "ui_frontend_theme.h"
#include "ui_element.h"

namespace {
recompui::theme::FrontendTheme make_theme_from_current_values() {
    recompui::theme::FrontendTheme result{};
    for (std::size_t i = 0; i < result.colors.size(); i++) {
        result.colors[i] = recompui::theme::get_theme_color(static_cast<recompui::theme::color>(i));
    }
    result.in_game_player_assignment.page.set_background_color(
        result.colors[static_cast<std::size_t>(recompui::theme::color::Background1)]);
    result.in_game_player_assignment.content.set_background_color(
        result.colors[static_cast<std::size_t>(recompui::theme::color::ModalOverlay)]);
    result.in_game_player_assignment.heading.set_color(
        result.colors[static_cast<std::size_t>(recompui::theme::color::Text)]);
    result.in_game_player_assignment.description.set_color(
        result.colors[static_cast<std::size_t>(recompui::theme::color::TextDim)]);
    return result;
}

recompui::theme::FrontendTheme& current_theme() {
    static recompui::theme::FrontendTheme value = make_theme_from_current_values();
    return value;
}
} // namespace

recompui::theme::FrontendTheme recompui::theme::make_default_frontend_theme() {
    return make_theme_from_current_values();
}

void recompui::theme::set_frontend_theme(const FrontendTheme& frontend_theme) {
    current_theme() = frontend_theme;
    for (std::size_t i = 0; i < current_theme().colors.size(); i++) {
        set_theme_color(static_cast<color>(i), current_theme().colors[i]);
    }
    set_border_radius_sm(current_theme().border_radius_sm);
    set_border_radius_md(current_theme().border_radius_md);
    set_border_radius_lg(current_theme().border_radius_lg);
    set_border_width(current_theme().border_width);
}

const recompui::theme::FrontendTheme& recompui::theme::get_frontend_theme() {
    return current_theme();
}

void recompui::theme::CaptionAppearance::apply(Element& label, Element* source) const {
    static_cast<Style&>(label).apply_style(style);
    label.set_font_size_snapping(snap_font_size);
    if (!blend_highlight_family.empty())
        label.set_text_crossfade(blend_base_family, blend_highlight_family, source);
    if (ink_center_bias) label.center_text_ink(*ink_center_bias);
}

void recompui::theme::ControlAppearance::apply(Element& control, ControlStates states, Element* label,
                                               Element* image, Element* focus_element, Element* source) const {
    static_cast<Style&>(control).apply_style(normal);
    if (states.hover) states.hover->apply_style(hover);
    if (states.focus) states.focus->apply_style(focus);
    if (states.selected) states.selected->apply_style(selected);
    if (states.disabled) states.disabled->apply_style(disabled);
    if (states.hover_disabled) states.hover_disabled->apply_style(hover_disabled);
    if (interaction) control.set_interaction_flash(interaction->from, interaction->to, source,
                                                  interaction->include_selected, interaction->period_seconds);
    if (label) caption.apply(*label, &control);
    if (image) static_cast<Style&>(*image).apply_style(icon);
    if (focus_element) static_cast<Style&>(*focus_element).apply_style(focus_border);
    control.apply_styles();
}

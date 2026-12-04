#include "ui_tab_set.h"
#include "ui_utils.h"
#include "ui_frontend_theme.h"
#include "recompui/recompui.h"

namespace recompui {

Tab::Tab(ResourceId rid, Element *parent, int tab_index, std::string_view text, on_change_tab_callback on_select_tab) :
    Element(rid, parent, Events(EventType::Click, EventType::Hover, EventType::Enable, EventType::Focus), "button", false)
{
    this->tab_index = tab_index;
    this->on_select_tab = std::move(on_select_tab);
    set_visible(true);
    set_position(Position::Relative);
    set_margin(0);
    set_padding_top(tab_vertical_padding);
    set_padding_bottom(tab_vertical_padding);
    set_padding_left(tab_horizontal_padding);
    set_padding_right(tab_horizontal_padding);
    set_focusable(true);
    set_tab_index_auto();
    set_cursor(Cursor::Pointer);

    set_color(theme::color::TextInactive);
    set_background_color(theme::color::Transparent);
    set_opacity(1.0f);

    hover_style.set_color(theme::color::WhiteA80);
    checked_style.set_color(theme::color::White);
    pulsing_style.set_color(theme::color::WhiteA80);

    disabled_style.set_cursor(Cursor::None);
    disabled_style.set_color(theme::color::TextDim);
    disabled_style.set_opacity(0.5f);

    ContextId context = get_current_context();
    label = context.create_element<Label>(this, std::string{text}, theme::Typography::Header3);


    indicator = context.create_element<Element>(this, 0, "div", false);
    indicator->set_display(Display::Block);
    indicator->set_position(Position::Absolute);
    indicator->set_height(2.0f);
    indicator->set_bottom(2.0f);
    indicator->set_left(0.0f);
    indicator->set_right(0.0f);
    indicator->set_background_color(theme::color::Transparent);
    if (theme::get_frontend_theme().tab) indicator->set_display(Display::None);

    add_style(&hover_style, { hover_state });
    add_style(&checked_style, { checked_state });
    add_style(&pulsing_style, { focus_state });
    add_style(&disabled_style, { disabled_state });
    if (const auto& skin = theme::get_frontend_theme().tab)
        skin->apply(*this, {&hover_style, &pulsing_style, &checked_style, &disabled_style}, label);

}

void Tab::apply_theme(const theme::TabTheme &tab_theme) {
    apply_style(tab_theme.normal);
    hover_style.apply_style(tab_theme.hover);
    checked_style.apply_style(tab_theme.selected);
    pulsing_style.apply_style(tab_theme.pulsing);
    indicator->apply_style(tab_theme.indicator);
    selected_indicator_color = tab_theme.indicator_color;
    indicator->set_background_color(is_selected ? selected_indicator_color : theme::get_theme_color(theme::color::Transparent));
    apply_styles();

}

void Tab::set_visible(bool is_visible) {
    visible = is_visible;
    set_enabled(visible);
    set_focusable(visible);

    if (visible) {
        set_display(default_display_setting);
    } else {
        set_display(Display::None);
        set_as_primary_focus(false);
    }
}

void Tab::process_event(const Event &e) {
    switch (e.type) {
    case EventType::Click:
        on_select_tab(tab_index);
        break;
    case EventType::Hover:
        set_style_enabled(hover_state, std::get<EventHover>(e.variant).active);
        break;
    case EventType::Enable: {
        bool active = std::get<EventEnable>(e.variant).active;
        set_style_enabled(disabled_state, !active);
        indicator->set_background_color(active ? selected_indicator_color : theme::get_theme_color(theme::color::Transparent));
        break;
    }
    case EventType::Focus:
        {
            bool active = std::get<EventFocus>(e.variant).active;

            set_style_enabled(focus_state, active);
            if (active && !theme::get_frontend_theme().tab) {
                queue_update();
            }
        }
        break;
    case EventType::Update:

        if (!theme::get_frontend_theme().tab && is_style_enabled(focus_state) && !is_mouse_active()) {
            recompui::Color pulse_color = recompui::get_pulse_color(750);
            pulsing_style.set_color(pulse_color);
            if (is_selected) {
                indicator->set_background_color(selected_indicator_color);
            } else {
                indicator->set_background_color(theme::color::Transparent);
            }
            apply_styles();
            queue_update();
        }
        else if (is_style_enabled(focus_state)) {
            pulsing_style.set_color(theme::color::White);
            indicator->set_background_color(is_selected ? selected_indicator_color : theme::get_theme_color(theme::color::Transparent));
            apply_styles();
        }
        break;
    default:
        break;
    }
}

void Tab::set_selected(bool enable) {
    is_selected = enable;

    set_as_primary_focus(enable);
    set_style_enabled(checked_state, enable);
    indicator->set_background_color(enable ? selected_indicator_color : theme::get_theme_color(theme::color::Transparent));
}

TabSet::TabSet(ResourceId rid, Element *parent) :
    Element(rid, parent, 0, "div", false)
{
    set_display(Display::Flex);
    set_flex_direction(FlexDirection::Row);
    set_justify_content(JustifyContent::FlexStart);
    set_align_items(AlignItems::Stretch);
    set_gap(0.0f);
    set_as_navigation_container(NavigationType::Horizontal);
}

void TabSet::set_change_tab_callback(on_change_tab_callback callback) {
    change_tab_callback = std::move(callback);
}

int TabSet::add_tab(std::string_view text) {
    ContextId context = get_current_context();
    Tab *tab = context.create_element<Tab>(this, tabs.size(), text, [this](int tab_index) {
        set_active_tab(tab_index, true);
    });
    tabs.push_back(tab);
    if (active_tab < 0) {
        active_tab = 0;
        tab->set_selected(true);
    } else {
        tab->set_selected(false);
    }

    return tabs.size() - 1;
}

void TabSet::set_active_tab(int tab_index, bool report_change) {
    if (tab_index >= static_cast<int>(tabs.size())) {
        return;
    }
    if (active_tab != tab_index) {
        active_tab = tab_index;
        for (int i = 0; i < static_cast<int>(tabs.size()); i++) {
            tabs[i]->set_selected(i == active_tab);
        }
        if (report_change && change_tab_callback) {
            change_tab_callback(active_tab);
        }
    }
}

void TabSet::focus_on_active_tab() {
    if (active_tab >= 0 && active_tab < static_cast<int>(tabs.size())) {
        tabs[active_tab]->focus();
    }
};

void TabSet::apply_theme(const theme::TabTheme &tab_theme) {
    for (Tab *tab : tabs) {
        tab->apply_theme(tab_theme);
    }
}

int TabSet::get_next_tab_in_direction(int index, int direction) {
    if (tabs.size() == 0) {
        return -1;
    }

    int new_index = index + direction;
    while (true) {
        if (new_index < 0) {
            new_index = static_cast<int>(tabs.size()) - 1;
        } else if (new_index >= static_cast<int>(tabs.size())) {
            new_index = 0;
        }

        // Check if wrapped back to the original start index.
        if (new_index == index) {
            // Ensure original index is visible.
            if (tabs[index]->get_visible()) {
                return index;
            }
            return -1;
        }

        if (tabs[new_index]->get_visible()) {
            return new_index;
        }

        new_index += direction;
    }

    return new_index;
}

void TabSet::set_tab_visible(int tab_index, bool is_visible) {
    if (tab_index < 0 || tab_index >= static_cast<int>(tabs.size())) {
        return;
    }
    Tab* tab = tabs[tab_index];
    tab->set_visible(is_visible);
    // Tab getting hidden is active, switch to next available.
    if (!is_visible && active_tab == tab_index) {
        set_active_tab(get_next_tab_in_direction(tab_index, 1), true);
    }
}

} // namespace recompui

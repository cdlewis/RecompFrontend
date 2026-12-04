#include "ui_select.h"
#include "ui_pseudo_border.h"
#include "ui_label.h"
#include "ui_frontend_theme.h"

#include <cassert>
#include <RmlUi/Core/ElementText.h>

namespace recompui {
    Option::Option(ResourceId rid, Element *parent, const SelectOption &option) :
        Element(rid, parent, Events(EventType::Click, EventType::Hover, EventType::Enable, EventType::Focus), "option", false),
        option(option)
    {
        set_input_text(option.value);
        ContextId context = get_current_context();
        set_position(Position::Relative);

        auto label = context.create_element<Label>(this, option.text, theme::Typography::LabelXS);
        label->set_padding_left(8.0f);
        set_border_left_width(4.0f);
        set_border_left_color(theme::color::Transparent);
        set_color(theme::color::TextDim);

        set_padding(12.0f);
        set_height_auto();
        set_width_auto();
        set_overflow(Overflow::Hidden);

        set_min_width(128.0f);

        set_typography(theme::Typography::LabelXS);

        set_background_color(theme::color::Transparent);
        set_cursor(Cursor::Pointer);

        hover_style.set_color(theme::color::Text);
        hover_style.set_background_color(theme::color::Elevated);
        hover_style.set_border_left_color(theme::color::Elevated);
        
        focus_style.set_color(theme::color::Text);
        focus_style.set_background_color(theme::color::Elevated);
        focus_style.set_border_left_color(theme::color::Elevated);

        disabled_style.set_color(theme::color::TextDim, 128);
        disabled_style.set_background_color(theme::color::Transparent);
        disabled_style.set_border_left_color(theme::color::Transparent);
        disabled_style.set_cursor(Cursor::None);

        active_style.set_border_left_color(theme::color::PrimaryL);
        active_style.set_color(theme::color::Text);

        if (const auto& skin = theme::get_frontend_theme().select) {
            skin->option.apply(*this, {&hover_style, &focus_style, &active_style, &disabled_style}, label);
            label->inherit_font_family(); label->inherit_line_height();
        }
        add_style(&hover_style, hover_state);
        add_style(&focus_style, focus_state);
        add_style(&disabled_style, disabled_state);
        add_style(&active_style, "active");
    }

    void Option::process_event(const Event &e) {
        switch (e.type) {
        case EventType::Click:
            break;
        case EventType::Hover:
            printf("Option hovered: %s\n", option.text.c_str());
            set_style_enabled(hover_state, std::get<EventHover>(e.variant).active && is_enabled());
            break;
        case EventType::Enable:
            {
                bool enable_active = std::get<EventEnable>(e.variant).active;
                set_style_enabled(disabled_state, !enable_active);
                if (enable_active) {
                    set_cursor(Cursor::Pointer);
                    set_focusable(true);
                }
                else {
                    set_cursor(Cursor::None);
                    set_focusable(false);
                }
            }
            break;
        case EventType::Focus:
            set_style_enabled(focus_state, std::get<EventFocus>(e.variant).active);
            break;
        case EventType::Update:
            break;
        default:
            assert(false && "Unknown event type.");
            break;
        }
    }

    void Option::set_active(bool is_active) {
        active = is_active;
        set_style_enabled("active", active);
    }

    constexpr std::string_view select_element_selectbox = "selectbox";
    constexpr std::string_view select_element_selectarrow = "selectarrow";
    constexpr std::string_view select_element_selectvalue = "selectvalue";

    constexpr float select_element_height = 48.0f;
    constexpr float select_element_min_width = 128.0f + 64.0f; // 128px for the select box, 64px for the arrow
    constexpr float select_element_padding = 16.0f;
    constexpr float select_element_caret_size = 24.0f;
    constexpr float select_element_value_arrow_gap = 8.0f;

    Select::Select(
        ResourceId rid, Element *parent, std::vector<SelectOption> options, std::string selected_option_value
    ) :
        Element(
            rid,
            parent,
            Events(EventType::Text, EventType::Click, EventType::Hover, EventType::Enable, EventType::Focus, EventType::Navigate),
            "select",
            false),
        selected_option_value(selected_option_value)
    {
        this->options = options;

        ContextId context = get_current_context();

        // Wrapper needed for both the focus border and for the custom select arrow.
        // RmlUI doesn't allow custom children of a select, so we can't add the FocusBorder or the arrow directly to the select element.
        wrapper = context.create_element<Element>(parent, 0, "div", false);
        set_parent(wrapper);

        wrapper->set_display(Display::Block);
        wrapper->set_height(select_element_height);
        wrapper->set_width(100.0f, Unit::Percent);
        wrapper->set_position(Position::Relative);
        
        auto focus_border = context.create_element<FocusBorder>(wrapper, true);
        focus_border->set_border_radius(theme::border::radius_md + theme::border::width * 4.0f);

        set_display(Display::Block);
        set_text_align(TextAlign::Left);
        set_position(Position::Relative);
        set_padding_right(select_element_padding + select_element_caret_size + select_element_value_arrow_gap);
        set_padding_left(select_element_padding);
        set_height(select_element_height);
        set_width(100.0f, Unit::Percent);

        set_min_width(select_element_min_width);

        set_border_width(theme::border::width);
        set_border_radius(theme::border::radius_md);
        set_border_color(theme::color::ElevatedBorder);

        set_typography(theme::Typography::Body);

        set_focusable(true);
        set_color(theme::color::Text);
        set_background_color(theme::color::Transparent);
        set_cursor(Cursor::Pointer);

        set_nav_auto(NavDirection::Up);
        set_nav_auto(NavDirection::Right);
        set_nav_auto(NavDirection::Down);
        set_nav_auto(NavDirection::Left);

        hover_style.set_color(theme::color::Text);
        hover_style.set_background_color(theme::color::Elevated);
        hover_style.set_border_color(theme::color::ElevatedBorder);

        focus_style.set_color(theme::color::Text);
        focus_style.set_background_color(theme::color::Elevated);
        focus_style.set_border_color(theme::color::ElevatedBorderHard);
        
        auto elevated_border_color = theme::get_theme_color(theme::color::ElevatedBorder);
        disabled_style.set_color(theme::color::TextDim, 128);
        disabled_style.set_background_color(theme::color::Transparent);
        disabled_style.set_border_color(theme::color::ElevatedBorder, elevated_border_color.a / 4);
        disabled_style.set_cursor(Cursor::None);
        
        hover_disabled_style.set_color(theme::color::TextDim, 128);
        hover_disabled_style.set_background_color(theme::color::Transparent);
        hover_disabled_style.set_border_color(theme::color::ElevatedBorder, elevated_border_color.a / 4);
        hover_disabled_style.set_cursor(Cursor::None);

        Element selectbox_element = get_element_with_tag_name(select_element_selectbox);
        selectbox_element.set_margin_top(4.0f);
        selectbox_element.set_width_auto();
        selectbox_element.set_padding_top(8.0f);
        selectbox_element.set_padding_bottom(8.0f);
        selectbox_element.set_background_color(theme::color::Background3);
        selectbox_element.set_border_width(theme::border::width);
        selectbox_element.set_border_radius(theme::border::radius_sm);
        selectbox_element.set_border_color(theme::color::BorderSoft);

        Element selectvalue_element = get_element_with_tag_name(select_element_selectvalue);
        selectvalue_element.set_display(Display::Block);
        selectvalue_element.set_position(Position::Absolute);
        selectvalue_element.set_top(50.0f, recompui::Unit::Percent);
        selectvalue_element.set_left(select_element_padding);
        selectvalue_element.set_right(select_element_padding + select_element_caret_size + select_element_value_arrow_gap);
        selectvalue_element.set_width_auto();
        selectvalue_element.set_overflow(Overflow::Hidden);
        selectvalue_element.set_white_space(WhiteSpace::Nowrap);
        selectvalue_element.set_height_auto();
        selectvalue_element.set_translate_2D(0.0f, -50.0f, recompui::Unit::Percent);

        Element selectarrow_element = get_element_with_tag_name(select_element_selectarrow);
        selectarrow_element.set_display(Display::None);
        
        add_option_elements();

        arrow = context.create_element<Svg>(
            wrapper,
            theme::get_frontend_theme().select ? theme::get_frontend_theme().select->indicator_source : "icons/Caret.svg"
        );

        arrow->set_display(Display::Block);

        arrow->set_position(Position::Absolute);
        arrow->set_top(50.0f, recompui::Unit::Percent);
        arrow->set_right(select_element_padding);
        arrow->set_translate_2D(0, -50.0f, recompui::Unit::Percent);

        arrow->set_width(select_element_caret_size);
        arrow->set_height(select_element_caret_size);
        arrow->set_color(theme::color::TextDim);
        // makes clicking on the arrow pass click interactions through to whats beneath it
        arrow->set_pointer_events(PointerEvents::None);
        if (const auto& skin = theme::get_frontend_theme().select) {
            skin->control.apply(*this, {&hover_style, &focus_style, nullptr, &disabled_style, &hover_disabled_style}, this, arrow, focus_border);
            static_cast<Style&>(*wrapper).apply_style(skin->wrapper);
            selectvalue_element.apply_style(skin->value);
            // This is a temporary wrapper, not a managed frontend resource.
            // The live Select owns font snapping and normalizes its cloned caption.
            selectvalue_element.inherit_font_family(); selectvalue_element.inherit_line_height();
            selectbox_element.apply_style(skin->list);
        }


        add_style(&hover_style, hover_state);
        add_style(&focus_style, focus_state);
        add_style(&disabled_style, disabled_state);
        add_style(&hover_disabled_style, { hover_state, disabled_state });

        // Though no styles were added to the wrapper, its needed for FocusBorder to work.
        // FocusBorder can't be added to the select directly because RmlUI doesn't allow any custom children of a select
        wrapper->add_style(&wrapper_focus_style, focus_state);
    }

    Rml::Element* Select::text_rendering_target(Rml::Element* element) {
        // RmlUi copies the selected option into a caption that is not a frontend
        // resource. Keep that native clone's font aligned with this select.
        for (int i = 0; i < element->GetNumChildren(true); ++i) {
            auto* target = element->GetChild(i);
            if (target->GetTagName() != "selectvalue") continue;
            while (target->GetNumChildren() == 1 && !rmlui_dynamic_cast<Rml::ElementText*>(target->GetChild(0)))
                target = target->GetChild(0);
            return target;
        }
        return nullptr;
    }

    void Select::process_event(const Event &e) {
        switch (e.type) {
        case EventType::Click:
            break;
        case EventType::Hover: 
            set_style_enabled(hover_state, std::get<EventHover>(e.variant).active && is_enabled());
            break;
        case EventType::Enable:
            {
                bool enable_active = std::get<EventEnable>(e.variant).active;
                set_style_enabled(disabled_state, !enable_active);
                if (enable_active) {
                    set_cursor(Cursor::Pointer);
                    set_focusable(true);
                }
                else {
                    set_cursor(Cursor::None);
                    set_focusable(false);
                }
            }
            break;
        case EventType::Focus: {
            bool focus_active = std::get<EventFocus>(e.variant).active;
            set_style_enabled(focus_state, focus_active);
            wrapper->set_style_enabled(focus_state, focus_active);
            break;
        }
        case EventType::Text:
            {
                const std::string& opt_value = std::get<EventText>(e.variant).text;

                int index = -1;
                int max_index = static_cast<int>(std::min(options.size(), option_elements.size()));
                for (int i = 0; i < max_index; i++) {
                    if (options[i].value == opt_value) {
                        index = i;
                        option_elements[i]->set_active(true);
                    } else {
                        option_elements[i]->set_active(false);
                    }
                }

                if (index == -1) {
                    break;
                }

                selected_option_index = index;
                for (const auto &callback : change_callbacks) {
                    callback(options[index], selected_option_index);
                }
            }
            break;
        case EventType::Update: {
            Element selectvalue_element = get_element_with_tag_name(select_element_selectvalue);
            if (theme::get_frontend_theme().select) {
                // Bitmap glyphs retain at least one physical pixel per texel, even below their native size.
                // The selected option's cloned label must inherit a line box large enough for those pixels.
                set_line_height(std::max(theme::get_frontend_theme().select->minimum_line_height * get_dp_to_pixel_ratio(), get_font_line_height()), Unit::Px);
            }
            bool is_now_open = selectvalue_element.is_pseudo_class_set("checked");
            if (is_now_open != is_open) {
                is_open = is_now_open;
                if (is_open) {
                    arrow->set_rotation(180.0f);
                } else {
                    arrow->set_rotation(0.0f);
                }
            }
            queue_update();
            break;
        }
        default:
            assert(false && "Unknown event type.");
            break;
        }
    }

    bool Select::handle_navigation_event(Rml::Event &event) {
        const auto key = static_cast<Rml::Input::KeyIdentifier>(event.GetParameter<int>("key_identifier", 0));
        if (key == Rml::Input::KI_ESCAPE &&
            get_element_with_tag_name(select_element_selectvalue).is_pseudo_class_set("checked")) {
            // Cancel the open dropdown before the enclosing modal handles Close.
            event.GetCurrentElement()->Click();
            event.StopPropagation();
            return true;
        }
        return false;
    }

    void Select::add_change_callback(std::function<void(SelectOption& option, int option_index)> callback) {
        change_callbacks.emplace_back(callback);
    }

    void Select::add_option_elements() {
        clear_children();
        option_elements.clear();

        ContextId context = get_current_context();

        for (int i = 0; i < options.size(); i++) {
            auto &option = options[i];
            Option *option_element = context.create_element<Option>(this, option);
            option_elements.push_back(option_element);

            if (!selected_option_value.empty() && option.value == selected_option_value) {
                set_selection(selected_option_value);
                selected_option_index = i;
                option_element->set_active(true);
            }
        }
    }
};

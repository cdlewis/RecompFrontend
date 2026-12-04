#include "ui_assign_players_modal.h"
#include "elements/ui_label.h"
#include "elements/ui_container.h"
#include "elements/ui_frontend_theme.h"
#include "elements/ui_modal.h"
#include "recompui.h"

namespace recompui {

static constexpr float assignment_fade_duration = 0.18f;

recompui::ContextId assign_players_modal_context = recompui::ContextId::null();
AssignPlayersModal* assign_players_modal_instance = nullptr;

namespace localstyles {
namespace padding {
static const float horizontal = 20.0f;
static const float footer_vertical = 20.0f;
static const float header_vertical = 16.0f;
} // namespace padding

namespace gap {
static const float horizontal = 12.0f;
static const float vertical = 20.0f;
} // namespace gap
} // namespace localstyles

static void set_button_side_styles(Element* el) {
    el->set_align_items(AlignItems::Center);
    el->set_width_auto();
    el->set_height_auto();
    el->set_flex_basis_auto();
    el->set_gap(localstyles::gap::horizontal);
}

AssignPlayersModal::AssignPlayersModal(ResourceId rid, Document* parent)
    : Element(rid, parent, Events(EventType::MenuAction), "div", false) {
    assign_players_modal_instance = this;
    recompui::ContextId context = get_current_context();

    set_display(Display::Flex);
    set_flex_direction(FlexDirection::Column);
    const auto& assignment_theme = theme::get_frontend_theme().in_game_player_assignment;
    apply_style(assignment_theme.page);
    set_display(Display::None);
    set_as_navigation_container(NavigationType::Auto);
    set_debug_id("InGamePlayerAssignmentModal");

    Element* modal_overlay = context.create_element<Element>(this);
    modal_overlay->apply_style(assignment_theme.page);

    modal_overlay->set_position(Position::Absolute);
    modal_overlay->set_top(0);
    modal_overlay->set_right(0);
    modal_overlay->set_bottom(0);
    modal_overlay->set_left(0);

    Element* modal_whole_page_wrapper = context.create_element<Element>(this);
    modal_whole_page_wrapper->set_display(Display::Flex);
    modal_whole_page_wrapper->set_position(Position::Absolute);
    modal_whole_page_wrapper->set_top(0);
    modal_whole_page_wrapper->set_right(0);
    modal_whole_page_wrapper->set_bottom(0);
    modal_whole_page_wrapper->set_left(0);
    modal_whole_page_wrapper->set_align_items(AlignItems::Center);
    modal_whole_page_wrapper->set_justify_content(JustifyContent::Center);

    Element* modal = context.create_element<Element>(modal_whole_page_wrapper);
    modal_surface = modal;
    modal->set_display(Display::Flex);
    modal->set_position(Position::Relative);
    modal->set_flex(1.0f, 1.0f);
    modal->set_flex_basis(100, Unit::Percent);
    modal->set_flex_direction(FlexDirection::Column);
    modal->set_width(100, Unit::Percent);
    modal->set_gap(localstyles::gap::vertical);
    modal->set_max_width(1120, Unit::Dp);
    modal->set_height_auto();
    modal->set_margin_auto();
    modal->apply_style(assignment_theme.content);

    fake_focus_button = context.create_element<Element>(modal, 0, "button", false);
    fake_focus_button->set_position(Position::Absolute);
    fake_focus_button->set_width(0, Unit::Dp);
    fake_focus_button->set_height(0, Unit::Dp);
    fake_focus_button->set_opacity(0);
    fake_focus_button->enable_focus();

    auto header = context.create_element<Element>(modal, 0, "div", false);
    header->set_display(Display::Block);
    header->set_width(100, Unit::Percent);
    header->set_height_auto();
    header->set_padding_top(localstyles::padding::header_vertical);
    header->set_padding_left(localstyles::padding::horizontal);
    header->set_padding_right(localstyles::padding::horizontal);

    auto heading = context.create_element<Label>(header, "Assign Controllers", theme::Typography::Header2);
    heading->apply_style(assignment_theme.heading);

    description_label = context.create_element<Label>(header, "", LabelStyle::Small);
    description_label->set_margin_top(28.0f);
    description_label->set_font_size(30.0f);
    description_label->set_line_height(40.0f);
    description_label->set_max_width(1120.0f);
    description_label->set_white_space(WhiteSpace::Normal);
    description_label->apply_style(assignment_theme.description);

    player_elements_wrapper = context.create_element<Element>(modal, 0, "div", false);
    player_elements_wrapper->set_width(100, Unit::Percent);
    player_elements_wrapper->set_padding_left(localstyles::padding::horizontal);
    player_elements_wrapper->set_padding_right(localstyles::padding::horizontal);
    player_elements_wrapper->set_padding_top(0);
    player_elements_wrapper->set_padding_bottom(0);
    player_elements_wrapper->set_margin_top(36.0f);
    player_elements_wrapper->set_margin_bottom(36.0f);

    Element* footer = context.create_element<Element>(modal, 0, "div", false);
    footer->set_display(Display::Flex);
    footer->set_position(Position::Relative);
    footer->set_flex_direction(FlexDirection::Row);
    footer->set_as_navigation_container(NavigationType::Horizontal);
    footer->set_align_items(AlignItems::Center);
    footer->set_justify_content(JustifyContent::FlexEnd);
    footer->set_width(100.0f, Unit::Percent);
    footer->set_height_auto();

    footer->set_border_top_width(3.0f);
    footer->set_border_top_color(Color{ 255, 255, 255, 128 });
    footer->set_padding_top(28.0f);
    footer->set_padding_bottom(localstyles::padding::footer_vertical);
    footer->set_padding_left(localstyles::padding::horizontal);
    footer->set_padding_right(localstyles::padding::horizontal);

    auto right = context.create_element<Container>(footer, FlexDirection::Row, JustifyContent::FlexEnd, 0);
    right->set_justify_content(JustifyContent::FlexEnd);
    retry_button = context.create_element<Button>(right, "Retry", ButtonStyle::Warning);
    retry_button->set_debug_id("RetryPlayerAssignmentButton");
    retry_button->set_enabled(false);
    retry_button->add_pressed_callback([this]() {
        this->set_fake_focus_enabled(true);
        this->fake_focus_button->focus();
        recompinput::playerassignment::start();
        this->init_pending_state();
    });

    confirm_button = context.create_element<Button>(right, "Confirm", ButtonStyle::Primary);
    confirm_button->set_debug_id("ConfirmPlayerAssignmentButton");
    confirm_button->add_pressed_callback([]() {
        recompinput::playerassignment::apply_player_assignment();
        AssignPlayersModal::close();
    });
    set_button_side_styles(right);

    modal_whole_page_wrapper->apply_style(assignment_theme.wrapper);
    header->apply_style(assignment_theme.header);
    assignment_theme.title_caption.apply(*heading);
    assignment_theme.description_caption.apply(*description_label);
    footer->apply_style(assignment_theme.footer);
    right->apply_style(assignment_theme.actions);

    auto apply_button_theme = [&assignment_theme](Button* button) {
        button->apply_style(assignment_theme.button.normal);
        button->get_hover_style()->apply_style(assignment_theme.button.hover);
        button->get_focus_style()->apply_style(assignment_theme.button.focus);
        button->get_disabled_style()->apply_style(assignment_theme.button.disabled);
        button->apply_styles();
    };
    apply_button_theme(retry_button);
    apply_button_theme(confirm_button);
    confirm_button->set_color(Color{ 0, 0, 0, 255 });
    confirm_button->set_background_color(Color{ 242, 242, 242, 255 });
    confirm_button->set_border_color(Color{ 255, 255, 255, 255 });
    confirm_button->get_hover_style()->set_color(Color{ 0, 0, 0, 255 });
    confirm_button->get_hover_style()->set_background_color(Color{ 255, 255, 255, 255 });
    confirm_button->get_hover_style()->set_border_color(Color{ 255, 255, 255, 255 });
    confirm_button->get_focus_style()->apply_style(*confirm_button->get_hover_style());
    confirm_button->apply_styles();
    theme::apply_assignment_action(*retry_button);
    theme::apply_assignment_action(*confirm_button);
}

AssignPlayersModal::~AssignPlayersModal() {
    assign_players_modal_instance = nullptr;
}

void AssignPlayersModal::set_fake_focus_enabled(bool enabled) {
    fake_focus_button->set_enabled(enabled);
    fake_focus_button->set_focusable(enabled);
}

void AssignPlayersModal::init_pending_state() {
    assignment_complete = recompinput::playerassignment::met_assignment_requirements();
    confirm_focus_pending = assignment_complete;
    retry_button->set_enabled(assignment_complete);
    confirm_button->set_enabled(assignment_complete);
}

void AssignPlayersModal::lock_focus(bool lock) {
    if (lock) {
        // Force focus on fake button until min player count is hit.
        if (!fake_focus_button->is_enabled()) {
            set_fake_focus_enabled(true);
        }
        fake_focus_button->focus();
    } else {
        Element* fake_focus_as_element = static_cast<Element*>(fake_focus_button);
        // Remove fake focus button if focus is elsewhere.
        if (fake_focus_button->is_enabled() && fake_focus_as_element != get_current_context().get_focused_element()) {
            set_fake_focus_enabled(false);
        }
    }
}

void AssignPlayersModal::process_event(const Event& e) {
    if (!is_open) {
        return;
    }
    if (e.type == EventType::Update) {
        if (is_closing) {
            if (std::chrono::steady_clock::now() - fade_out_started >=
                std::chrono::duration<float>(assignment_fade_duration)) {
                if (is_fading_to_game) {
                    finish_close();
                    return;
                }

                is_fading_to_game = true;
                fade_out_started = std::chrono::steady_clock::now();
                animate_property(
                    Rml::PropertyId::Opacity, Rml::Property(0.0f, Rml::Unit::NUMBER), assignment_fade_duration,
                    Rml::Tween{ Rml::Tween::Quadratic, Rml::Tween::In });
            }
            queue_update();
            return;
        }

        if (player_elements.empty() ||
            player_elements.size() != recompinput::players::get_assignment_max_number_of_players()) {
            create_player_elements();
        }

        for (size_t i = 0; i < recompinput::players::get_assignment_max_number_of_players(); i++) {
            player_elements[i]->update_assignment_player_card();
        }

        if (confirm_focus_pending && confirm_button->focus()) {
            confirm_focus_pending = false;
            set_fake_focus_enabled(false);
        }

        if (recompinput::playerassignment::is_active()) {
            bool met_assignment_reqs = recompinput::playerassignment::met_assignment_requirements();
            confirm_button->set_enabled(met_assignment_reqs);
            if (!met_assignment_reqs) {
                confirm_focus_pending = false;
                lock_focus(true);
            } else if (!assignment_complete) {
                confirm_focus_pending = true;
            }
            assignment_complete = met_assignment_reqs;
            retry_button->set_enabled(met_assignment_reqs);
        } else {
            lock_focus(false);
        }

        queue_update();
    }
}

void AssignPlayersModal::create_player_elements() {
    player_elements_wrapper->clear_children();
    player_elements.clear();
    recompui::ContextId context = get_current_context();

    Element* row_wrapper = nullptr;

    int max_players = static_cast<int>(recompinput::players::get_assignment_max_number_of_players());

    bool should_scroll = max_players > 12;
    if (should_scroll) {
        player_elements_wrapper->set_overflow_y(Overflow::Auto);
        player_elements_wrapper->set_max_height(PlayerCard::assign_player_card_size * 3.5f +
                                                localstyles::gap::vertical * 2 + localstyles::gap::vertical * 2);
        player_elements_wrapper->set_padding_top(localstyles::gap::vertical);
        player_elements_wrapper->set_padding_bottom(localstyles::gap::vertical);
        player_elements_wrapper->set_border_top_width(theme::border::width);
        player_elements_wrapper->set_border_bottom_width(theme::border::width);
        player_elements_wrapper->set_border_color(theme::color::Border);
    } else {
        player_elements_wrapper->set_max_height(1080); // Arbitrary large number to disable max height.
        player_elements_wrapper->set_overflow_y(Overflow::Visible);
        player_elements_wrapper->set_padding_top(0);
        player_elements_wrapper->set_padding_bottom(0);
        player_elements_wrapper->set_border_top_width(0);
        player_elements_wrapper->set_border_bottom_width(0);
        player_elements_wrapper->set_border_color(theme::color::Transparent);
    }

    player_elements_wrapper->apply_style(theme::get_frontend_theme().in_game_player_assignment.players);

    for (int i = 0; i < max_players; i++) {
        if (i % 4 == 0) {
            row_wrapper = context.create_element<Element>(player_elements_wrapper, 0, "div", false);
            row_wrapper->set_display(Display::Flex);
            row_wrapper->set_flex_direction(FlexDirection::Row);
            row_wrapper->set_justify_content(JustifyContent::Center);
            row_wrapper->set_align_items(AlignItems::Center);
            row_wrapper->set_width(100.0f, Unit::Percent);
            row_wrapper->set_gap(localstyles::gap::horizontal);
            row_wrapper->set_as_navigation_container(NavigationType::Horizontal);
            row_wrapper->set_debug_id("PlayerCardRowWrapper" + std::to_string(i / 4));
        }

        PlayerCard* player_element =
            context.create_element<PlayerCard>(row_wrapper, i, true, PlayerCardVisualStyle::InGameAssignment);
        if (should_scroll) {
            // Padding ensures that when focused via controller nav the card is fully visible.
            // Negative margin collapses the extra space.
            player_element->set_margin_top(-localstyles::gap::vertical);
            player_element->set_padding_top(localstyles::gap::vertical);
            player_element->set_padding_bottom(localstyles::gap::vertical);
        } else if (i + 4 < max_players) {
            player_element->set_padding_bottom(localstyles::gap::vertical);
        }
        player_elements.push_back(player_element);
    }

    if (max_players > 4 && max_players % 4 != 0) {
        // Add empty cards to keep grid alignment.
        int num_fakes = 4 - (max_players % 4);
        for (int i = 0; i < num_fakes; i++) {
            auto fake = context.create_element<Element>(row_wrapper);
            fake->set_width(PlayerCard::assign_player_card_size);
        }
    }
}

void AssignPlayersModal::open() {
    if (assign_players_modal_context == ContextId::null()) return;

    ContextId prev_context = try_close_current_context();
    if (assign_players_modal_instance == nullptr) {
        // Defer construction until the ROM fonts and shared theme frames are
        // registered. This dialog can be initialized before a ROM is selected.
        assign_players_modal_context.open();
        assign_players_modal_context.create_element<AssignPlayersModal>(assign_players_modal_context.get_root_element());
        assign_players_modal_context.close();
    }
    if (!recompui::is_context_shown(assign_players_modal_context)) {
        recompui::show_context(assign_players_modal_context, "");
    }

    assign_players_modal_context.open();
    assign_players_modal_instance->description_label->set_text(
        "Press a key or controller button for each player, in order.");
    assign_players_modal_instance->is_open = true;
    assign_players_modal_instance->is_closing = false;
    assign_players_modal_instance->is_fading_to_game = false;
    assign_players_modal_instance->set_pointer_events(PointerEvents::Auto);
    assign_players_modal_instance->set_display(Display::Block);
    assign_players_modal_instance->set_opacity(1.0f);
    assign_players_modal_instance->modal_surface->set_opacity(0.0f);
    assign_players_modal_instance->modal_surface->animate_property(
        Rml::PropertyId::Opacity, Rml::Property(1.0f, Rml::Unit::NUMBER), assignment_fade_duration,
        Rml::Tween{ Rml::Tween::Quadratic, Rml::Tween::Out });
    assign_players_modal_instance->create_player_elements();
    assign_players_modal_instance->init_pending_state();
    assign_players_modal_instance->queue_update();
    assign_players_modal_context.close();

    if (prev_context != ContextId::null()) {
        prev_context.open();
    }
}

void AssignPlayersModal::finish_close() {
    set_display(Display::None);
    if (recompui::is_context_shown(assign_players_modal_context)) {
        recompui::hide_context(assign_players_modal_context);
    }
    is_open = false;
    is_closing = false;
    is_fading_to_game = false;
    set_opacity(1.0f);
}

void AssignPlayersModal::close(bool animate) {
    if (assign_players_modal_instance == nullptr) {
        return;
    }

    if (!assign_players_modal_instance->is_open) {
        return;
    }

    if (!animate || !recompui::is_context_shown(assign_players_modal_context)) {
        assign_players_modal_instance->finish_close();
        return;
    }

    assign_players_modal_instance->is_closing = true;
    assign_players_modal_instance->fade_out_started = std::chrono::steady_clock::now();
    assign_players_modal_instance->set_pointer_events(PointerEvents::None);
    assign_players_modal_instance->modal_surface->animate_property(
        Rml::PropertyId::Opacity, Rml::Property(0.0f, Rml::Unit::NUMBER), assignment_fade_duration,
        Rml::Tween{ Rml::Tween::Quadratic, Rml::Tween::In });
    // The open modal already schedules its next update. Game-driven cancellation
    // can call close without a UI context, so do not enqueue redundant work here.
}

bool AssignPlayersModal::is_open_now() {
    return assign_players_modal_instance != nullptr && assign_players_modal_instance->is_open;
}

void AssignPlayersModal::init() {
    assign_players_modal_context = recompui::create_context();
    // Construct on first open, after ROM-backed styling becomes available.
}

} // namespace recompui

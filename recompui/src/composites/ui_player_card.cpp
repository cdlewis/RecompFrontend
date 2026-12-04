#include "ui_player_card.h"
#include "recompinput/recompinput.h"
#include "recompinput/profiles.h"
#include "elements/ui_label.h"
#include "elements/ui_frontend_theme.h"
#include "ultramodern/ultramodern.hpp"

#include <algorithm>
#include <cmath>

namespace recompui {

PlayerCard::PlayerCard(ResourceId rid, Element* parent, int player_index, bool is_assignment_card,
                       PlayerCardVisualStyle visual_style)
    : Element(rid, parent, Events(EventType::Focus), "div", false), player_index(player_index),
      is_assignment_card(is_assignment_card), visual_style(visual_style) {
    const bool use_large_assignment_card =
        is_assignment_card && visual_style == PlayerCardVisualStyle::InGameAssignment;
    const float size = use_large_assignment_card ? in_game_assignment_card_size
        : (is_assignment_card ? assign_player_card_size : static_player_card_size);
    const float icon_size = use_large_assignment_card ? in_game_assignment_card_icon_size
        : (is_assignment_card ? assign_player_card_icon_size : static_player_card_icon_size);
    const auto& appearance = theme::get_frontend_theme().player_card;
    recompui::ContextId context = get_current_context();

    set_display(Display::Flex);
    set_flex_direction(FlexDirection::Column);
    set_align_items(AlignItems::FlexStart);
    set_justify_content(JustifyContent::FlexStart);
    set_width(size);
    set_height_auto();
    set_gap(8.0f);

    if (!is_assignment_card) {
        set_as_navigation_container(NavigationType::GridCol);
        set_padding_top(64);
        set_padding_bottom(64);
    }
    apply_style(appearance.container);
    auto* player_label = context.create_element<Label>(this, "Player " + std::to_string(player_index + 1), LabelStyle::Small);
    if (is_assignment_card) player_label->set_display(Display::None);
    appearance.title[static_cast<unsigned>(player_index) % appearance.title.size()].apply(*player_label);

    card = context.create_element<Element>(this, 0, "div", false);
    card->set_display(Display::Flex);
    card->set_position(Position::Relative);
    card->set_flex_direction(FlexDirection::Column);
    card->set_align_items(AlignItems::Center);
    card->set_justify_content(JustifyContent::Center);
    card->set_width(size);
    card->set_height(size);
    card->set_border_color(theme::color::BorderSoft);
    card->set_border_width(theme::border::width, Unit::Dp);
    card->set_border_radius(theme::border::radius_sm, Unit::Dp);
    card->set_background_color(theme::color::Transparent);

    if (is_assignment_card) {
        assignment_player_label = context.create_element<Label>(card, "P" + std::to_string(player_index + 1), LabelStyle::Annotation);
        assignment_player_label->set_position(Position::Absolute);
        assignment_player_label->set_top(8);
        assignment_player_label->set_left(8);
        assignment_player_label->set_color(theme::color::TextDim);
        if (visual_style == PlayerCardVisualStyle::InGameAssignment) {
            const auto& assignment = theme::get_frontend_theme().in_game_player_assignment;
            card->set_border_color(assignment.card_border);
            assignment_player_label->set_color(assignment.card_label);
            assignment_player_label->set_font_size(30);
        }
        assignment_player_label->apply_style(appearance.assignment_badge);
    }
    card->apply_style(appearance.card);
    if (is_assignment_card) card->apply_style(appearance.assignment_card);

    icon = context.create_element<Svg>(card, "icons/RecordBorder.svg");
    icon->set_width(icon_size, Unit::Dp);
    icon->set_height(icon_size, Unit::Dp);
    icon->set_color(theme::color::TextDim);
    icon->set_display(Display::None);
    icon->apply_style(appearance.icon);
    if (theme::get_frontend_theme().assignment_indicator) {
        press_prompt = context.create_element<Element>(card);
        press_prompt->set_display(Display::None);
        press_prompt->set_pointer_events(PointerEvents::None);
    }

    if (!is_assignment_card) {
        update_player_card_icon();

        auto profile_label = context.create_element<Label>(this, "Profile", LabelStyle::Small);
        profile_label->set_margin_top(8.0f);
        profile_label->apply_style(appearance.profile_label);

        recompinput::InputDevice assigned_device =
            recompinput::profiles::get_assigned_input_device_for_player(player_index);
        bool has_controller = assigned_device == recompinput::InputDevice::Controller;
        recompinput::InputDevice device =
            has_controller ? recompinput::InputDevice::Controller : recompinput::InputDevice::Keyboard;
        const std::vector<int> profile_indices = recompinput::profiles::get_indices_for_custom_profiles(device);
        int cur_profile = recompinput::profiles::get_input_profile_for_player(player_index, device);

        std::vector<SelectOption> options;

        auto add_profile_option = [&options](int profile_index) {
            if (profile_index < 0) {
                return;
            }
            std::string value = std::to_string(profile_index);
            if (std::none_of(options.begin(), options.end(),
                             [&value](const SelectOption& option) { return option.value == value; })) {
                auto name = recompinput::profiles::get_input_profile_name(profile_index);
                if (!recompinput::profiles::is_input_profile_custom(profile_index)) {
                    // Abbreviate the displayed built-in name; preserve stored names and keys.
                    for (int player = 0; player < 4; ++player) {
                        if (recompinput::profiles::get_input_profile_key(profile_index) == recompinput::profiles::get_mp_keyboard_profile_key(player)) {
                            name = "Keyboard (P" + std::to_string(player + 1) + ")";
                            break;
                        }
                    }
                }
                options.emplace_back(name, value);
            }
        };

        if (has_controller && recompinput::players::get_player_is_assigned(player_index)) {
            const auto& player = recompinput::players::get_player(player_index);
            add_profile_option(
                recompinput::profiles::get_controller_profile_index_from_sdl_controller(player.controller));
        }

        int current_or_default_profile_index =
            assigned_device != recompinput::InputDevice::COUNT
                ? cur_profile
                : recompinput::profiles::get_or_create_mp_keyboard_profile_index(player_index);
        add_profile_option(current_or_default_profile_index);

        if (has_controller) {
            add_profile_option(recompinput::profiles::get_sp_controller_profile_index());
        } else {
            add_profile_option(recompinput::profiles::get_sp_keyboard_profile_index());
        }

        for (int profile_index : profile_indices) {
            add_profile_option(profile_index);
        }

        profile_select = context.create_element<Select>(this, options, std::to_string(cur_profile));

        profile_select->add_change_callback([this](SelectOption& option, int option_index) {
            this->on_select_player_profile(std::stoi(option.value));
        });
        profile_select->set_width(100.0f, Unit::Percent);

        bool player_is_assigned = assigned_device != recompinput::InputDevice::COUNT;
        profile_select->set_enabled(player_is_assigned);

        edit_profile_button =
            context.create_element<Button>(this, "Edit Profile", ButtonStyle::Secondary, ButtonSize::Medium);
        edit_profile_button->add_pressed_callback([this]() { this->on_edit_profile(); });
        edit_profile_button->set_width(100.0f, Unit::Percent);
        edit_profile_button->set_enabled(player_is_assigned);
    }
}

PlayerCard::~PlayerCard() {
}

void PlayerCard::process_event(const Event& e) {
    switch (e.type) {
        case EventType::Focus: {
            bool focus_active = std::get<EventFocus>(e.variant).active;
            if (!is_assignment_card) {
                if (focus_active) {
                    bool smooth_scroll = true;
                    if (force_instant_scroll) {
                        force_instant_scroll = false;
                        smooth_scroll = false;
                    }
                    scroll_into_view(smooth_scroll);
                }
            }
            break;
        }
        case EventType::Update:
            if (uses_assignment_state()) {
                update_assignment_player_card();
            }
            if (queue_focus_on_edit_profile_button) {
                queue_focus_on_edit_profile_button = false;
                if (edit_profile_button != nullptr) {
                    force_instant_scroll = true;
                    edit_profile_button->focus();
                }
            }
            break;
        default:
            break;
    }
}

void PlayerCard::on_select_player_profile(int profile_index) {
    if (this->on_select_profile_callback) {
        this->on_select_profile_callback(this->player_index, profile_index);
    }
}

void PlayerCard::on_edit_profile() {
    if (this->on_edit_profile_callback) {
        this->on_edit_profile_callback(this->player_index);
    }
}

bool PlayerCard::uses_assignment_state() const {
    return is_assignment_card || show_assignment_state;
}

void PlayerCard::set_profile_controls_enabled(bool enabled) {
    if (profile_select != nullptr) {
        profile_select->set_enabled(enabled);
    }
    if (edit_profile_button != nullptr) {
        edit_profile_button->set_enabled(enabled);
    }
}

void PlayerCard::set_assignment_state_enabled(bool enabled) {
    show_assignment_state = enabled;
    set_profile_controls_enabled(!enabled && recompinput::profiles::get_assigned_input_device_for_player(
                                                 player_index) != recompinput::InputDevice::COUNT);
    update_assignment_player_card();
    queue_update();
}

void PlayerCard::update_player_card_icon() {
    if (!uses_assignment_state()) {
        switch (recompinput::profiles::get_assigned_input_device_for_player(player_index)) {
            case recompinput::InputDevice::Controller:
                cur_icon = PlayerCardIcon::Controller;
                break;
            case recompinput::InputDevice::Keyboard:
                cur_icon = PlayerCardIcon::Keyboard;
                break;
            default:
                cur_icon = PlayerCardIcon::None;
                break;
        }
    } else {
        bool use_temp_state = uses_assignment_state() && recompinput::playerassignment::is_active();
        if (recompinput::players::get_player_is_assigned(player_index, use_temp_state)) {
            if (recompinput::players::get_player_input_device(player_index, use_temp_state) ==
                recompinput::InputDevice::Controller) {
                cur_icon = PlayerCardIcon::Controller;
            } else {
                cur_icon = PlayerCardIcon::Keyboard;
            }
        } else {
            if (uses_assignment_state()) {
                cur_icon = recompinput::playerassignment::is_player_currently_assigning(player_index)
                               ? PlayerCardIcon::Recording
                               : PlayerCardIcon::Waiting;
            } else {
                cur_icon = PlayerCardIcon::None;
            }
        }
    }

    if (press_prompt) {
        const bool waiting = cur_icon == PlayerCardIcon::Waiting || cur_icon == PlayerCardIcon::Recording;
        press_prompt->set_display(waiting ? Display::Block : Display::None);
    }
    switch (cur_icon) {
        case PlayerCardIcon::None:
            icon->set_display(Display::None);
            break;
        case PlayerCardIcon::Keyboard:
            icon->set_display(Display::Block);
            icon->set_src(theme::get_frontend_theme().keyboard_icon);
            break;
        case PlayerCardIcon::Controller:
            icon->set_display(Display::Block);
            icon->set_src(theme::get_frontend_theme().controller_icon);
            break;
        case PlayerCardIcon::Waiting:
            icon->set_display(Display::Block);
            icon->set_src("icons/RecordBorder.svg");
            break;
        case PlayerCardIcon::Recording:
            icon->set_display(Display::Block);
            icon->set_src("icons/RecordSpinner.svg");
            break;
    }
}

void PlayerCard::create_add_multiplayer_pill() {
    if (multiplayer_pill != nullptr) {
        return;
    }

    ContextId cur_context = get_current_context();
    multiplayer_pill = cur_context.create_element<PillButton>(card, "", "icons/PlusKeyboard.svg", ButtonStyle::Tertiary,
                                                              PillButtonSize::Small);
    multiplayer_pill->add_pressed_callback(recompinput::playerassignment::add_keyboard_player);
    multiplayer_pill->set_position(Position::Absolute);
    multiplayer_pill->set_right(4);
    multiplayer_pill->set_bottom(4);
    multiplayer_pill->set_debug_id("AddMultiplayerPill");
}

void PlayerCard::update_assignment_player_card() {
    static const float scale_anim_duration = 0.25f;

    update_player_card_icon();

    if (press_prompt && (cur_icon == PlayerCardIcon::Recording || cur_icon == PlayerCardIcon::Waiting)) {
        icon->set_display(Display::None);
        const auto& animation = *theme::get_frontend_theme().assignment_indicator;
        const double seconds = std::chrono::duration<double>(ultramodern::time_since_start()).count();
        const size_t frame = cur_icon == PlayerCardIcon::Recording
            ? size_t(seconds / animation.frame_seconds) % animation.decorators.size() : 0;
        const auto& size = animation.size;
        const int scale = std::max(1, int(std::lround(size.target_width * get_dp_to_pixel_ratio() / size.width)));
        press_prompt->set_width(size.width * scale, Unit::Px);
        press_prompt->set_height(size.height * scale, Unit::Px);
        press_prompt->set_decorator(animation.decorators[frame]);
    }

    if (cur_icon == PlayerCardIcon::Recording && !press_prompt) {
        auto millis_since_start =
            std::chrono::duration_cast<std::chrono::milliseconds>(ultramodern::time_since_start()).count();
        icon->set_rotation(millis_since_start * 0.001f * 360.0f / 2.0f);
    } else {
        icon->set_rotation(0.0f);
    }

    bool player_is_currently_assigning = recompinput::playerassignment::is_player_currently_assigning(player_index);

    if (player_is_currently_assigning) {
        if (recompinput::playerassignment::was_keyboard_assigned()) {
            create_add_multiplayer_pill();
        }
        if (!was_player_assigning) {
            scroll_into_view(true);
        }
    } else if (multiplayer_pill != nullptr) {
        card->remove_child(multiplayer_pill);
        multiplayer_pill = nullptr;
    }

    was_player_assigning = player_is_currently_assigning;

    bool use_temp_state = uses_assignment_state() && recompinput::playerassignment::is_active();
    bool player_is_assigned = uses_assignment_state()
                                  ? recompinput::players::get_player_is_assigned(player_index, use_temp_state)
                                  : recompinput::profiles::get_assigned_input_device_for_player(player_index) !=
                                        recompinput::InputDevice::COUNT;
    if (!player_is_assigned) {
        if (player_is_currently_assigning) {
            icon->set_scale_2D(1.1f, 1.1f);
            if (visual_style == PlayerCardVisualStyle::InGameAssignment) {
                const auto& assignment_theme = theme::get_frontend_theme().in_game_player_assignment;
                Color active_background = assignment_theme.card_active;
                active_background.a /= 5;
                card->set_background_color(active_background);
                icon->set_color(assignment_theme.card_active);
            } else {
                card->set_background_color(theme::color::PrimaryL, 255 / 5);
                icon->set_color(theme::color::PrimaryL);
            }
        } else {
            icon->set_scale_2D(1.0f, 1.0f);
            card->set_background_color(theme::color::Transparent);
            if (visual_style == PlayerCardVisualStyle::InGameAssignment) {
                icon->set_color(theme::get_frontend_theme().in_game_player_assignment.card_waiting);
            } else {
                icon->set_color(theme::color::TextDim);
            }
        }
        return;
    }

    if (visual_style == PlayerCardVisualStyle::InGameAssignment) {
        card->set_background_color(theme::get_frontend_theme().in_game_player_assignment.card_assigned_background);
    } else {
        card->set_background_color(theme::color::PrimaryA20);
    }

    std::chrono::steady_clock::duration time_since_last_button_press = std::chrono::steady_clock::duration::zero();
    if (uses_assignment_state()) {
        time_since_last_button_press =
            recompinput::playerassignment::get_player_time_since_last_button_press(player_index);
    }
    auto millis =
        static_cast<float>(std::chrono::duration_cast<std::chrono::milliseconds>(time_since_last_button_press).count());
    float seconds = millis / 1000.0f;

    if (seconds > 0 && seconds < scale_anim_duration) {
        float t = 1.0f - (seconds / scale_anim_duration);
        float scale = 1.0f + t * 0.15f;
        icon->set_scale_2D(scale, scale);
        if (visual_style == PlayerCardVisualStyle::InGameAssignment) {
            Color assigned = theme::get_frontend_theme().in_game_player_assignment.card_assigned;
            assigned.a = 200 + static_cast<int>(t * 55.0f);
            icon->set_color(assigned);
        } else {
            icon->set_color(theme::color::Text, 200 + static_cast<int>(t * 55.0f));
        }
    } else {
        icon->set_scale_2D(1.0f, 1.0f);
        if (visual_style == PlayerCardVisualStyle::InGameAssignment) {
            Color assigned = theme::get_frontend_theme().in_game_player_assignment.card_assigned;
            assigned.a = 200;
            icon->set_color(assigned);
        } else {
            icon->set_color(theme::color::Text, 200);
        }
    }
}

} // namespace recompui

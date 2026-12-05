#pragma once

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "ui_style.h"

namespace recompui { class Element; class Button; }

namespace recompui::theme {

void apply_assignment_action(Button& button);

struct InteractiveStyle {
    Style normal;
    Style hover;
    Style focus;
    Style disabled;
};

// Independently configurable widget presentation. No preset or asset naming
// convention is implied by these styles.
struct ControlStates {
    Style* hover = nullptr;
    Style* focus = nullptr;
    Style* selected = nullptr;
    Style* disabled = nullptr;
    Style* hover_disabled = nullptr;
};
// Repeating colour-only pulse. Non-colour properties in `from` supply the
// active presentation; only matching colour properties are interpolated.
struct InteractionAnimation {
    Style from, to;
    float period_seconds = 0.7f;
    bool include_selected = false;
};
struct CaptionAppearance {
    Style style;
    bool snap_font_size = false;
    std::optional<float> ink_center_bias;
    std::string blend_base_family, blend_highlight_family;
    void apply(Element& caption, Element* interaction_source = nullptr) const;
};
struct ControlAppearance {
    Style normal, hover, focus, selected, disabled, hover_disabled;
    CaptionAppearance caption;
    Style icon, focus_border;
    std::optional<InteractionAnimation> interaction;
    std::optional<InteractionAnimation> icon_interaction;
    void apply(Element& control, ControlStates states = {}, Element* label = nullptr,
               Element* icon_element = nullptr, Element* focus_element = nullptr, Element* interaction_source = nullptr) const;
};
struct ButtonAppearance {
    std::array<ControlAppearance, 3> sizes;
    std::array<ControlAppearance, 3> basic_sizes;
};

struct TabTheme {
    Style normal;
    Style hover;
    Style selected;
    Style pulsing;
    Style indicator;
    Color indicator_color = get_theme_color(color::BorderSolid);
};

enum class TogglePreset {
    Default,
    Filled,
};

enum class SettingsLayout { TopTabs, Sidebar };
enum class ModAuthorsPlacement { Description, Header };
struct SidebarAppearance {
    Style frame, header, body, tabs, navigation, actions, overlay;
    float navigation_top_inset = 0;
};

// Configure typography separately for each caption role.
struct OptionsAppearance {
    enum class Descriptions { SidePane, Inline, Hidden };
    Descriptions descriptions = Descriptions::SidePane;
    TogglePreset toggle = TogglePreset::Default;
    Style row, choice_label, string_label, enum_wrapper, radio, slider, scroll, content, help_pane;
    CaptionAppearance label, enum_details, help;
};
const OptionsAppearance& get_options_appearance(std::string_view config_id);
struct PlayerCardAppearance {
    Style container, card, icon, profile_label, assignment_card, assignment_badge;
    std::array<CaptionAppearance, 4> title;
};
struct ImageSizing {
    float width = 1, height = 1, target_width = 1;
};
struct SliderAppearance {
    ControlAppearance control;
    Style wrapper, track, fill, handle;
    InteractionAnimation track_animation, fill_animation;
    ImageSizing handle_size;
    float caption_ink_offset = 0, percent_caption_width = 0;
    std::string caption_font;
    float caption_size = 0;
};
struct ChoiceAppearance {
    ControlAppearance control;
    bool wrap = false;
};
struct SelectAppearance {
    ControlAppearance control, option;
    Style wrapper, value, list;
    std::string indicator_source = "icons/Caret.svg";
    float minimum_line_height = 0;
};
struct ToggleAppearance {
    ControlAppearance unchecked, checked;
    Style floater, inner_border;
};
struct SpriteAnimation {
    std::vector<std::string> decorators;
    float frame_seconds = 1;
    ImageSizing size;
    bool valid() const;
};

struct PromptAppearance {
    Style overlay, panel, controls;
    CaptionAppearance header, message;
    ControlAppearance button;
};

struct FrontendTheme {
    SettingsLayout settings_layout = SettingsLayout::TopTabs;
    OptionsAppearance options;
    std::unordered_map<std::string, OptionsAppearance> option_pages;
    PlayerCardAppearance player_card;
    std::optional<ButtonAppearance> button;
    std::optional<SliderAppearance> slider;
    std::optional<ChoiceAppearance> choice;
    std::optional<ControlAppearance> tab, icon_button, pill_button, binding_button, text_input;
    std::optional<SelectAppearance> select;
    std::optional<ToggleAppearance> toggle;
    std::optional<SpriteAnimation> assignment_indicator;
    std::string keyboard_icon = "icons/Keyboard.svg", controller_icon = "icons/Cont.svg";
    std::optional<ControlAppearance> assignment_action;

    std::array<Color, static_cast<std::size_t>(color::size)> colors{};
    float border_radius_sm = border::radius_sm;
    float border_radius_md = border::radius_md;
    float border_radius_lg = border::radius_lg;
    float border_width = border::width;
    std::optional<ButtonStylePalette> primary_button;
    std::optional<ButtonStylePalette> secondary_button;
    struct {
        // Runs once with the modal context open, before its content is created.
        std::function<void(Element& overlay)> build_background;
        Style overlay;
        std::optional<ControlAppearance> window;
        Style action_strip, action_wrapper;
        CaptionAppearance action_caption, binding_caption, keyboard_caption, controller_caption;
        bool clickable_close = false, close_first = false;
        std::optional<SidebarAppearance> sidebar;
        Style frame;
        Style header;
        Style body;
        std::optional<TabTheme> tabs;
    } modal;
    struct {
        std::optional<PromptAppearance> presentation;
        Style overlay;
        Style content;
        Style controls;
        InteractiveStyle button;
        std::optional<InteractiveStyle> secondary_button;
    } prompt;
    struct {
        Style input_row, input_row_active, players, grid, actions, mappings, mapping_help;
        CaptionAppearance input_label, editing_label, description, mapping_description;
        ControlAppearance reassign_button;
        InteractiveStyle binding_button;
        TogglePreset input_device_toggle = TogglePreset::Default;
    } controls;
    struct {
        Style page;
        Style content;
        Style heading;
        Style description;
        CaptionAppearance title_caption, description_caption;
        Style wrapper, header, players, footer, actions;
        Color card_border = get_theme_color(color::BorderSoft);
        Color card_label = get_theme_color(color::TextDim);
        Color card_waiting = get_theme_color(color::TextDim);
        Color card_active = get_theme_color(color::PrimaryL);
        Color card_assigned = get_theme_color(color::Text);
        Color card_assigned_background = get_theme_color(color::PrimaryA20);
        InteractiveStyle button;
    } in_game_player_assignment;
    struct {
        ModAuthorsPlacement authors_placement = ModAuthorsPlacement::Description;
        std::optional<ControlAppearance> entry;
        Style entry_thumbnail, entry_body;
        CaptionAppearance entry_description;
        Style details, list, header, header_details, thumbnail;
        CaptionAppearance title, version, authors, description, enable_caption;
        TogglePreset enable_toggle = TogglePreset::Default;
    } mods;
};

FrontendTheme make_default_frontend_theme();
void set_frontend_theme(const FrontendTheme& frontend_theme);
const FrontendTheme& get_frontend_theme();

} // namespace recompui::theme

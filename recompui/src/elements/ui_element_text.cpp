#include "ui_element_presentation.h"
#include "recompui.h"
#include "recompui/fonts.h"
#include <RmlUi/Core/ElementText.h>
#include <RmlUi/Core/FontEngineInterface.h>
#include <RmlUi/Core/StringUtilities.h>
#include <cmath>

namespace recompui {
void Element::center_text_ink(float frame_bias_dp) {
    if (!shim && (!text_center_bias_dp || *text_center_bias_dp != frame_bias_dp)) queue_presentation_update();
    text_center_bias_dp = frame_bias_dp;
    Rml::String text;
    if (base->GetNumChildren()) {
        if (auto* node = rmlui_dynamic_cast<Rml::ElementText*>(base->GetChild(0))) text = node->GetText();
    }
    text = Rml::StringUtilities::DecodeRml(text);
    const auto* transform = base->GetProperty(Rml::PropertyId::TextTransform);
    if (transform && transform->Get<Rml::Style::TextTransform>() == Rml::Style::TextTransform::Uppercase)
        text = Rml::StringUtilities::ToUpper(text);
    float x = 0, y = 0;
    // New controls have not had RmlUi's first style/layout pass yet. Use the
    // requested face and snapped size instead of the previous frame's metrics.
    const Rml::Property* family = nullptr;
    const Rml::Property* size = nullptr;
    for (auto* e = this; e; e = e->parent) {
        if (!family && e->requested_font_family) family = &*e->requested_font_family;
        if (!size && e->requested_font_size) size = &*e->requested_font_size;
    }
    if (!family || !size) return;
    const auto name = family->Get<Rml::String>();
    const float pixels = size->Get<float>() * (size->unit == Rml::Unit::DP ? get_dp_to_pixel_ratio() : 1.0f);
    if (!font_text_center_offset(name, snap_font_size(name, pixels), text, x, y)) return;
    const float bias = frame_bias_dp * get_dp_to_pixel_ratio();
    set_position(Position::Relative);
    // Geometry::Render snaps the final absolute position. Rounding this
    // relative correction as well introduces a second rounding error.
    set_left(x + bias, Unit::Px);
    set_top(y + bias, Unit::Px);
}

// Standard colour fonts retain their RGB, so focus is a second ordinary text
// layer. It has no resource, event listeners or navigation target of its own.
void Element::set_font_size_snapping(bool enabled) {
    if (snap_text_size == enabled) return;
    snap_text_size = enabled;
    text_rendering_dirty = true;
    update_text_rendering(true);
    queue_presentation_update();
}

void Element::set_text_crossfade(std::string base_family, std::string highlight_family, Element* source) {
    text_rendering_dirty = true;
    blend_base_family = std::move(base_family);
    blend_highlight_family = std::move(highlight_family);
    if (text_interaction_source && text_interaction_source != this &&
        (!interaction_flash || interaction_flash->source != text_interaction_source))
        text_interaction_source->interaction_dependents.erase(this);
    text_interaction_source = source;
    watch_interaction(source);
    queue_presentation_update();
}

void Element::update_text_rendering(bool layout_only) {
    if (!snap_text_size && blend_base_family.empty() && !text_rendering_dirty) return;
    const Rml::Property* family_property = nullptr;
    const Rml::Property* size_property = nullptr;
    InteractionFlash* flash = text_interaction_source ? text_interaction_source->interaction_flash.get() : nullptr;
    for (auto* e = this; e; e = e->parent) {
        if (!family_property && e->requested_font_family) family_property = &*e->requested_font_family;
        if (!size_property && e->requested_font_size) size_property = &*e->requested_font_size;
    }
    if (!family_property || !size_property) return;
    std::string family = family_property->Get<Rml::String>();
    float requested = size_property->Get<float>();
    if (size_property->unit == Rml::Unit::DP) requested *= get_dp_to_pixel_ratio();
    const int pixels = snap_text_size ? snap_font_size(family, requested) : int(std::lround(requested));
    if (!pixels) return;
    auto set = [](Rml::Element* e, Rml::PropertyId id, const Rml::Property& property) {
        const auto* current = e->GetLocalProperty(id);
        if (!current || *current != property) e->SetProperty(id, property);
    };
    set(base, Rml::PropertyId::FontSize, Rml::Property(float(pixels), Rml::Unit::PX));
    if (layout_only) return; // Style setters must not add/remove DOM during events.
    if (flash && flash->active && !blend_base_family.empty()) family = blend_base_family;
    set(base, Rml::PropertyId::FontFamily, Rml::Property(family, Rml::Unit::STRING));
    auto* target = text_rendering_target(base);
    if (!target) return;
    set(target, Rml::PropertyId::FontSize, Rml::Property(float(pixels), Rml::Unit::PX));
    set(target, Rml::PropertyId::FontFamily, Rml::Property(family, Rml::Unit::STRING));
    Rml::Element* layer = nullptr;
    if (target->GetNumChildren() && target->GetChild(target->GetNumChildren()-1)->GetTagName() == "text-highlight")
        layer = target->GetChild(target->GetNumChildren()-1);
    // Native Select copies option markup, but not its running animations.
    if (layer && layer->GetAttribute<Rml::String>("data-caption-owner", "") != get_id()) {
        target->RemoveChild(layer);
        layer = nullptr;
    }
    if (!flash || !flash->active || blend_highlight_family.empty()) {
        if (layer) target->RemoveChild(layer);
        text_rendering_dirty = false;
        return;
    }
    // Only plain text controls flash. Rich descriptions keep their own markup.
    if (target->GetNumChildren() != (layer ? 2 : 1)) return;
    auto* text = rmlui_dynamic_cast<Rml::ElementText*>(target->GetChild(0));
    if (!text) return;
    if (!layer) {
        auto element = target->GetOwnerDocument()->CreateElement("text-highlight");
        layer = target->AppendChild(std::move(element));
        layer->SetAttribute("data-caption-owner", get_id());
        layer->SetProperty("position", "absolute");
        layer->SetProperty("left", "0px");layer->SetProperty("top", "0px");
        layer->SetProperty("width", "100%");layer->SetProperty("pointer-events", "none");
        const Rml::Property transparent(0.f, Rml::Unit::NUMBER);
        layer->Animate("opacity", Rml::Property(1.f, Rml::Unit::NUMBER), flash->period_seconds / 2,
            Rml::Tween(Rml::Tween::Sine, Rml::Tween::InOut), -1, true, 0, &transparent);
        if (target->GetComputedValues().position() == Rml::Style::Position::Static)
            target->SetProperty("position", "relative");
    }
    const auto& yellow = blend_highlight_family;
    set(layer, Rml::PropertyId::FontFamily, Rml::Property(yellow, Rml::Unit::STRING));
    if (!layer->GetNumChildren()) {
        auto content = target->GetOwnerDocument()->CreateTextNode(text->GetText());
        layer->AppendChild(std::move(content));
    } else if (auto* content = rmlui_dynamic_cast<Rml::ElementText*>(layer->GetChild(0)); content && content->GetText() != text->GetText())
        content->SetText(text->GetText());
}

float Element::get_font_line_height() {
    auto handle = base->GetFontFaceHandle();
    if (!handle) return 0;
    const auto& metrics = Rml::GetFontEngineInterface()->GetFontMetrics(handle);
    return std::max(metrics.line_spacing, metrics.ascent + metrics.descent);
}


} // namespace recompui

#include "ui_element_presentation.h"
#include "recompui.h"
#include <algorithm>
#include <RmlUi/Core/StyleSheetSpecification.h>

namespace recompui {
// Styles may be changed from a launcher callback while another document is
// open. Presentation work belongs to the styled element's document, just like
// its deferred text updates; never enqueue its local resource ID in the caller.
void Element::queue_presentation_update() {
    if (shim || destroying) return;
    auto owner = get_context_from_document(base->GetOwnerDocument());
    if (owner == ContextId::null()) return;
    if (owner == get_current_context()) {
        queue_update();
        return;
    }
    auto previous = try_close_current_context();
    owner.open();
    queue_update();
    owner.close();
    if (previous != ContextId::null()) previous.open();
}

void Element::watch_interaction(Element* source) {
    if (!source || source == this) return;
    source->interaction_dependents.insert(this);
    for (auto id : {Rml::EventId::Mouseover, Rml::EventId::Mouseout, Rml::EventId::Focus, Rml::EventId::Blur})
        source->base->AddEventListener(id, source);
}

void Element::wake_interaction() {
    if (interaction_flash || !blend_base_family.empty()) queue_presentation_update();
    for (auto* dependent : interaction_dependents) dependent->queue_presentation_update();
}

void Element::invalidate_text_layout() {
    if (snap_text_size || text_center_bias_dp || !blend_base_family.empty()) {
        text_rendering_dirty = true;
        if (!shim) queue_presentation_update();
    }
    for (auto* child : children) child->invalidate_text_layout();
}

void Element::refresh_dp_layout() {
    if (snap_text_size || text_center_bias_dp || !blend_base_family.empty()) {
        text_rendering_dirty = true;
        if (!shim) queue_presentation_update();
    }
    on_dp_ratio_changed();
    for (auto* child : children) child->refresh_dp_layout();
}

void Element::set_interaction_flash(const Style& white, const Style& yellow, Element* source, bool active_option, float period_seconds) {
    if (!interaction_flash) interaction_flash = std::make_unique<InteractionFlash>();
    interaction_flash->dirty = true;
    interaction_flash->white.property_map = white.property_map;
    interaction_flash->yellow.property_map = yellow.property_map;
    if (interaction_flash->source && interaction_flash->source != this && interaction_flash->source != text_interaction_source)
        interaction_flash->source->interaction_dependents.erase(this);
    interaction_flash->source = source ? source : this;
    watch_interaction(interaction_flash->source);
    for (auto id : {Rml::EventId::Mouseover, Rml::EventId::Mouseout, Rml::EventId::Focus, Rml::EventId::Blur})
        interaction_flash->source->base->AddEventListener(id, interaction_flash->source);
    interaction_flash->active_option = active_option;
    interaction_flash->period_seconds = std::max(0.01f, period_seconds);
    queue_presentation_update();
}

void Element::update_interaction_flash() {
    if (!interaction_flash) return;
    auto& flash = *interaction_flash;
    auto* source = flash.source;
    // A selected control keeps its selected appearance while hovered or focused.
    const bool active = source && source->is_enabled() && !source->is_style_enabled(checked_state) &&
        (source->base->IsPseudoClassSet("hover") || source->base->IsPseudoClassSet("focus") ||
         (flash.active_option && source->is_style_enabled("active")));
    if (active == flash.active && !flash.dirty) return;
    flash.dirty = false;
    flash.active = active;
    apply_styles();
    for (const auto& [id, target] : flash.yellow.property_map) {
        auto from = flash.white.property_map.find(id);
        if (from == flash.white.property_map.end() || target.unit != Rml::Unit::COLOUR || from->second.unit != Rml::Unit::COLOUR) continue;
        const auto& name = Rml::StyleSheetSpecification::GetPropertyName(id);
        if (active) {
            base->Animate(name, target, flash.period_seconds / 2,
                Rml::Tween(Rml::Tween::Sine, Rml::Tween::InOut), -1, true, 0, &from->second);
        } else {
            // Replace the loop with a short, finite animation to the restored
            // normal/selected/disabled style. RmlUi owns interpolation and timing.
            base->Animate(name, *base->GetProperty(id), .001f);
        }
    }
    for (auto* dependent : interaction_dependents) dependent->queue_presentation_update();
}

void Element::detach_presentation_sources() {
    if (interaction_flash && interaction_flash->source && interaction_flash->source != this)
        interaction_flash->source->interaction_dependents.erase(this);
    if (text_interaction_source && text_interaction_source != this)
        text_interaction_source->interaction_dependents.erase(this);
    for (auto* dependent : interaction_dependents) {
        if (dependent->text_interaction_source == this) dependent->text_interaction_source = nullptr;
        if (dependent->interaction_flash && dependent->interaction_flash->source == this)
            dependent->interaction_flash->source = nullptr;
        dependent->queue_presentation_update();
    }
}

} // namespace recompui

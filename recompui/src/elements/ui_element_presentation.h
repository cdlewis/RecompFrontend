#pragma once
#include "ui_element.h"

namespace recompui {
struct Element::InteractionFlash {
    Style white, yellow;
    Element* source = nullptr;
    bool active_option = false;
    bool active = false;
    bool dirty = true;
    float period_seconds = 0.7f;
};

} // namespace recompui

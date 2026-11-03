#pragma once

#include "SFML/Graphics.hpp"
#include "TVector_.h"

#if SFML_VERSION_MAJOR >= 3
#include <optional>
#endif

// ----------------------------------------------------------------

class TEvent_ {

public:
    Vector2f_ mouse_coordinates;

    enum class Type {
        defaultEvent,
        mouseButtonPressed,
        mouseButtonReleased,
        windowClosed,
    };

    Type event_type = Type::defaultEvent;

private:
#if SFML_VERSION_MAJOR >= 3
    std::optional<sf::Event> myevent_;
#else
    sf::Event myevent_ = {};
#endif
};

// ----------------------------------------------------------------
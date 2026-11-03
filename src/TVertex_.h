#pragma once

#include "SFML/Graphics.hpp"
#include "TVector_.h"
#include "TColor_.h"

class Tvertex_ {

public:
    Tvertex_(int x, int y, RGB_T r, RGB_T g, RGB_T b):
        coordinates({x, y}), color(r, g, b) {}

    Tvertex_():
        coordinates({0, 0}), color(0, 0, 0) {}    

    Vector2i_ coordinates;

    TColor_ color;

    sf::Vertex TtoVtx_SFML() {
#if SFML_VERSION_MAJOR >= 3
        sf::Vertex required{sf::Vector2f((float) this->coordinates.x_, (float) this->coordinates.y_), color.TtoColor_SFML()};
#else
        sf::Vertex required(sf::Vector2f((float) this->coordinates.x_, (float) this->coordinates.y_), color.TtoColor_SFML());
#endif
        return required;
    }
};
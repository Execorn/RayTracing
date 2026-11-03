#include "TWindow_.h"
#include <vector>

#if SFML_VERSION_MAJOR >= 3
#include <optional>
#endif

// ----------------------------------------------------------------

bool TWindow_::getPollEvent(TEvent_* expectedEvent) {
#if SFML_VERSION_MAJOR >= 3
    const std::optional<sf::Event> current_event = window_.pollEvent();
    if (!current_event.has_value()) return false;

    if (current_event->is<sf::Event::Closed>()) {
        (*expectedEvent).event_type = TEvent_::Type::windowClosed;
    } else if (const auto* mousePressed = current_event->getIf<sf::Event::MouseButtonPressed>()) {
        (*expectedEvent).event_type = TEvent_::Type::mouseButtonPressed;
        (*expectedEvent).mouse_coordinates.x_ = mousePressed->position.x;
        (*expectedEvent).mouse_coordinates.y_ = mousePressed->position.y;
    } else if (current_event->is<sf::Event::MouseButtonReleased>()) {
        (*expectedEvent).event_type = TEvent_::Type::mouseButtonReleased;
    }
    return true;
#else
    sf::Event current_event = {};
    if (window_.pollEvent(current_event) == 0) return false;

    switch (current_event.type) {
        case sf::Event::Closed: {
            (*expectedEvent).event_type = TEvent_::Type::windowClosed;
            break;
        }

        case sf::Event::MouseButtonPressed: {
            (*expectedEvent).event_type = TEvent_::Type::mouseButtonPressed;
            (*expectedEvent).mouse_coordinates.x_ = current_event.mouseButton.x;
            (*expectedEvent).mouse_coordinates.y_ = current_event.mouseButton.y;
            break;
        }

        case sf::Event::MouseButtonReleased: {
            (*expectedEvent).event_type = TEvent_::Type::mouseButtonReleased;
            break;
        }

        default: {
            break;
        }   
    }
    
    return true;
#endif
}

void TWindow_::resize(size_t width, size_t height) {
    sf::Vector2u size(static_cast<unsigned int>(width), static_cast<unsigned int>(height));
    window_.setSize(size);
}

// ----------------------------------------------------------------

void TWindow_::clear(TColor_ background_color) {
    window_.clear({background_color.red_, background_color.green_, background_color.blue_, 0xFF});
}

// ----------------------------------------------------------------

void TWindow_::display() {
    window_.display();
}

// ----------------------------------------------------------------

TWindow_::TWindow_(size_t width, size_t height, std::string winname):
        width_(width),
        height_(height),
#if SFML_VERSION_MAJOR >= 3
        window_(sf::VideoMode({static_cast<unsigned int>(width), static_cast<unsigned int>(height)}), winname) {}
#else
        window_(sf::VideoMode(width, height), winname) {}
#endif

// ----------------------------------------------------------------

void TWindow_::render(const TLine_& line) {
#if SFML_VERSION_MAJOR >= 3
    sf::Vertex coords[] = {
        sf::Vertex{line.a().PtoV2f()},
        sf::Vertex{line.b().PtoV2f()}
    };
    this->window_.draw(coords, 2, sf::PrimitiveType::Lines);
#else
    sf::Vertex coords[] = {
        sf::Vertex(line.a().PtoV2f()),
        sf::Vertex(line.b().PtoV2f())
    };
    this->window_.draw(coords, 2, sf::Lines);
#endif
}

void TWindow_::render(Tvertex_* points, size_t vertex_cnt) {
    std::vector<sf::Vertex> vtx_array(vertex_cnt); 
    for (size_t cur_vtx = 0; cur_vtx < vertex_cnt; ++cur_vtx) {
        vtx_array[cur_vtx] = points[cur_vtx].TtoVtx_SFML();
    }

#if SFML_VERSION_MAJOR >= 3
    this->window_.draw(vtx_array.data(), vertex_cnt, sf::PrimitiveType::Points);
#else
    this->window_.draw(vtx_array.data(), vertex_cnt, sf::Points);
#endif
}

void TWindow_::render(const Vector2f_& vector) {
#if SFML_VERSION_MAJOR >= 3
    sf::Vertex coords[] = {
        sf::Vertex{sf::Vector2f(0.f, 0.f)},
        sf::Vertex{sf::Vector2f(vector.x_, vector.y_)},
    };
    this->window_.draw(coords, 2, sf::PrimitiveType::Lines);
#else
    sf::Vertex coords[] = {
        sf::Vertex(sf::Vector2f(0.f, 0.f)),
        sf::Vertex(sf::Vector2f(vector.x_, vector.y_)),
    };
    this->window_.draw(coords, 2, sf::Lines);
#endif
}

void TWindow_::close() {
    window_.close();
}

TWindow_::~TWindow_() {
    window_.close();
}

// ----------------------------------------------------------------
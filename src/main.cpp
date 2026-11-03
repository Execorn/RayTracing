#include <iostream>
#include <vector>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <string>
#include <cstdint>

#include <SFML/System.hpp>
#include <SFML/Graphics/Image.hpp>

#include "TScene_.h"

#define PI 3.1415926536f

// ----------------------------------------------------------------

const int TRACER_WIDTH  = 1024;
const int TRACER_HEIGHT =  768;

static bool save_ppm(const std::string& filename, int width, int height, const std::vector<Tvertex_>& vertex_arr) {
    std::ofstream ofs(filename, std::ios::binary);
    if (!ofs) {
        std::cerr << "Error: failed to open " << filename << " for writing\n";
        return false;
    }
    ofs << "P6\n" << width << " " << height << "\n255\n";
    for (int i = 0; i < width * height; ++i) {
        ofs.put(static_cast<char>(vertex_arr[i].color.red_));
        ofs.put(static_cast<char>(vertex_arr[i].color.green_));
        ofs.put(static_cast<char>(vertex_arr[i].color.blue_));
    }
    return true;
}

static bool save_image(const std::string& filename, int width, int height, const std::vector<Tvertex_>& vertex_arr) {
    if (filename.size() >= 4 && filename.substr(filename.size() - 4) == ".ppm") {
        return save_ppm(filename, width, height, vertex_arr);
    }

    std::vector<std::uint8_t> pixels(width * height * 4);
    for (int i = 0; i < width * height; ++i) {
        pixels[i * 4 + 0] = vertex_arr[i].color.red_;
        pixels[i * 4 + 1] = vertex_arr[i].color.green_;
        pixels[i * 4 + 2] = vertex_arr[i].color.blue_;
        pixels[i * 4 + 3] = 255;
    }

#if SFML_VERSION_MAJOR >= 3
    sf::Image img(sf::Vector2u(static_cast<unsigned int>(width), static_cast<unsigned int>(height)), pixels.data());
    bool ok = img.saveToFile(filename);
#else
    sf::Image img;
    img.create(static_cast<unsigned int>(width), static_cast<unsigned int>(height), pixels.data());
    bool ok = img.saveToFile(filename);
#endif
    if (!ok) {
        std::cerr << "Warning: failed to save image via SFML to " << filename << ", falling back to PPM\n";
        std::string fallback = filename + ".ppm";
        return save_ppm(fallback, width, height, vertex_arr);
    }
    return true;
}

static void print_help(const char* prog_name) {
    std::cout << "Usage: " << prog_name << " [options]\n"
              << "Options:\n"
              << "  --headless             Render scene without opening graphical window\n"
              << "  -o, --output <file>    Path to output image file (default: assets/rendered_output.png)\n"
              << "  -w, --width <int>      Image width in pixels (default: 1024)\n"
              << "  -h, --height <int>     Image height in pixels (default: 768)\n"
              << "  --help                 Display this help message and exit\n";
}

int main(int argc, char* argv[]) {
    bool headless = false;
    std::string output_file = "assets/rendered_output.png";
    int width = TRACER_WIDTH;
    int height = TRACER_HEIGHT;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--headless") {
            headless = true;
        } else if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            output_file = argv[++i];
        } else if ((arg == "-w" || arg == "--width") && i + 1 < argc) {
            width = std::atoi(argv[++i]);
        } else if ((arg == "-h" || arg == "--height") && i + 1 < argc) {
            height = std::atoi(argv[++i]);
        } else if (arg == "--help") {
            print_help(argv[0]);
            return 0;
        }
    }

    if (width <= 0 || height <= 0) {
        std::cerr << "Error: invalid dimensions " << width << "x" << height << "\n";
        return 1;
    }

    std::vector<Vector3f_> vector_arr(width * height);
    std::vector<Tvertex_>  vertex_arr(width * height);

    TScene_ ray_tracing_scene;

    ray_tracing_scene.addLightSource({-20,  20,  20});
    ray_tracing_scene.addLightSource({ 30,  50, -25});
    ray_tracing_scene.addLightSource({ 30,  20,  30});
    ray_tracing_scene.addLightSource({-20, -20,  20});

    ray_tracing_scene.addMaterial("ivory",          {1.0f, {0.9f,  0.5f, 0.1f, 0.0f}, {0.4f, 0.4f, 0.3f},   50.0f});       
    ray_tracing_scene.addMaterial("glass",          {1.5f, {0.0f,  0.9f, 0.1f, 0.8f}, {0.6f, 0.7f, 0.8f},  125.0f});
    ray_tracing_scene.addMaterial("red_rubber",     {1.0f, {1.4f,  0.3f, 0.0f, 0.0f}, {0.3f, 0.1f, 0.1f},   10.0f});
    ray_tracing_scene.addMaterial("mirror",         {1.0f, {0.0f, 16.0f, 0.8f, 0.0f}, {1.0f, 1.0f, 1.0f}, 1425.0f});
    ray_tracing_scene.addMaterial("metallic_rose",  {1.0f, {1.4f,  0.3f, 0.1f, 0.0f}, {1.0f, 0.41f, 0.705f}, 250.0f});
    ray_tracing_scene.addMaterial("cringe1",        {1.0f, {1.4f,  0.3f, 0.1f, 0.0f}, {1.0f, 0.41f, 0.705f}, 250.0f});

    TMaterial_ orange_material;
    orange_material.diffuse_color_ = {0.3f, 0.2f, 0.1f};
    ray_tracing_scene.addMaterial("orange", orange_material);

    ray_tracing_scene.addSphere({{-3,    0,   -16}, 2,  {}}, "ivory");
    ray_tracing_scene.addSphere({{-1.0, -1.5, -12}, 2, {}}, "glass");
    ray_tracing_scene.addSphere({{ 1.5, -0.5, -18}, 3,  {}}, "red_rubber");
    ray_tracing_scene.addSphere({{-7  ,    4, -18}, 4,  {}}, "mirror");
    ray_tracing_scene.addSphere({{ 7  ,   11, -18}, 7, {}}, "mirror");
    ray_tracing_scene.addSphere({{ 5  , -2.5, -10}, 2,  {}}, "metallic_rose");

    ray_tracing_scene.addPlane({0, 1, 0, 4, true}, "orange");
    ray_tracing_scene.addPlane({0, 0, 1, 100, true}, "red_rubber");
    ray_tracing_scene.addPlane({0, 0, 1, -31, true}, "ivory");

    if (headless) {
        std::cout << "Rendering " << width << "x" << height << " scene in headless mode..." << std::endl;
        ray_tracing_scene.trace_scene(width, height, PI / 3.0f, vector_arr.data(), vertex_arr.data());
        if (save_image(output_file, width, height, vertex_arr)) {
            std::cout << "Render successfully saved to " << output_file << std::endl;
            return 0;
        } else {
            std::cerr << "Error: failed to save render to " << output_file << std::endl;
            return 1;
        }
    }

    TWindow_ window(width, height, "RayTracing!");
    bool isRendered = false;

    while (window.isOpen()) {
        TEvent_ main_event;
        while (window.getPollEvent(&main_event) != 0) {
            if (main_event.event_type == TEvent_::Type::windowClosed) {
                window.close();
            }
        }
        if (!isRendered) {
            ray_tracing_scene.trace_scene(width, height, PI / 3.0f, vector_arr.data(), vertex_arr.data());

            TColor_ background(0, 0, 0);
            window.clear(background);
            window.render(vertex_arr.data(), width * height);

            window.display();
            isRendered = true;
        } else {
            sf::sleep(sf::milliseconds(20));
        }
    }

    return 0;
}

// ----------------------------------------------------------------

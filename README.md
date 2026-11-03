# RayTracing

[![CI](https://github.com/Execorn/RayTracing/actions/workflows/ci.yml/badge.svg)](https://github.com/Execorn/RayTracing/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![C++](https://img.shields.io/badge/C%2B%2B-17%20%2F%2020-blue.svg)](https://isocpp.org/)
[![OpenMP](https://img.shields.io/badge/Parallelism-OpenMP-orange.svg)](https://www.openmp.org/)
[![SFML](https://img.shields.io/badge/SFML-2.5%20%7C%203.x-green.svg)](https://www.sfml-dev.org/)

A high-performance multi-threaded Whitted-style software ray tracer written in modern C++. The engine computes analytic ray intersections against sphere and plane geometry, simulates Fresnel reflection and Snell's Law refraction, applies a 4-component Phong illumination model with hard shadows, and parallelizes frame rendering across CPU cores via OpenMP. Supports both interactive windowed visualization via SFML (2.5 and 3.x) and headless image rendering directly to PNG or PPM.

<p align="center">
  <img src="assets/rendered_output.png" alt="RayTracing Rendered Scene" width="800"/>
</p>

## Ray Tracing Pipeline

```
 Screen Space (1024 x 768 = 786,432 Pixels)
       │
       ▼ OpenMP Multi-Core Distribution
 #pragma omp parallel for schedule(guided)
       │
       ▼ Anti-Aliasing Loop (6 samples per pixel)
 ┌────────────────────────────────────────────────────────┐
 │ Sub-Pixel Jitter Offset                                │
 │ Apply jitterMatrix[sample] to ray origin & direction   │
 └──────────────────────────┬─────────────────────────────┘
                            │
                            ▼
 ┌────────────────────────────────────────────────────────┐
 │ Analytic Geometric Intersection Solver                 │
 │ • Sphere: (O + tD - C)^2 = R^2 (Quadratic solver)      │
 │ • Plane:  (P - P0) · N = 0 (Linear dot-product solver) │
 └──────────────────────────┬─────────────────────────────┘
                            │
              ┌─────────────┴─────────────┐
              ▼ Hit                       ▼ Miss
 ┌──────────────────────────┐    ┌────────────────────────┐
 │ Surface Shading          │    │ Background Color       │
 │ TRay_::cast_ray          │    │ (Sky gradient)         │
 └────────────┬─────────────┘    └────────────────────────┘
              │
    ┌─────────┴─────────┬───────────────────┬──────────────────┐
    ▼                   ▼                   ▼                  ▼
 Diffuse Shading     Specular Phong       Shadow Rays       Recursive Bounce
 albedo[0]           albedo[1]            Cast to 4 lights  • Reflection (Fresnel)
 L · N cosine law    (R · V)^exponent     Occlusion check   • Refraction (Snell)
                                                            albedo[2], albedo[3]
```

### Optical Physics Engine

`TRay_.cpp` implements recursive ray evaluation up to `RECURSION_DEPTH_LIMIT_` (default depth limit 5):

1. **Snell's Law Refraction**: Computes the refracted direction vector through dielectric interfaces using the relative refractive index $\eta$:
   $$\cos(\theta_2) = \sqrt{1 - \left(\frac{1}{\eta}\right)^2 (1 - \cos^2(\theta_1))}$$
   When total internal reflection occurs ($k < 0$), all energy reflects according to the law of reflection.
2. **Fresnel Reflection**: Calculates the reflection ray vector from surface normal $N$ and incident direction $I$:
   $$R = I - 2(I \cdot N)N$$
3. **4-Component Albedo Shading**: Surface radiance blends four distinct light contributions defined in `TMaterial_`:
   $$\text{Color} = \text{diffuse} \cdot I_{\text{diff}} \cdot \alpha_0 + \mathbf{1} \cdot I_{\text{spec}} \cdot \alpha_1 + C_{\text{refl}} \cdot \alpha_2 + C_{\text{refr}} \cdot \alpha_3$$
   - $\alpha_0$ (`albedo_[0]`): Diffuse scattering coefficient.
   - $\alpha_1$ (`albedo_[1]`): Specular highlight coefficient.
   - $\alpha_2$ (`albedo_[2]`): Mirror reflection coefficient.
   - $\alpha_3$ (`albedo_[3]`): Refraction transmission coefficient.
4. **Recursive Ray Pruning**: Rays skip secondary reflection and refraction branches when their corresponding albedo coefficient is negligible ($\le 10^{-4}$), accelerating render times by $2\times$ to $5\times$.

### Material Properties

The default scene defines five distinct material profiles:

| Material | Refractive Index ($\eta$) | Albedo $[\alpha_0, \alpha_1, \alpha_2, \alpha_3]$ | Specular Exponent | Visual Characteristics |
|---|---|---|---|---|
| `ivory` | 1.0 | $[0.9, 0.5, 0.1, 0.0]$ | 50 | Matte diffuse surface with subtle specular sheen |
| `glass` | 1.5 | $[0.0, 0.9, 0.1, 0.8]$ | 125 | Dielectric transparency, Snell refraction, specular shine |
| `red_rubber` | 1.0 | $[1.4, 0.3, 0.0, 0.0]$ | 10 | High diffuse absorption, wide specular spread |
| `mirror` | 1.0 | $[0.0, 16.0, 0.8, 0.0]$ | 1425 | Sharp mirror reflection, high reflectivity |
| `metallic_rose` | 1.0 | $[1.4, 0.3, 0.1, 0.0]$ | 250 | Polished magenta metallic luster |

### Hard Shadows & Multi-Light Illumination

Four point light sources illuminate the scene from distinct 3D positions:
- Light 1: $(-20, 20, 20)$
- Light 2: $(30, 50, -25)$
- Light 3: $(30, 20, 30)$
- Light 4: $(-20, -20, 20)$

For every surface intersection point, shadow rays cast toward each light source. If any intervening sphere or plane produces an intersection distance smaller than the distance to the light source, the diffuse and specular contributions from that light are occluded.

### Anti-Aliasing via Sub-Pixel Jitter Matrix

To eliminate staircase edge artifacts without computing full uniform supersampling, `TScene_.cpp` applies a 6-sample stochastic jitter pattern:

```cpp
static const float jitterMatrix[6 * 2] = {
    -1.0/4.0,  3.0/4.0,
     3.0/4.0,  1.0/3.0,
    -3.0/4.0, -1.0/4.0,
     1.0/4.0, -3.0/4.0,
    -2.0/3.0,  5.0/6.0,
     2.0/3.0, -5.0/6.0,
};
```

For each pixel coordinate $(x, y)$, the engine casts 6 separate rays displaced by $(j_{2s}, j_{2s+1})$, accumulating the radiance and properly normalizing:

$$\text{FinalPixel} = \frac{1}{6} \sum_{s=0}^5 \text{SampleColor}_s$$

### OpenMP CPU Parallelization

Rendering $1024 \times 768$ pixels with 6 sub-pixel samples involves tracing $4,718,592$ primary camera rays, plus secondary reflection, refraction, and shadow rays.

`TScene_::trace_scene` parallelizes the loop using OpenMP with guided dynamic scheduling:

```cpp
#pragma omp parallel for schedule(guided)
for (int current_pixel = 0; current_pixel < width * height; ++current_pixel) {
    // Independent per-pixel ray casting loop
}
```

Because rays read immutable scene geometry and write into independent array indices, work distributes across all CPU cores with minimal thread contention and load imbalance.

## Building and Running

### Prerequisites

- **C++ Compiler**: GCC $\ge 9$, Clang $\ge 11$ (C++17 or C++20 support)
- **SFML**: Version 2.5.x or 3.x (`sfml-graphics`, `sfml-window`, `sfml-system`)
- **OpenMP**: Multi-core CPU threading library
- **CMake**: Version $\ge 3.16$ (optional, or use `make`)

#### Arch Linux
```bash
sudo pacman -S gcc make cmake sfml openmp
```

#### Ubuntu / Debian
```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake libsfml-dev libomp-dev
```

### Build with CMake (Recommended)

```bash
# Configure release build
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build executable
cmake --build build -j$(nproc)
```

Presets are also provided for convenience:
```bash
cmake --preset release
cmake --build --preset release
```

### Build with Make

```bash
make clean && make -j$(nproc)
```

## CLI Usage

The executable supports both interactive GUI rendering and headless file export:

```bash
./RayTracing [options]
```

### Options

| Option | Argument | Description | Default |
|---|---|---|---|
| `--headless` | None | Render directly to file without opening an X11/Wayland window | GUI mode |
| `-o`, `--output` | `<path>` | Output path for rendered image (PNG or PPM) | `assets/rendered_output.png` |
| `-w`, `--width` | `<int>` | Render resolution width in pixels | `1024` |
| `-h`, `--height` | `<int>` | Render resolution height in pixels | `768` |
| `--help` | None | Display CLI usage summary and exit | — |

### Examples

```bash
# Render to assets/rendered_output.png headlessly
./RayTracing --headless

# Render custom resolution to PPM format
./RayTracing --headless --output scene.ppm --width 1920 --height 1080

# Interactive windowed display
./RayTracing
```

## Engineering Trade-offs

- **Analytic Primitives vs Triangle Meshes**: Spheres and planes yield exact mathematical surface normals and zero memory footprint compared to triangle meshes. Complex arbitrary geometries require extending the engine to polygon intersection algorithms like Möller-Trumbore.
- **CPU Multi-Threading vs GPU Acceleration**: OpenMP provides effortless multi-core parallelism across standard C++ loops with zero GPU driver dependencies or shader toolchains. However, CPU compute bounds interactive navigation compared to hardware-accelerated OptiX or Vulkan compute pipelines.
- **Brute-Force Primitive Iteration vs Bounding Volume Hierarchies (BVH)**: The intersection routine loops linearly through scene objects. For scenes containing dozens of primitives, linear iteration avoids the overhead of building and traversing spatial acceleration structures. For scenes with thousands of objects, a BVH or kd-tree reduces intersection complexity from $O(N)$ to $O(\log N)$.

## License

This project is licensed under the [MIT License](LICENSE).

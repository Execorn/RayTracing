# RayTracing

A multi-threaded Whitted-style software ray tracer written in C++17. The engine computes analytic ray intersections against sphere and plane geometry, simulates Fresnel reflection and Snell's Law refraction, applies a 4-component Phong illumination model, and parallelizes frame rendering across CPU cores via OpenMP. Rendered frames display interactively in an SFML window at $1024 \times 768$ resolution.

## Ray Tracing Pipeline

```
 Screen Space (1024 x 768 = 786,432 Pixels)
       │
       ▼ OpenMP Multi-Core Distribution
 #pragma omp parallel for across current_pixel in [0 .. 786431]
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
 │ TRay_::cast_ray          │    │ (Deep blue gradient)   │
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

`TRay_.cpp` implements recursive ray evaluation up to `RECURSION_DEPTH_LIMIT_` (default depth limit 4):

1. **Snell's Law Refraction**: Computes the refracted direction vector through dielectric interfaces using the relative refractive index $\eta$:
   $$\cos(\theta_2) = \sqrt{1 - \left(\frac{1}{\eta}\right)^2 (1 - \cos^2(\theta_1))}$$
   When total internal reflection occurs, transmission drops to zero and the entire light energy routes into reflection.
2. **Fresnel Reflection**: Calculates the reflection ray vector from surface normal $N$ and incident direction $I$:
   $$R = I - 2(I \cdot N)N$$
3. **4-Component Albedo Shading**: Surface radiance blends four distinct light contributions defined in `TMaterial_`:
   $$\text{Color} = \text{diffuse} \cdot I_{\text{diff}} \cdot \alpha_0 + \mathbf{1} \cdot I_{\text{spec}} \cdot \alpha_1 + C_{\text{refl}} \cdot \alpha_2 + C_{\text{refr}} \cdot \alpha_3$$
   - $\alpha_0$ (`albedo_[0]`): Diffuse scattering coefficient.
   - $\alpha_1$ (`albedo_[1]`): Specular highlight coefficient.
   - $\alpha_2$ (`albedo_[2]`): Mirror reflection coefficient.
   - $\alpha_3$ (`albedo_[3]`): Refraction transmission coefficient.

### Material Properties

The default scene defines five distinct material profiles:

| Material | Refractive Index ($\eta$) | Albedo $[\alpha_0, \alpha_1, \alpha_2, \alpha_3]$ | Specular Exponent | Visual Characteristics |
|---|---|---|---|---|
| `ivory` | 1.0 | $[0.9, 0.5, 0.1, 0.0]$ | 50 | Matte diffuse surface with slight specular gloss |
| `glass` | 1.5 | $[0.0, 0.9, 0.1, 0.8]$ | 125 | Dielectric transparency, Snell refraction, specular shine |
| `red_rubber` | 1.0 | $[1.4, 0.3, 0.0, 0.0]$ | 10 | High diffuse absorption, wide specular spread |
| `mirror` | 1.0 | $[0.0, 16.0, 0.8, 0.0]$ | 1425 | Sharp specular reflection, high reflectivity |
| `cringe1` | 1.0 | $[1.4, 0.3, 0.1, 0.0]$ | 250 | Colored metallic sheen |

### Hard Shadows & Multi-Light Illumination

Four point light sources light the scene from distinct spatial coordinates:
- Light 1: $(-20, 20, 20)$
- Light 2: $(30, 50, -25)$
- Light 3: $(30, 20, 30)$
- Light 4: $(-20, -20, 20)$

For every surface intersection point, shadow rays cast toward each light source. If any intervening sphere or plane produces an intersection distance smaller than the distance to the light source, the diffuse and specular contributions from that light are discarded.

### Anti-Aliasing via Sub-Pixel Jitter Matrix

To eliminate edge staircase artifacts without computing full grid supersampling, `TScene_.cpp` applies a 6-sample stochastic jitter matrix:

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

For each pixel coordinate $(x, y)$, the engine casts 6 separate rays displaced by $(j_{2s}, j_{2s+1})$, accumulating the returned radiance and scaling the composite sample:

$$\text{FinalPixel} = \frac{1}{4} \sum_{s=0}^5 \text{SampleColor}_s$$

### OpenMP CPU Parallelization

Rendering $1024 \times 768$ pixels with 6 sub-pixel samples involves tracing $4,718,592$ primary camera rays, plus secondary reflection, refraction, and shadow rays.

`TScene_::trace_scene` parallelizes the loop using OpenMP:

```cpp
#pragma omp parallel for
for (int current_pixel = 0; current_pixel < width * height; ++current_pixel) {
    // Independent per-pixel ray casting loop
}
```

Because rays read immutable scene geometry and write into independent array indices (`vector_arr[current_pixel]`), the work distributes across all available CPU threads without lock contention.

## Build and Run on Arch Linux

### Prerequisites

```bash
sudo pacman -S gcc make sfml openmp
```

### Compilation

```bash
# Build the project
make

# Run the interactive ray tracer window
./RayTracing
```

*Note on SFML*: The rendering code interfaces with SFML 2.x windowing and vertex arrays (`sf::VertexArray`, `sf::RenderWindow`). When compiling on systems with SFML 3, ensure the SFML 2 compatibility package or appropriate header wrappers are linked.

### Display and Controls

The application opens an SFML window named `RayTracing!` at $1024 \times 768$. Once the OpenMP worker threads complete the frame evaluation, the vertex array uploads to the display surface. Closing the window dispatches through the SFML event loop via `window.getPollEvent`.

## Engineering Trade-offs

- **Analytic Primitives vs Triangle Meshes**: Spheres and planes yield exact mathematical surface normals and zero memory footprint compared to triangle meshes. But complex arbitrary geometries cannot be represented without extending the engine to polygon intersection algorithms like Möller-Trumbore.
- **CPU Multi-Threading vs GPU Acceleration**: OpenMP provides effortless multi-core parallelism across standard C++ loops with zero GPU driver dependencies or shader compilation toolchains. However, memory bus bandwidth and thread count on CPU bound the frame rate, making real-time 60 FPS viewport navigation unachievable without hardware compute shaders or OptiX/CUDA acceleration.
- **Brute-Force Primitive Iteration vs Bounding Volume Hierarchies (BVH)**: The intersection routine loops linearly through all scene objects. For scenes containing fewer than 50 primitives, linear iteration avoids the overhead of building and traversing spatial acceleration trees. For scenes with thousands of objects, a BVH or kd-tree would be required to reduce intersection complexity from $O(N)$ to $O(\log N)$.

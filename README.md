# Alpine Village at Dusk — OpenGL 4.1 Project

Real-time 3D **Alpine Village at Dusk** scene built with **C++20** and **OpenGL 4.1 Core Profile** for the Graphics Processing (GP) course at **UTCN** (Technical University of Cluj-Napoca).

## Features
- **Procedural Terrain:** 145×145 grid with fBm ridged alpine mountains, 3-layer texture splatting (moss, snow, cobblestone paths), and tangent-space normal mapping.
- **Multi-Light Blinn-Phong Shading:** Directional sun/moon light, flickering campfire point light, pendulum-swinging lantern point light, camera flashlight spotlight, and dusk-to-night cycle.
- **Shadow Mapping:** 2048×2048 directional depth map with texel snapping and 3×3 PCF soft shadows.
- **Atmosphere & Particles:** Dual-cubemap dusk/night skybox, exponential-squared distance fog, GPU-instanced snow/ember/smoke billboards, and vertex-shader wind sway (synced with shadows).
- **Navigation & Interaction:** Grounded Walk Mode (barycentric terrain snapping + AABB collision detection), Free-Fly mode, Catmull-Rom automated presentation camera tour, interactive wooden cart with rolling wheels, Solid/Wireframe/Point modes, and a `[H]` floating Controls overlay.

## Controls
| Key / Input | Action |
| :--- | :--- |
| `W` / `A` / `S` / `D` + Mouse | Move & look (`Shift` to sprint) |
| `Tab` | Toggle mouse cursor lock |
| `C` | Toggle Walk Mode (terrain + collision) / Free-Fly |
| `T` | Toggle automated Catmull-Rom presentation tour |
| `I` / `K`, `J` / `L`, `U` / `O`, `R` | Drive, steer, scale, and reset wooden cart |
| `1` / `2` / `3` | Solid / Wireframe / Point viewing modes |
| `F` | Toggle camera flashlight spotlight |
| `N` (`M` / `,`) | Toggle auto dusk-to-night cycle (or scrub manually) |
| `G` / `P` / `V` | Toggle Fog / Snow / Wind |
| `H` / `Esc` | Toggle Controls Help overlay / Exit |

## Repository Contents
- `OpenGL Project Core/` — C++20 sources, GLSL 4.10 shaders, `CMakeLists.txt`, 3D models (`.obj`/`.mtl`), and textures.
- `GP_project_Documentation.pdf` — Full project documentation.

## Build & Run (macOS / CMake)
**Prerequisites:** CMake 3.20+, C++20 compiler, `glfw`, `glm`, OpenGL 4.1 (e.g. `brew install cmake glfw glm`).

```bash
cd "OpenGL Project Core"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
cd build && ./AlpineVillage3D
```

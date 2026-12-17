# Mini City — OpenGL 3D Scene

An interactive 3D miniature city built in C++17 and modern OpenGL (GLSL), featuring dynamic day/night transitions, shadow mapping, weather effects, animated metro train, and interactive objects.

![Mini City Demo](docs/demo.gif)

## Features

- **Day / Night Cycle & Skybox** — Smooth transition between day, twilight, and night lighting with an atmospheric skybox (`N`).
- **Lighting & Shadow Mapping** — Directional sun/moon shadows, dynamic point/spot lights (street/metro lights), and a toggleable player flashlight (`L`).
- **Weather & Atmosphere** — Toggleable 3D rain particle system (`R`) and distance fog (`G`).
- **Animated Metro Train** — Triggerable train departure and arrival animation with smooth acceleration/deceleration (`T`).
- **Camera & Collision** — First-person walk mode with AABB bounding-box collision and free-fly mode (`V`), plus an automated camera presentation tour (`P`).
- **Interactive Vending Machine & Water Bottle** — Dispense, pick up, drop, rotate, and scale a 3D water bottle (`F`, `Q`/`E`, `Z`/`X`, `+`/`-`, `B`).
- **Rendering Modes** — Switch between solid, wireframe, points, flat (low-poly) shading, and untextured solid views (`1`–`5`).

## Controls

| Key | Action |
| --- | --- |
| `W` `A` `S` `D` + Mouse | Move & look around |
| `V` | Toggle Walk / Fly mode |
| `P` | Start / stop camera presentation tour |
| `N` | Toggle Day / Night cycle |
| `L` | Toggle Flashlight |
| `R` | Toggle Rain |
| `G` | Toggle Fog |
| `T` | Trigger Metro Train departure / arrival |
| `F` | Interact with vending machine / water bottle |
| `1` – `5` | Render modes (Solid, Wireframe, Points, Flat/Smooth, No Texture) |
| `` ` `` / `§` | Freeze / unfreeze camera & release cursor |
| `Esc` | Exit |

## Build & Run (macOS)

### Prerequisites
- CMake 3.20+
- C++17 compiler
- `glfw`, `glew`, `glm` (via Homebrew: `brew install glfw glew glm`)

### Build
```bash
mkdir build && cd build
cmake ..
cmake --build .
./Mini_City
```

*(Note: `CMakeLists.txt` is configured with Homebrew paths `/opt/homebrew/include` and `/opt/homebrew/lib` for Apple Silicon macOS.)*

## Tech Stack
- **C++17** & **OpenGL** (GLFW, GLEW, GLM)
- **tinyobjloader** & **stb_image** for `.obj` model and texture loading
- Custom **GLSL** vertex & fragment shaders

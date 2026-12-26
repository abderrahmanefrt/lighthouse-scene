# Lighthouse Scene

Computer graphics project, M2 IV, USTHB 2026/2027. An animated 3D scene in C++ / OpenGL 3.3.

![The boat steering around the reef](docs/apercu.jpg)

## The interaction

On a stormy night, a boat is heading straight for a reef.

- **The lighthouse beam hits the boat**: it sees the danger, its lantern turns from red to green, and it steers around the reef.
- **The lighthouse is off or pointing elsewhere**: the boat hits the rocks and sinks. If the beam reaches it too late, it can no longer avoid the crash.

## Build and run (Windows 64-bit)

GLFW, GLAD and GLM are included in the repository.

- **MinGW-w64**: install CMake and MinGW-w64, then run `run.bat`.
- **Visual Studio**: open the folder (CMake support), or generate a solution with `cmake -S . -B build`.

Run the program from the project root so that it can find `shaders/`.

## Controls

| Key | Action |
|---|---|
| L | Turn the lighthouse on / off |
| Space | Stop / resume the beam rotation |
| ← → | Aim the beam |
| R | Send the boat back to the start |
| C | Free camera / camera following the boat |
| P | Rain and lightning |
| W A S D (QWERTY) / Z Q S D (AZERTY) | Move the camera |
| Mouse | Look around |
| Esc | Quit |

## Techniques

| Topic | In this project | Files |
|---|---|---|
| Modeling | Surfaces of revolution (tower), hull built from cross-sections, deformed rocks | `src/mesh.cpp`, `src/scene.cpp` |
| Transformations | Model / View / Projection matrices, boat frame resting on the waves | `src/boat.cpp`, `src/main.cpp` |
| Animation | Gerstner waves, constant-speed Bézier path, sinking | `src/waves.cpp`, `src/boat.cpp` |
| Interaction | Angle + distance test between beam and boat, collision with the reef | `src/boat.cpp` |
| Lighting | Phong with moon, lighthouse spotlight and boat lantern | `shaders/object.frag` |
| Shadows | Shadow map rendered from the lamp, soft edges (PCF) | `shaders/common.glsl` |
| Water | Sky reflection (Fresnel), foam, wake | `shaders/water.*` |
| Atmosphere | Procedural sky, fog, visible beam, rain, lightning, splashes | `shaders/sky.frag`, `beam.frag`, `rain.*`, `splash.*` |
| Post-processing | HDR, bloom, tone mapping, anti-aliasing | `shaders/blur.frag`, `final.frag` |

Textures (rock, planks, water, clouds) are procedural: they are computed in the shaders.

## Screenshots

`build\scene.exe --capture prefix 8 21` saves the frames at 8 s and 21 s (PPM format). Options: `--sans-lampe` (lighthouse off), `--suivre` (follow the boat).

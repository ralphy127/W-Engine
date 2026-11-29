# WEngine

Lightweight 2D game engine written in C++17 and SDL2, shared across games.

## Structure

- **`Utils/`** (`namespace utils`) — 2D vectors (`f2v`, `i2v`), dependency-free JSON parser/serializer (`JsonValue`), SDL logging (`Logger`), color helpers, and RAII wrappers for SDL resources.
- **`WEngine/`** (`namespace w_engine`) — SDL2 application & game systems:
  - **Core & Rendering:** `SDLManager`, `WindowManager`, `RenderManager`, `Settings`, `Clock`, `Camera`, `EventHandler`.
  - **Entities & Combat:** `Entity`, `Drawable`, `StaticEntity`, `DynamicEntity` (movement, health, timed `AttackData` hitboxes), `DynamicSimpleEntity`, `DynamicSpriteEntity`, `SpriteData`.
  - **Physics & Levels:** `PhysicsHandler` (continuous swept-AABB tile collision, raycasting, attack hit detection), `Level`, `TileLayer`, `ParallaxLayer`, `ITileClassifier`, JSON room/entity/door/prop loading.
  - **Assets & HUD:** `TexturesManager`, texture interfaces (`IMapTextures`, `ISpriteTextures`, `ISimpleTextures`), `HUDManager`, `HUDElement`, `ProgressBar`.

## Requirements

- C++17 compiler
- CMake >= 3.16
- `SDL2`, `SDL2_image` (either pre-defined CMake targets `SDL2::SDL2` / `SDL2_image::SDL2_image`, or discovered via `pkg-config`)

## Usage in a Game (CMake)

```cmake
add_subdirectory(extern/wengine) # git submodule or local path
target_link_libraries(MyGame PRIVATE WEngine)
```

Include headers with `#include <WEngine/...>` / `#include <Utils/...>` and use the `w_engine` and `utils` namespaces. SDL2 and SDL2_image dependencies are propagated transitively by the `WEngine` target (`PUBLIC`).

## Standalone Build

```bash
cmake -B build && cmake --build build
```

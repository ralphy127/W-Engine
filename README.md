# SDL Engine

Mały silnik 2D (SDL2) współdzielony między grami (`2D-Platformer-refactored`, `scythe`).

- `Utils/` — wektory `f2v`/`i2v`, logowanie SDL, pomocnicze RAII dla SDL
- `Engine/` — okno/renderer/zegar/kamera, encje, fizyka kafelkowa, poziomy, HUD

## Użycie w grze (CMake)

```cmake
add_subdirectory(extern/engine)          # submoduł gita lub ścieżka lokalna
target_link_libraries(MyGame PRIVATE Engine)
```

Zależności SDL2 / SDL2_image / SDL2_ttf / SDL2_mixer (pkg-config) są dołączane przez target `Engine` (PUBLIC).

## Build samodzielny (sprawdzenie, że silnik się kompiluje)

```bash
cmake -B build && cmake --build build
```

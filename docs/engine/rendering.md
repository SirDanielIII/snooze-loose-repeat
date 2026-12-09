# Rendering and camera

**Code:** [`layout.h`](../../game/src/engine/graphics/layout.h), [`render_queue.h`](../../game/src/engine/assets/render_queue.h), [`level.cpp`](../../game/src/levels/level.cpp), [`game_window.cpp`](../../game/src/engine/window/game_window.cpp).

The game draws to the native framebuffer using a 1600×900 logical canvas. `CanvasDestination` aspect-fits it, `ViewportMatrix` maps coordinates, `CanvasCoordinates` maps input back. `ScopedModelview` preserves the viewport while applying the camera; `SnapToScreenPixels` aligns in final display coordinates. Camera motion itself stays continuous.

`Level::DrawScene` clips to `worldViewport`, submits backdrop/world, object sprites, front scenery, effects and player/death sprite, flushes by layer and draws world overlay. `RenderQueue` layers are Background, Middle, Foreground, UI; within a layer, order is submission order. `DrawUi` draws the student card, HUD, dialogue and overlay outside world clipping. Debug collision outlines use shared and scripted scenes.

```cpp
queue.Submit(Layer::Foreground, [bounds] { DrawRectangleRec(bounds, WHITE); });
```

Capture temporary values by copy: jobs execute later during `Flush()`. Resource references may be captured if they outlive the queue. Keep draw logic read-only and preserve layer/overlap order. Level 1 has a local `InCameraView()` helper for horizontal visibility checks. Never cull arbitrary sprites from collision bounds (art can overhang) or alter simulation when offscreen. See [assets](assets.md).

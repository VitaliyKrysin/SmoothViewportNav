# Smooth Viewport Navigation (UE 5.8)

A tiny **editor-only** Unreal Engine 5.8 plugin that fixes the non-linear /
"buffered-then-jerky" viewport camera rotation introduced in 5.8 — **without**
falling back to legacy gizmos. The new transform gizmos stay fully enabled.

> If you hold the right mouse button to look around the perspective viewport in a
> clean 5.8 install and the camera feels like it speeds up and slows down on its own
> (roughly "half speed for ~0.25 s, then double speed"), this is the bug. Enabling
> *Legacy Gizmos* works around it, but then you lose the new gizmos. This plugin keeps
> the new gizmos and restores smooth rotation.

## The cause

In 5.8 the new (InteractiveToolsFramework) viewport camera navigation was switched to
use an **unbounded-cursor mouse delta**:

- `UViewportDragInteraction()` now calls `ClickDragBehavior->SetUsesUnboundedCursor(true)`.
- That delta is built in `UModeManagerInteractiveToolsContext::CapturedMouseMove()` as a
  raw difference of `FViewport::GetUnboundedMousePos()` between captured-move events — it
  is **not** the engine's processed high-precision-capture delta.

During RMB free-look the cursor is captured and periodically re-centered, so this raw
delta gets mis-sampled relative to the OS mouse events and the re-centering, which
produces the non-linear feel.

## What this plugin does

It installs small subclasses of the affected camera interactions that simply turn the
unbounded-cursor flag **off** (`SetUsesUnboundedCursor(false)`), so they fall back to the
bounded, processed delta (= the smooth 5.7 behaviour). The swap is done at editor startup
through the public `UViewportInteractionsBehaviorSource::Find/Remove/AddInteraction` API
and is fully idempotent.

Interactions patched:

| Stock class                      | Covers                      |
|----------------------------------|-----------------------------|
| `UViewportViewAngleInteraction`  | RMB free-look (yaw + pitch) |
| `UViewportMoveYawInteraction`    | move + yaw                  |
| `UViewportOrbitInteraction`      | ALT + LMB orbit             |
| `UViewportDollyInteraction`      | dolly (truck in/out)        |
| `UViewportPanInteraction`        | pan                         |

## Install

1. Copy the `SmoothViewportNav` folder into your project's `Plugins` folder:
   `<YourProject>/Plugins/SmoothViewportNav/`.
   The project must be a **C++ project** (Blueprint-only projects have no build
   toolchain — add any one C++ class via *Tools → New C++ Class* first).
2. Right-click the `.uproject` → **Generate Visual Studio project files**.
3. Build **Development Editor** (or just open the project and click **Yes** when it
   offers to rebuild the missing module).

The fix applies automatically — there is nothing to toggle. To verify, run in the
editor console: `log LogSmoothViewportNav Verbose` (you'll see "Patched viewport
interaction ..." the first time each viewport is used).

## Notes / caveats

- **No engine rebuild needed** — this compiles against a stock Epic Launcher engine, but
  you do need the C++ toolchain (Visual Studio + UE prerequisites).
- **Version-specific.** Written against UE **5.8**. The classes live in the experimental
  `EditorInteractiveToolsFramework` module and may move/rename in later releases; the
  includes/types would then need updating.
- **Unbounded cursor exists on purpose** for dragging past the viewport edge. For camera
  navigation the cursor is hidden and re-centered, so bounded delta is the correct, smooth
  choice — which is exactly what this restores. If a camera drag ever stops at the screen
  edge, remove the relevant `SwapOne<...>` line.
- This is a community workaround. The proper fix belongs in the engine — see below.

## Reporting it to Epic

The real fix is for `UnboundedMouseDelta2D` to use the processed capture delta instead of
a raw `GetUnboundedMousePos()` difference. Relevant engine code:
`EdModeInteractiveToolsContext.cpp` (`CapturedMouseMove`, the "Unbound cursor" block) and
`ViewportDragInteraction.cpp` (`SetUsesUnboundedCursor(true)`).
Related forum report: <https://forums.unrealengine.com/t/mouse-sensitivity-unstable/2727066>

## License

MIT — see [LICENSE](LICENSE). Provided as-is, no warranty. Not affiliated with Epic Games.

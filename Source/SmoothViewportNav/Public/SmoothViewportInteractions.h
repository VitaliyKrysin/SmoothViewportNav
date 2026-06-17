// Copyright (c) 2026 Vitaliy Krysin. Licensed under the MIT License - see LICENSE.
//
// Smooth viewport navigation fix for UE 5.8.
//
// In 5.8 the new (InteractiveToolsFramework) viewport camera navigation was switched
// to use the "unbounded cursor" mouse delta:
//
//     UViewportDragInteraction::UViewportDragInteraction()
//         ClickDragBehavior->SetUsesUnboundedCursor(true);   // <-- 5.8
//
// That delta is computed in UModeManagerInteractiveToolsContext::CapturedMouseMove() as a
// raw difference of FViewport::GetUnboundedMousePos() between captured-move events, which is
// NOT the engine's processed high-precision-capture delta. During RMB free-look the cursor is
// captured and periodically re-centered, so this raw delta becomes mis-sampled -> the
// "half-speed for ~0.25s, then double-speed for ~0.25s" non-linear feel.
//
// Each subclass below simply turns that flag OFF for one camera interaction, so it falls back
// to the bounded, processed delta (== smooth 5.7 behaviour). Everything else about the
// interaction (bindings, math, activation rules) is inherited unchanged. The new transform
// gizmos stay fully enabled.
//
// NOTE: ViewportClickDragBehavior is a *protected* member of UViewportDragInteraction, so it can
// only be reached from a subclass scope. That is the reason we subclass instead of flipping the
// flag on the stock instances at runtime.

#pragma once

#include "CoreMinimal.h"
#include "Behaviors/ViewportClickDragBehavior.h"
#include "ViewportInteractions/ViewportViewAngleInteraction.h"
#include "ViewportInteractions/ViewportMoveYawInteraction.h"
#include "ViewportInteractions/ViewportOrbitInteraction.h"
#include "ViewportInteractions/ViewportDollyInteraction.h"
#include "ViewportInteractions/ViewportPanInteraction.h"
#include "SmoothViewportInteractions.generated.h"

// Disables the unbounded-cursor delta on the interaction's main drag behavior.
// Safe to call from a subclass constructor: the base UViewportDragInteraction ctor has already
// created and assigned ViewportClickDragBehavior by the time this runs.
#define SMOOTH_DISABLE_UNBOUNDED() \
	if (UViewportClickDragBehavior* B = ViewportClickDragBehavior.Get()) { B->SetUsesUnboundedCursor(false); }

/** RMB free-look (yaw + pitch) — the interaction that causes the reported problem. */
UCLASS(Transient)
class USmoothViewAngleInteraction : public UViewportViewAngleInteraction
{
	GENERATED_BODY()
public:
	USmoothViewAngleInteraction() { SMOOTH_DISABLE_UNBOUNDED(); }
};

/** Perspective move + yaw. */
UCLASS(Transient)
class USmoothMoveYawInteraction : public UViewportMoveYawInteraction
{
	GENERATED_BODY()
public:
	USmoothMoveYawInteraction() { SMOOTH_DISABLE_UNBOUNDED(); }

	// UViewportMoveYawInteraction::GetUnsupportedModes() is an out-of-line override inside a
	// UCLASS(MinimalAPI) class and is NOT exported (no UE_API), so a subclass vtable in another
	// module cannot link against it (LNK2001). Re-implement it here with the same result
	// (Landscape + Foliage are the unsupported modes) to satisfy the linker. FEditorModeID is
	// just an FName, and the builtin mode IDs are the literals below.
	virtual TArray<FEditorModeID> GetUnsupportedModes() const override
	{
		return { FEditorModeID(TEXT("EM_Landscape")), FEditorModeID(TEXT("EM_Foliage")) };
	}
};

/** ALT + LMB orbit. */
UCLASS(Transient)
class USmoothOrbitInteraction : public UViewportOrbitInteraction
{
	GENERATED_BODY()
public:
	USmoothOrbitInteraction() { SMOOTH_DISABLE_UNBOUNDED(); }
};

/** Dolly (truck in/out). */
UCLASS(Transient)
class USmoothDollyInteraction : public UViewportDollyInteraction
{
	GENERATED_BODY()
public:
	USmoothDollyInteraction() { SMOOTH_DISABLE_UNBOUNDED(); }
};

/** Pan. */
UCLASS(Transient)
class USmoothPanInteraction : public UViewportPanInteraction
{
	GENERATED_BODY()
public:
	USmoothPanInteraction() { SMOOTH_DISABLE_UNBOUNDED(); }
};

#undef SMOOTH_DISABLE_UNBOUNDED

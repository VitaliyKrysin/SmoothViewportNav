// Copyright (c) 2026 Vitaliy Krysin. Licensed under the MIT License - see LICENSE.

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "Containers/Ticker.h"
#include "UObject/UObjectIterator.h"

#include "SmoothViewportInteractions.h"
#include "ViewportInteractions/ViewportInteractionsBehaviorSource.h"

DEFINE_LOG_CATEGORY_STATIC(LogSmoothViewportNav, Log, All);

/**
 * Replaces the stock ITF camera-navigation interactions with the "smooth" subclasses
 * (which disable the unbounded-cursor delta). The swap uses only the public
 * Find/Remove/AddInteraction API and is fully idempotent, so it can run repeatedly.
 */
class FSmoothViewportNavModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		// Patch immediately when ITF viewport interactions are (re)activated.
		UE::Editor::ViewportInteractions::OnEditorViewportInteractionsActivated()
			.AddRaw(this, &FSmoothViewportNavModule::PatchAllSources);

		// Safety net: a light periodic scan catches behavior sources created later
		// (e.g. asset-editor viewports). Idempotent, so the cost is negligible.
		TickerHandle = FTSTicker::GetCoreTicker().AddTicker(
			FTickerDelegate::CreateRaw(this, &FSmoothViewportNavModule::OnTick), 1.0f);

		// First pass for anything already alive.
		PatchAllSources();
	}

	virtual void ShutdownModule() override
	{
		if (TickerHandle.IsValid())
		{
			FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
			TickerHandle.Reset();
		}
		UE::Editor::ViewportInteractions::OnEditorViewportInteractionsActivated().RemoveAll(this);
	}

private:
	FTSTicker::FDelegateHandle TickerHandle;

	bool OnTick(float /*DeltaTime*/)
	{
		PatchAllSources();
		return true; // keep ticking
	}

	/** Swap a single stock interaction class for its smooth subclass on one source. */
	template <class TStock, class TSmooth>
	static void SwapOne(UViewportInteractionsBehaviorSource* Source)
	{
		// Already replaced -> nothing to do.
		if (Source->FindInteraction(TSmooth::StaticClass()))
		{
			return;
		}

		UViewportInteraction* Stock = Source->FindInteraction(TStock::StaticClass());
		if (!Stock || Stock->IsA(TSmooth::StaticClass()))
		{
			return;
		}

		const FName Name = Stock->GetInteractionName();
		Source->RemoveInteraction(Name, /*bReregister*/ false);
		Source->AddInteraction(TSmooth::StaticClass(), /*bReregister*/ true);

		UE_LOG(LogSmoothViewportNav, Verbose,
			TEXT("Patched viewport interaction '%s' (disabled unbounded cursor)."), *Name.ToString());
	}

	static void PatchSource(UViewportInteractionsBehaviorSource* Source)
	{
		if (!IsValid(Source))
		{
			return;
		}
		SwapOne<UViewportViewAngleInteraction, USmoothViewAngleInteraction>(Source); // RMB free-look (yaw + pitch)
		SwapOne<UViewportMoveYawInteraction,   USmoothMoveYawInteraction>(Source);   // move + yaw
		SwapOne<UViewportOrbitInteraction,     USmoothOrbitInteraction>(Source);     // ALT + LMB orbit
		SwapOne<UViewportDollyInteraction,     USmoothDollyInteraction>(Source);     // dolly
		SwapOne<UViewportPanInteraction,       USmoothPanInteraction>(Source);       // pan
	}

	void PatchAllSources()
	{
		for (TObjectIterator<UViewportInteractionsBehaviorSource> It; It; ++It)
		{
			PatchSource(*It);
		}
	}
};

IMPLEMENT_MODULE(FSmoothViewportNavModule, SmoothViewportNav)

#pragma once
#include "CoreMinimal.h"
#include "Hologram/FGBuildableHologram.h"
#include "MulticoreAnchor.h"
#include "MulticorePathLogic.h"
#include "MulticoreHologram.generated.h"

class USplineMeshComponent;

/**
 * Two-click placement of one trunk span. Click 1 picks the start anchor, click 2 the end anchor.
 * Anchors are a junction box or a single wall outlet. Cost scales with length; nothing is charged when invalid.
 */
UCLASS()
class MULTICOREPOWER_API AMulticoreHologram : public AFGBuildableHologram
{
    GENERATED_BODY()
public:
    AMulticoreHologram();
    virtual bool IsValidHitResult(const FHitResult& Hit) const override;
    virtual bool TrySnapToActor(const FHitResult& Hit) override;
    virtual void SetHologramLocationAndRotation(const FHitResult& Hit) override;
    virtual bool DoMultiStepPlacement(bool bIsInputFromARelease) override;
    virtual int32 GetBaseCostMultiplier() const override;
    virtual void ConfigureActor(AFGBuildable* Buildable) const override;
    virtual void SerializeConstructMessage(FArchive& Ar, FNetConstructionID Id) override;
    virtual AActor* Construct(TArray<AActor*>& OutChildren, FNetConstructionID Id) override;

    /** Vanilla power-line reach is not readable from the wire class (private). Verify against the game and adjust. */
    UPROPERTY(EditDefaultsOnly, Category="Multicore") float MaxReachCm = 3750.f;   // 50% beyond the earlier 2500
    /** Centimetres of span per recipe quantity. Recipe quantity is 16x the ordinary line (16 Cable per unit, spec section 1), so this length should match the ordinary line. */
    UPROPERTY(EditDefaultsOnly, Category="Multicore") float LengthPerCostCm = 1000.f;

    FMulticoreAnchor StartAnchor;
    FMulticoreAnchor EndAnchor;

protected:
    virtual void CheckValidPlacement() override;
    virtual void Destroyed() override;
    /** Outlines whatever is being aimed at so the target is easy to see. */
    void UpdateHighlight();
    TWeakObjectPtr<AActor> HighlightedActor;
    /** A cable between two anchors has no floor, so the game's "surface too uneven" check must not run. */
    virtual void CheckValidFloor() override {}
    /** Called by the build gun whenever valid/invalid state changes: re-colours the cable like any other hologram. */
    virtual void SetMaterialState(EHologramMaterialState State) override;

private:
    bool ResolveAnchor(const FHitResult& Hit, FMulticoreAnchor& Out) const;
    void ApplyHologramLook();
    void UpdatePreview();
    float CurrentLengthCm() const;

    FMulticoreAnchor HoverAnchor;
    uint64 HoverFrame = 0;   // frame in which TrySnapToActor last found an anchor
    /** Wall outlet / pole proposed at the far end when aiming at plain ground or wall, like the standard cable does. */
    void UpdateEndChild(const FHitResult& Hit);
    /** Switches off any proposed connector. Used whenever a real connector is being aimed at. */
    void DisableEndChildren();
    UPROPERTY(Transient) TObjectPtr<AFGHologram> WallChild;
    UPROPERTY(Transient) TObjectPtr<AFGHologram> PoleChild;
    bool bEndIsChild = false;
    bool bEndChildIsWall = false;
    EMulticoreReject LastReject = EMulticoreReject::None;
    UPROPERTY(Transient) TObjectPtr<USplineMeshComponent> Preview;
};

#pragma once
#include "CoreMinimal.h"
#include "Buildables/FGBuildable.h"
#include "MulticoreAnchor.h"
#include "MulticoreSpan.generated.h"

class USplineMeshComponent;
class UStaticMesh;

/** One paid trunk segment between two anchors. Geometry is derived; only IDs, anchors and cost data persist. */
UCLASS(Blueprintable)
class MULTICOREPOWER_API AMulticoreSpan : public AFGBuildable
{
    GENERATED_BODY()
public:
    AMulticoreSpan();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    virtual void Dismantle_Implementation() override;

    UPROPERTY(SaveGame, Replicated, BlueprintReadOnly) FGuid SpanId;
    UPROPERTY(SaveGame, ReplicatedUsing=OnRep_Anchors, BlueprintReadOnly) FMulticoreAnchor AnchorA;
    UPROPERTY(SaveGame, ReplicatedUsing=OnRep_Anchors, BlueprintReadOnly) FMulticoreAnchor AnchorB;
    UPROPERTY(Replicated, BlueprintReadOnly) EMulticoreRouteState RouteState = EMulticoreRouteState::OpenEnd;
    /** Set once at construction; refunded exactly once through the standard system. */
    UPROPERTY(SaveGame, BlueprintReadOnly) float LengthCm = 0.f;

    /** Trunk mesh (SM_MC_Trunk), assigned in the Blueprint child. One mesh stretched along the span. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Multicore") TObjectPtr<UStaticMesh> TrunkMesh;
    UPROPERTY(Transient) TObjectPtr<USplineMeshComponent> Jacket;
    FTimerHandle RetryHandle;
    bool bActive = false;
    /** Registers with the network, locks outlets and starts watching both ends. Needs both anchors resolved. */
    void Activate();
    /** Used when the far end is a pole or outlet built in the same action as the cable. */
    void SetEndAnchor(const FMulticoreAnchor& End);
    /** When either end is deleted the cable goes with it. */
    UFUNCTION() void OnAnchorDestroyed(AActor* Gone);
    /** Fills (or restores) the standard-cable capacity of the outlet at an anchor so vanilla lines cannot join a multicore outlet. */
    static void SetOutletLocked(const AActor* Outlet, bool bLocked);
    /** True if a standard (non-hidden) power line is attached to this outlet. */
    static bool OutletHasStandardLine(const AActor* Outlet);

    UFUNCTION() void OnRep_Anchors();
    /** Rebuild spline only when a span or attachment changes. Blueprint supplies mesh and sag. */
    UFUNCTION(BlueprintImplementableEvent) void RebuildGeometry(const FVector& StartWorld, const FVector& EndWorld);
    void ResolveAndRebuild();

    void Initialise(const FMulticoreAnchor& A, const FMulticoreAnchor& B);

    /** World position and outward direction of the cable port on an anchor: the top socket of a box, the connection port of an outlet. */
    static bool GetAnchorFrame(const FMulticoreAnchor& Anchor, FVector& OutLocation, FVector& OutDirection);
    /** Cable thickness relative to the art mesh (3x as requested). */
    static constexpr float ThicknessScale = 3.0f;
    /** Shapes a spline mesh as an arch from one port to the other. */
    static void ShapeSpline(USplineMeshComponent* S, const FVector& A, const FVector& DirA, const FVector& B, const FVector& DirB);
};

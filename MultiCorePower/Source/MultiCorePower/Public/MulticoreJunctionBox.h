#pragma once
#include "CoreMinimal.h"
#include "Buildables/FGBuildable.h"
#include "MulticoreAnchor.h"
#include "MulticoreJunctionBox.generated.h"

class UFGPowerConnectionComponent;
class UMulticoreSocketComponent;
class UStaticMeshComponent;

/**
 * 16 visible vanilla terminals (Terminal01..16, wire-targetable) and 16 private hidden bridges (Bridge01..16).
 * Meshes and terminal transforms are set in the Blueprint child; components are created here by stable name.
 */
UCLASS(Blueprintable)
class MULTICOREPOWER_API AMulticoreJunctionBox : public AFGBuildable
{
    GENERATED_BODY()
public:
    AMulticoreJunctionBox();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    virtual void Dismantle_Implementation() override;

    /** Stable ID, generated once and saved. Lower ID wins bridge election. */
    UPROPERTY(SaveGame, Replicated, BlueprintReadOnly) FGuid BoxId;

    /** Everything on the panel (housing, terminals, bridges, trunk socket) hangs off this, so a Blueprint child can raise the whole panel onto a post. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Multicore") TObjectPtr<USceneComponent> PanelRoot;
    /** Housing mesh; assigned in the Blueprint child. Terminal positions come from the art kit (SocketPositions.csv). */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Multicore") TObjectPtr<UStaticMeshComponent> BodyMesh;
    /** Optional post for the free-standing version. Left empty on the wall-mounted version. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Multicore") TObjectPtr<UStaticMeshComponent> PostMesh;

    UFGPowerConnectionComponent* GetTerminal(int32 Index) const;
    UFGPowerConnectionComponent* GetBridge(int32 Index) const;
    UMulticoreSocketComponent* GetTrunkSocket() const { return TrunkSocket; }

    /** Ordinary wire presence on a terminal, derived from native wires. */
    UFUNCTION(BlueprintPure) bool HasLocalWire(int32 Index) const;
    UFUNCTION(BlueprintPure) bool IsCoreLive(int32 Index) const;

    /** Server-published per-core state for the panel (clients cannot read native power state reliably). */
    UPROPERTY(ReplicatedUsing=OnRep_Status, BlueprintReadOnly) EMulticoreRouteState RouteState = EMulticoreRouteState::OpenEnd;
    UPROPERTY(Replicated, BlueprintReadOnly) TArray<EMulticoreCoreState> CoreStates;
    UPROPERTY(Replicated, BlueprintReadOnly) FString DestinationLabel;
    UFUNCTION() void OnRep_Status();
    UFUNCTION(BlueprintImplementableEvent) void OnStatusChanged();

    void PublishStatus(EMulticoreRouteState State, const TArray<EMulticoreCoreState>& Cores, const FString& Destination);

protected:
    UPROPERTY() TArray<TObjectPtr<UFGPowerConnectionComponent>> Terminals;
    UPROPERTY() TArray<TObjectPtr<UFGPowerConnectionComponent>> Bridges;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UMulticoreSocketComponent> TrunkSocket;
};

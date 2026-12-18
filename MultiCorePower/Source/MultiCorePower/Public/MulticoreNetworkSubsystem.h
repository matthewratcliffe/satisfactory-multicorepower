#pragma once
#include "CoreMinimal.h"
#include "Subsystem/ModSubsystem.h"
#include "FGSaveInterface.h"
#include "MulticorePathLogic.h"
#include "MulticoreNetworkSubsystem.generated.h"

class AMulticoreJunctionBox;
class AMulticoreSpan;

/** Server-only authority over topology. Never creates links on a client. */
UCLASS()
class MULTICOREPOWER_API AMulticoreNetworkSubsystem : public AModSubsystem, public IFGSaveInterface
{
    GENERATED_BODY()
public:
    static AMulticoreNetworkSubsystem* Get(const UObject* WorldContext);

    // IFGSaveInterface
    virtual bool ShouldSave_Implementation() const override { return true; }
    virtual void PostLoadGame_Implementation(int32 SaveVersion, int32 GameVersion) override;

    void RegisterBox(AMulticoreJunctionBox* Box);
    void RegisterSpan(AMulticoreSpan* Span);
    void OnBoxRemoved(AMulticoreJunctionBox* Box);
    void OnSpanRemoved(AMulticoreSpan* Span);

    /** Stable ID for a box or vanilla outlet. Outlets are registered here, never identified by coordinates. */
    FGuid GetOwnerId(const AActor* InOwner);

    /** Server validation for a construction request. Empty string = legal. Consumes nothing. */
    EMulticoreReject ValidateNewSpan(const FMulticoreAnchor& A, const FMulticoreAnchor& B, float MaxReachCm) const;
    /** First-click check: is this anchor usable at all (supported, loaded, has capacity)? */
    EMulticoreReject ValidateAnchor(const FMulticoreAnchor& A) const;

    /** Reconcile every route touching these owners (old and new endpoint sets). */
    void ReconcileAround(const TArray<FGuid>& Owners);

    UPROPERTY(SaveGame) int32 SchemaVersion = 1;

    /** Playtest switch: make both recipes available as soon as a save loads, without researching the milestone. Turn off for release. */
    UPROPERTY(EditDefaultsOnly, Category="Multicore") bool bAutoUnlockRecipesForPlaytest = false;

    virtual void BeginPlay() override;

private:
    void ReconcileRoute(const FGuid& Start);
    void DisconnectRoute(const FMulticorePathResult& R);
    void RemoveAllOwnedLinks(AMulticoreJunctionBox* Box, const FString& RouteId);
    AActor* FindOwner(const FGuid& Id) const;
    bool IsBoxId(const FGuid& Id) const;
    TArray<FMulticoreEdge> BuildEdges() const;

    /** Persisted so outlet identity survives reload. Key = owner object path. */
    UPROPERTY(SaveGame) TMap<FSoftObjectPath, FGuid> OwnerIds;
    UPROPERTY(Transient) TMap<FGuid, TWeakObjectPtr<AMulticoreJunctionBox>> Boxes;
    UPROPERTY(Transient) TMap<FGuid, TWeakObjectPtr<AMulticoreSpan>> Spans;
    bool bRestored = false;
};

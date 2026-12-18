#include "MulticoreNetworkSubsystem.h"
#include "MulticorePower.h"
#include "MulticoreJunctionBox.h"
#include "MulticoreSpan.h"
#include "MulticoreCircuitAdapter.h"
#include "FGPowerConnectionComponent.h"
#include "Subsystem/SubsystemActorManager.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "FGRecipeManager.h"
#include "FGRecipe.h"
#include "FGSchematic.h"
#include "FGSchematicManager.h"
#include "TimerManager.h"

AMulticoreNetworkSubsystem* AMulticoreNetworkSubsystem::Get(const UObject* Ctx)
{
    UWorld* W = GEngine ? GEngine->GetWorldFromContextObject(Ctx, EGetWorldErrorMode::ReturnNull) : nullptr;
    USubsystemActorManager* M = W ? W->GetSubsystem<USubsystemActorManager>() : nullptr;
    return M ? M->GetSubsystemActor<AMulticoreNetworkSubsystem>() : nullptr;
}

FGuid AMulticoreNetworkSubsystem::GetOwnerId(const AActor* InOwner)
{
    if (!InOwner) return FGuid();
    if (const AMulticoreJunctionBox* B = Cast<AMulticoreJunctionBox>(InOwner)) return B->BoxId;
    const FSoftObjectPath P(InOwner);
    if (FGuid* G = OwnerIds.Find(P)) return *G;
    return OwnerIds.Add(P, FGuid::NewGuid());
}

bool AMulticoreNetworkSubsystem::IsBoxId(const FGuid& Id) const { return Boxes.Contains(Id); }

AActor* AMulticoreNetworkSubsystem::FindOwner(const FGuid& Id) const
{
    if (const TWeakObjectPtr<AMulticoreJunctionBox>* B = Boxes.Find(Id)) return B->Get();
    for (const TPair<FSoftObjectPath, FGuid>& P : OwnerIds) if (P.Value == Id) return Cast<AActor>(P.Key.ResolveObject());
    return nullptr;
}

TArray<FMulticoreEdge> AMulticoreNetworkSubsystem::BuildEdges() const
{
    TArray<FMulticoreEdge> E;
    for (const auto& P : Spans)
    {
        const AMulticoreSpan* S = P.Value.Get();
        if (!S) continue;
        const AActor* A = S->AnchorA.Owner.Get(); const AActor* B = S->AnchorB.Owner.Get();
        if (!A || !B) continue;
        auto IdOf = [this](const AActor* O) { if (auto* Box = Cast<AMulticoreJunctionBox>(O)) return Box->BoxId; const FGuid* G = OwnerIds.Find(FSoftObjectPath(O)); return G ? *G : FGuid(); };
        E.Add({S->SpanId, IdOf(A), IdOf(B)});
    }
    return E;
}

EMulticoreReject AMulticoreNetworkSubsystem::ValidateAnchor(const FMulticoreAnchor& A) const
{
    const AActor* O = A.Owner.Get();
    if (!O) return EMulticoreReject::Unloaded;
    auto Const = const_cast<AMulticoreNetworkSubsystem*>(this);
    return MulticorePath::CheckOwner(Const->GetOwnerId(O), BuildEdges(), [this](const FGuid& G) { return IsBoxId(G); });
}

EMulticoreReject AMulticoreNetworkSubsystem::ValidateNewSpan(const FMulticoreAnchor& A, const FMulticoreAnchor& B, float MaxReachCm) const
{
    const AActor* OA = A.Owner.Get(); const AActor* OB = B.Owner.Get();
    if (!OA || !OB) return EMulticoreReject::Unloaded;
    if (FVector::Dist(OA->GetActorLocation(), OB->GetActorLocation()) > MaxReachCm) return EMulticoreReject::OutOfReach;
    auto Const = const_cast<AMulticoreNetworkSubsystem*>(this);
    return MulticorePath::CheckNewSpan(Const->GetOwnerId(OA), Const->GetOwnerId(OB), BuildEdges(), [this](const FGuid& G) { return IsBoxId(G); });
}

void AMulticoreNetworkSubsystem::RegisterBox(AMulticoreJunctionBox* Box)
{
    Boxes.Add(Box->BoxId, Box);
    ReconcileAround({Box->BoxId});
}

void AMulticoreNetworkSubsystem::RegisterSpan(AMulticoreSpan* Span)
{
    Spans.Add(Span->SpanId, Span);
    ReconcileAround({GetOwnerId(Span->AnchorA.Owner.Get()), GetOwnerId(Span->AnchorB.Owner.Get())});
}

void AMulticoreNetworkSubsystem::PostLoadGame_Implementation(int32, int32)
{
    // Native links may already be restored from save. Reconcile only compares and fills gaps; it never blindly clears.
    bRestored = true;
    TArray<FGuid> All; Boxes.GetKeys(All);
    ReconcileAround(All);
}

void AMulticoreNetworkSubsystem::OnSpanRemoved(AMulticoreSpan* Span)
{
    const FGuid A = GetOwnerId(Span->AnchorA.Owner.Get()), B = GetOwnerId(Span->AnchorB.Owner.Get());
    // Disconnect the OLD path first (edges still include this span), then drop it and reconcile the two halves.
    ReconcileRoute(A);
    Spans.Remove(Span->SpanId);
    ReconcileAround({A, B});
}

void AMulticoreNetworkSubsystem::OnBoxRemoved(AMulticoreJunctionBox* Box)
{
    const FString Id = Box->BoxId.ToString();
    RemoveAllOwnedLinks(Box, Id);   // disconnect before references are released
    TArray<FGuid> Incident;
    for (auto& P : Spans)
        if (AMulticoreSpan* S = P.Value.Get())
            if (GetOwnerId(S->AnchorA.Owner.Get()) == Box->BoxId || GetOwnerId(S->AnchorB.Owner.Get()) == Box->BoxId)
                Incident.Add(P.Key);
    for (const FGuid& G : Incident)
        if (AMulticoreSpan* S = Spans[G].Get()) S->Execute_Dismantle(S);   // standard flow refunds each span once
    Boxes.Remove(Box->BoxId);
}

void AMulticoreNetworkSubsystem::ReconcileAround(const TArray<FGuid>& Owners)
{
    TSet<FGuid> Done;
    for (const FGuid& O : Owners)
    {
        if (!O.IsValid() || Done.Contains(O)) continue;
        ReconcileRoute(O);
        const FMulticorePathResult R = MulticorePath::Analyse(O, BuildEdges(), [this](const FGuid& G) { return IsBoxId(G); });
        Done.Add(O);
    }
}

void AMulticoreNetworkSubsystem::RemoveAllOwnedLinks(AMulticoreJunctionBox* Box, const FString& RouteId)
{
    // Only links on this mod's private bridges. Never clear a visible socket.
    for (int32 i = 0; i < Multicore::NumCores; ++i)
    {
        UFGCircuitConnectionComponent* Br = Box->GetBridge(i);
        TArray<UFGCircuitConnectionComponent*> Links;
        FMulticoreCircuitAdapter::GetOwnedLinks(Br, Links);
        for (UFGCircuitConnectionComponent* L : Links) FMulticoreCircuitAdapter::RemoveOwnedLink(Br, L, RouteId, i + 1);
    }
}

void AMulticoreNetworkSubsystem::DisconnectRoute(const FMulticorePathResult&) {}

void AMulticoreNetworkSubsystem::ReconcileRoute(const FGuid& Start)
{
    const TArray<FMulticoreEdge> Edges = BuildEdges();
    const FMulticorePathResult R = MulticorePath::Analyse(Start, Edges, [this](const FGuid& G) { return IsBoxId(G); });

    // Gather boxes in this component for bridge cleanup / status.
    TSet<FGuid> Nodes; for (const FMulticoreEdge& e : Edges) { Nodes.Add(e.A); Nodes.Add(e.B); }
    Nodes.Add(Start);
    TSet<FGuid> Comp; TArray<FGuid> St{Start};
    while (St.Num()) { FGuid N = St.Pop(); if (Comp.Contains(N)) continue; Comp.Add(N); for (auto& e : Edges) if (e.A == N) St.Add(e.B); else if (e.B == N) St.Add(e.A); }

    TArray<AMulticoreJunctionBox*> CompBoxes;
    for (const FGuid& N : Comp) if (auto* B = Boxes.FindRef(N).Get()) CompBoxes.Add(B);

    const FString RouteId = Start.ToString();
    auto Publish = [&](EMulticoreRouteState State, const FString& Dest)
    {
        for (AMulticoreJunctionBox* B : CompBoxes)
        {
            TArray<EMulticoreCoreState> Cs; Cs.Init(EMulticoreCoreState::Unused, Multicore::NumCores);
            for (int32 i = 0; i < Multicore::NumCores; ++i)
                Cs[i] = B->IsCoreLive(i) ? EMulticoreCoreState::Live : (B->HasLocalWire(i) ? EMulticoreCoreState::Idle : EMulticoreCoreState::Unused);
            B->PublishStatus(State, Cs, Dest);
        }
    };

    if (R.State != EMulticoreRouteState::Complete)
    {
        // Not a complete path: nothing may be bridged. Remove obsolete owned links before anything else.
        for (AMulticoreJunctionBox* B : CompBoxes) RemoveAllOwnedLinks(B, RouteId);
        for (AMulticoreJunctionBox* B : CompBoxes)
            for (int32 i = 0; i < Multicore::NumCores; ++i)
            { TArray<UFGCircuitConnectionComponent*> L; FMulticoreCircuitAdapter::GetOwnedLinks(B->GetBridge(i), L);
              if (L.Num()) { UE_LOG(LogMulticore, Error, TEXT("Cleanup left %d links route=%s core=%d"), L.Num(), *RouteId, i + 1); Publish(EMulticoreRouteState::Fault, TEXT("Fault")); return; } }
        Publish(R.State, R.Reason);
        return;
    }

    AMulticoreJunctionBox* A = Boxes.FindRef(R.BoxLow).Get();   // elected: lower persistent ID
    AMulticoreJunctionBox* B = Boxes.FindRef(R.BoxHigh).Get();
    if (!A || !B) { Publish(EMulticoreRouteState::OpenEnd, TEXT("Open end")); return; }   // pending, not missing: leave links alone

    // The non-elected box must own no links.
    RemoveAllOwnedLinks(B, RouteId);
    for (int32 i = 0; i < Multicore::NumCores; ++i)
    {
        UFGCircuitConnectionComponent* H = A->GetBridge(i);
        const bool ok = FMulticoreCircuitAdapter::EnsureLink(H, A->GetTerminal(i), RouteId, i + 1)
                     && FMulticoreCircuitAdapter::EnsureLink(H, B->GetTerminal(i), RouteId, i + 1);
        if (!ok)
        {
            RemoveAllOwnedLinks(A, RouteId);
            RemoveAllOwnedLinks(B, RouteId);
            Publish(EMulticoreRouteState::Fault, TEXT("Fault"));
            return;
        }
    }
    Publish(EMulticoreRouteState::Complete, TEXT("Complete"));
}

void AMulticoreNetworkSubsystem::BeginPlay()
{
    Super::BeginPlay();
    if (!HasAuthority()) return;
    // The recipe and schematic managers may not be ready on the first frame of a load, so wait briefly.
    FTimerHandle Handle;
    GetWorldTimerManager().SetTimer(Handle, [this]()
    {
        AFGRecipeManager* Recipes = AFGRecipeManager::Get(this);
        if (!Recipes) return;
        TArray<TSubclassOf<UFGRecipe>> Ours;
        for (const TCHAR* Path : { TEXT("/MultiCorePower/Recipes/Recipe_MC_JunctionBoxWall.Recipe_MC_JunctionBoxWall_C"),
                                   TEXT("/MultiCorePower/Recipes/Recipe_MC_JunctionBoxStanding.Recipe_MC_JunctionBoxStanding_C"),
                                   TEXT("/MultiCorePower/Recipes/Recipe_MC_Trunk.Recipe_MC_Trunk_C") })
            if (UClass* C = LoadClass<UFGRecipe>(nullptr, Path)) Ours.Add(C);

        if (bAutoUnlockRecipesForPlaytest)
        {
            Recipes->AddAvailableRecipes(Ours);
            UE_LOG(LogMulticore, Log, TEXT("Playtest: MultiCore recipes made available"));
            return;
        }
        // Normal behaviour: recipes come only from the milestone. Undo any earlier playtest unlock saved in this game.
        AFGSchematicManager* Schematics = AFGSchematicManager::Get(this);
        UClass* Milestone = LoadClass<UFGSchematic>(nullptr, TEXT("/MultiCorePower/Schematics/Schematic_MC_MultiCore.Schematic_MC_MultiCore_C"));
        if (Schematics && Milestone && !Schematics->IsSchematicPurchased(Milestone))
        {
            Recipes->RemoveAvailableRecipes(Ours);
            UE_LOG(LogMulticore, Log, TEXT("MultiCore recipes removed until the milestone is purchased"));
        }
    }, 3.0f, false);
}

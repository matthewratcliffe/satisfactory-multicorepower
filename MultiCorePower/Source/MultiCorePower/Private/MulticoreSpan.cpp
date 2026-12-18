#include "MulticoreSpan.h"
#include "MulticorePower.h"
#include "MulticoreNetworkSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "Components/SplineMeshComponent.h"
#include "MulticoreJunctionBox.h"
#include "MulticoreSocketComponent.h"
#include "FGPowerConnectionComponent.h"
#include "EngineUtils.h"
#include "Hologram/FGHologram.h"

AMulticoreSpan::AMulticoreSpan() { bReplicates = true; }

void AMulticoreSpan::Initialise(const FMulticoreAnchor& A, const FMulticoreAnchor& B)
{
    AnchorA = A; AnchorB = B;
    if (!SpanId.IsValid()) SpanId = FGuid::NewGuid();
}

void AMulticoreSpan::BeginPlay()
{
    Super::BeginPlay();
    ResolveAndRebuild();   // late joiners rebuild the jacket from replicated anchors
    if (HasAuthority() && AnchorA.Owner.Get() && AnchorB.Owner.Get()) Activate();
}

void AMulticoreSpan::Activate()
{
    if (bActive) return;
    bActive = true;
    if (AMulticoreNetworkSubsystem* Net = AMulticoreNetworkSubsystem::Get(this)) Net->RegisterSpan(this);
    for (const FMulticoreAnchor* Anc : { &AnchorA, &AnchorB })
        if (AActor* O = Anc->Owner.Get())
        {
            SetOutletLocked(O, true);
            O->OnDestroyed.AddUniqueDynamic(this, &AMulticoreSpan::OnAnchorDestroyed);
        }
}

void AMulticoreSpan::SetEndAnchor(const FMulticoreAnchor& End)
{
    AnchorB = End;
    ResolveAndRebuild();
    if (HasAuthority() && AnchorA.Owner.Get() && AnchorB.Owner.Get()) Activate();
}

void AMulticoreSpan::OnAnchorDestroyed(AActor*)
{
    if (!IsActorBeingDestroyed()) Destroy();
}

namespace { TMap<TWeakObjectPtr<UFGPowerConnectionComponent>, int32> GSavedMax; }

bool AMulticoreSpan::OutletHasStandardLine(const AActor* Outlet)
{
    if (!Outlet || Outlet->IsA<AMulticoreJunctionBox>()) return false;
    TArray<UFGPowerConnectionComponent*> Ports;
    Outlet->GetComponents<UFGPowerConnectionComponent>(Ports);
    for (UFGPowerConnectionComponent* P : Ports) if (P && P->GetNumConnections() > 0) return true;
    return false;
}

void AMulticoreSpan::SetOutletLocked(const AActor* Outlet, bool bLocked)
{
    if (!Outlet || Outlet->IsA<AMulticoreJunctionBox>()) return;
    TArray<UFGPowerConnectionComponent*> Ports;
    Outlet->GetComponents<UFGPowerConnectionComponent>(Ports);
    FIntProperty* Prop = CastField<FIntProperty>(UFGPowerConnectionComponent::StaticClass()->FindPropertyByName(TEXT("mMaxNumConnectionLinks")));
    if (!Prop) { UE_LOG(LogMulticore, Warning, TEXT("mMaxNumConnectionLinks not found; outlet cannot be locked")); return; }
    for (UFGPowerConnectionComponent* P : Ports)
    {
        if (!P) continue;
        if (bLocked)
        {
            if (!GSavedMax.Contains(P)) GSavedMax.Add(P, Prop->GetPropertyValue_InContainer(P));
            Prop->SetPropertyValue_InContainer(P, P->GetNumConnections());   // full: vanilla lines are refused
        }
        else if (const int32* Old = GSavedMax.Find(P))
        {
            Prop->SetPropertyValue_InContainer(P, *Old);
            GSavedMax.Remove(P);
        }
    }
}

void AMulticoreSpan::EndPlay(const EEndPlayReason::Type Reason)
{
    if (HasAuthority() && Reason == EEndPlayReason::Destroyed)
    {
        if (AMulticoreNetworkSubsystem* Net = AMulticoreNetworkSubsystem::Get(this)) Net->OnSpanRemoved(this);
        // Unlock an outlet only if no other span still uses it.
        for (const FMulticoreAnchor* Anc : { &AnchorA, &AnchorB })
        {
            const AActor* O = Anc->Owner.Get();
            bool bUsed = false;
            for (TActorIterator<AMulticoreSpan> It(GetWorld()); It && !bUsed; ++It)
                if (*It != this && !It->IsActorBeingDestroyed() && (It->AnchorA.Owner == Anc->Owner || It->AnchorB.Owner == Anc->Owner)) bUsed = true;
            if (!bUsed) SetOutletLocked(O, false);
        }
    }
    Super::EndPlay(Reason);
}

void AMulticoreSpan::Dismantle_Implementation() { Super::Dismantle_Implementation(); }

void AMulticoreSpan::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AMulticoreSpan, SpanId);
    DOREPLIFETIME(AMulticoreSpan, AnchorA);
    DOREPLIFETIME(AMulticoreSpan, AnchorB);
    DOREPLIFETIME(AMulticoreSpan, RouteState);
}

void AMulticoreSpan::OnRep_Anchors() { ResolveAndRebuild(); }

bool AMulticoreSpan::GetAnchorFrame(const FMulticoreAnchor& Anchor, FVector& Loc, FVector& Dir)
{
    const AActor* O = Anchor.Owner.Get();
    if (!O) return false;
    if (O->IsA<AFGHologram>())   // preview of a pole or outlet that will be built with the cable
    {
        Loc = O->GetActorLocation();
        Dir = Anchor.AttachmentKey == FName(TEXT("W")) ? O->GetActorForwardVector() * 0.1f : FVector::UpVector;
        return true;
    }
    if (const AMulticoreJunctionBox* Box = Cast<AMulticoreJunctionBox>(O))
    {
        const USceneComponent* Sock = Box->GetTrunkSocket();
        Loc = Sock->GetComponentLocation(); Dir = Sock->GetUpVector();
        return true;
    }
    TArray<UFGPowerConnectionComponent*> Ports;
    O->GetComponents<UFGPowerConnectionComponent>(Ports);
    if (Ports.Num() > 0)
    {
        int32 Index = (Anchor.AttachmentKey == FName(TEXT("B")) && Ports.Num() > 1) ? 1 : 0;
        if (!O->GetClass()->GetName().Contains(TEXT("Wall")))   // standing poles may expose several ports: use the highest, at the top
            for (int32 i = 0; i < Ports.Num(); ++i)
                if (Ports[i]->GetComponentLocation().Z > Ports[Index]->GetComponentLocation().Z) Index = i;
        Loc = Ports[Index]->GetComponentLocation();
        // Wall outlets: short tangent along the port so the cable lies flat to the wall. Standing poles: leave upward.
        Dir = O->GetClass()->GetName().Contains(TEXT("Wall")) ? Ports[Index]->GetForwardVector() * 0.1f : FVector::UpVector;
        return true;
    }
    Loc = O->GetActorLocation(); Dir = O->GetActorUpVector();
    return true;
}

void AMulticoreSpan::ShapeSpline(USplineMeshComponent* S, const FVector& A, const FVector& DirA, const FVector& B, const FVector& DirB)
{
    // Spline meshes live in the component's local space; keep it at the start so tangents are simple.
    S->SetWorldLocation(A);
    const float Len = FVector::Dist(A, B);
    const float K = FMath::Clamp(Len * 0.6f, 60.f, 500.f);
    S->SetStartAndEnd(FVector::ZeroVector, DirA * K, B - A, -DirB * K);   // direction length (1 box, 0.1 outlet) scales the bend
    S->SetStartScale(FVector2D(ThicknessScale, ThicknessScale));
    S->SetEndScale(FVector2D(ThicknessScale, ThicknessScale));
}

void AMulticoreSpan::ResolveAndRebuild()
{
    FVector Start, StartDir, End, EndDir;
    if (!GetAnchorFrame(AnchorA, Start, StartDir) || !GetAnchorFrame(AnchorB, End, EndDir))
    {
        // Anchors not streamed in yet: try again shortly.
        if (GetWorld()) GetWorldTimerManager().SetTimer(RetryHandle, this, &AMulticoreSpan::ResolveAndRebuild, 1.0f, false);
        return;
    }
    RebuildGeometry(Start, End);
    if (!TrunkMesh) { UE_LOG(LogMulticore, Warning, TEXT("Span has no TrunkMesh")); return; }
    if (!Jacket)
    {
        Jacket = NewObject<USplineMeshComponent>(this, TEXT("Jacket"));
        Jacket->SetMobility(EComponentMobility::Movable);
        Jacket->SetStaticMesh(TrunkMesh);
        Jacket->SetForwardAxis(ESplineMeshAxis::X);
        Jacket->SetCollisionProfileName(TEXT("BlockAll"));
        Jacket->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Jacket->SetCollisionResponseToAllChannels(ECR_Block);
        Jacket->RegisterComponent();
        Jacket->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
    }
    ShapeSpline(Jacket, Start, StartDir, End, EndDir);
    Jacket->SetVisibility(true);
    Jacket->UpdateBounds();
    Jacket->RecreatePhysicsState();
}

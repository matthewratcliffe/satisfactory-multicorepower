#include "MulticoreHologram.h"
#include "MulticorePower.h"
#include "MulticoreJunctionBox.h"
#include "MulticoreSocketComponent.h"
#include "MulticoreSpan.h"
#include "MulticoreNetworkSubsystem.h"
#include "MulticoreDisqualifiers.h"
#include "Buildables/FGBuildablePowerPole.h"
#include "Components/SplineMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstance.h"
#include "FGOutlineComponent.h"
#include "FGRecipe.h"
#include "EngineUtils.h"
#include "FGPowerConnectionComponent.h"
#include "FGBlueprintFunctionLibrary.h"
#include "UObject/ConstructorHelpers.h"

AMulticoreHologram::AMulticoreHologram()
{
    static ConstructorHelpers::FObjectFinder<UMaterialInstance> Valid(TEXT("/Game/FactoryGame/Equipment/BuildGun/Material/Hologram_Blue_Inst.Hologram_Blue_Inst"));
    static ConstructorHelpers::FObjectFinder<UMaterialInstance> Invalid(TEXT("/Game/FactoryGame/Equipment/BuildGun/Material/Hologram_Red_Inst.Hologram_Red_Inst"));
    if (Valid.Succeeded())   mValidPlacementMaterial = Valid.Object;
    if (Invalid.Succeeded()) mInvalidPlacementMaterial = Invalid.Object;
}

bool AMulticoreHologram::ResolveAnchor(const FHitResult& Hit, FMulticoreAnchor& Out) const
{
    Out = FMulticoreAnchor();
    AActor* Target = Hit.GetActor();
    if (!Target) return false;
    if (Target == WallChild || Target == PoleChild) return false;   // our own proposed connector is not a target
    // Aiming at the wall or ground right next to an existing connector counts as aiming at that connector.
    if (!Target->IsA<AMulticoreJunctionBox>() && !Target->IsA<AFGBuildablePowerPole>() && GetWorld())
    {
        AActor* Near = nullptr; float Best = 150.f, Closest = 1e9f; int32 Count = 0;
        for (TActorIterator<AFGBuildablePowerPole> It(GetWorld()); It; ++It)
        {
            ++Count;
            // Measure to the nearest power port as well as the origin: the origin can sit well behind the visible part.
            float D = FVector::Dist(It->GetActorLocation(), Hit.ImpactPoint);
            TArray<UFGPowerConnectionComponent*> Ports; It->GetComponents<UFGPowerConnectionComponent>(Ports);
            for (const UFGPowerConnectionComponent* P : Ports) D = FMath::Min(D, (float)FVector::Dist(P->GetComponentLocation(), Hit.ImpactPoint));
            Closest = FMath::Min(Closest, D);
            if (D < Best && !It->GetClass()->GetName().Contains(TEXT("Tower"))) { Best = D; Near = *It; }
        }
        static int32 LastCount = -1;
        if (Count != LastCount) { LastCount = Count; UE_LOG(LogMulticore, Log, TEXT("Aim: %d loaded power poles/outlets, nearest %.0f cm from aim point"), Count, Closest); }
        if (Near) { FHitResult Fake = Hit; Fake.HitObjectHandle = FActorInstanceHandle(Near); return ResolveAnchor(Fake, Out); }
    }
    if (const AMulticoreJunctionBox* Box = Cast<AMulticoreJunctionBox>(Target))
    {
        Out = Box->GetTrunkSocket()->MakeAnchor();
        return true;
    }
    if (Target->IsA<AFGBuildablePowerPole>())
    {
        const FString Name = Target->GetClass()->GetName();
        if (Name.Contains(TEXT("Tower"))) return false;   // wall outlets and ordinary poles, not towers
        Out.Owner = Target;
        Out.AttachmentKey = TEXT("A");
        // A double outlet has two faces. Capacity is per outlet (two spans in total, any mix of faces), so the face only
        // chooses the physical snap position. ASSUMPTION: the faces are on opposite sides of the actor's forward axis.
        if (Name.Contains(TEXT("Double")))
        {
            const FVector Local = Hit.ImpactPoint - Target->GetActorLocation();
            Out.AttachmentKey = FVector::DotProduct(Local, Target->GetActorForwardVector()) >= 0.0 ? FName(TEXT("A")) : FName(TEXT("B"));
        }
        return true;
    }
    return false;
}

bool AMulticoreHologram::IsValidHitResult(const FHitResult& Hit) const { return Hit.GetActor() != nullptr; }

bool AMulticoreHologram::TrySnapToActor(const FHitResult& Hit)
{
    FMulticoreAnchor Found;
    HoverAnchor = ResolveAnchor(Hit, Found) ? Found : FMulticoreAnchor();
    if (HoverAnchor.IsSet()) { HoverFrame = GFrameCounter; DisableEndChildren(); }   // a real connector is aimed at: no proposal
    static FString LastSnap;
    const FString Now = FString::Printf(TEXT("hit=%s class=%s -> anchor=%d"), Hit.GetActor() ? *Hit.GetActor()->GetName() : TEXT("none"),
        Hit.GetActor() ? *Hit.GetActor()->GetClass()->GetName() : TEXT("-"), HoverAnchor.IsSet() ? 1 : 0);
    if (Now != LastSnap) { LastSnap = Now; UE_LOG(LogMulticore, Log, TEXT("Snap: %s"), *Now); }
    return HoverAnchor.IsSet();
}

void AMulticoreHologram::SetHologramLocationAndRotation(const FHitResult& Hit)
{
    // The build gun calls TrySnapToActor with its own hit (which can be the outlet itself) just before this. Do not wipe a
    // result found this frame just because this call's hit is the wall behind it.
    {
        FMulticoreAnchor Found;
        if (ResolveAnchor(Hit, Found)) { HoverAnchor = Found; HoverFrame = GFrameCounter; DisableEndChildren(); }
        else if (HoverFrame != GFrameCounter) HoverAnchor = FMulticoreAnchor();
    }
    Super::SetHologramLocationAndRotation(Hit);
    // The hologram actor sits on the start anchor once chosen, else on whatever is being aimed at.
    FVector P, D;
    if (AMulticoreSpan::GetAnchorFrame(StartAnchor, P, D) || AMulticoreSpan::GetAnchorFrame(HoverAnchor, P, D)) SetActorLocation(P);
    {   // Diagnostic: log what is being aimed at whenever it changes, to debug targeting from FactoryGame.log.
        static FString LastLog;
        const FString Now = FString::Printf(TEXT("hit=%s class=%s start=%d hover=%d child=%d reject=%d"),
            Hit.GetActor() ? *Hit.GetActor()->GetName() : TEXT("none"), Hit.GetActor() ? *Hit.GetActor()->GetClass()->GetName() : TEXT("-"),
            StartAnchor.IsSet() ? 1 : 0, HoverAnchor.IsSet() ? 1 : 0, bEndIsChild ? 1 : 0, (int32)LastReject);
        if (Now != LastLog) { LastLog = Now; UE_LOG(LogMulticore, Log, TEXT("Aim: %s"), *Now); }
    }
    // After the parent has placed itself: the base class may reposition children, which would undo the wall alignment.
    UpdateEndChild(Hit);
    if (HoverAnchor.Owner.IsValid() && HoverAnchor.Owner->IsA<AFGHologram>()) {}
    UpdatePreview();
    UpdateHighlight();
}

void AMulticoreHologram::DisableEndChildren()
{
    bEndIsChild = false;
    if (WallChild) WallChild->SetDisabled(true);
    if (PoleChild) PoleChild->SetDisabled(true);
}

void AMulticoreHologram::UpdateEndChild(const FHitResult& Hit)
{
    if (Hit.GetActor() && (Hit.GetActor() == WallChild || Hit.GetActor() == PoleChild) && bEndIsChild)
        return;   // the trace hit our own proposed connector: keep it exactly where it is instead of rebuilding it
    bEndIsChild = false;
    const bool bWant = StartAnchor.IsSet() && !HoverAnchor.IsSet() && Hit.bBlockingHit;
    const bool bWall = bWant && FMath::Abs(Hit.ImpactNormal.Z) < 0.5f;
    auto Make = [this, &Hit](TObjectPtr<AFGHologram>& Slot, const TCHAR* RecipePath, const TCHAR* Name) {
        if (Slot) return;
        TSubclassOf<UFGRecipe> Recipe = LoadClass<UFGRecipe>(nullptr, RecipePath);
        if (!Recipe) { UE_LOG(LogMulticore, Warning, TEXT("Recipe %s missing"), RecipePath); return; }
        Slot = SpawnChildHologramFromRecipe(this, FName(Name), Recipe, GetOwner() ? GetOwner() : this, Hit.ImpactPoint);
    };
    if (bWant)
    {
        if (bWall) Make(WallChild, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_PowerPoleWall.Recipe_PowerPoleWall_C"), TEXT("MCEndWall"));
        else       Make(PoleChild, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_PowerPoleMk1.Recipe_PowerPoleMk1_C"), TEXT("MCEndPole"));
    }
    AFGHologram* Active = bWant ? (bWall ? WallChild.Get() : PoleChild.Get()) : nullptr;
    if (WallChild) WallChild->SetDisabled(WallChild != Active);
    if (PoleChild) PoleChild->SetDisabled(PoleChild != Active);
    if (!Active) return;
    // Same sequence the build gun runs for any hologram: validity, snap, place, post-place.
    if (Active->IsValidHitResult(Hit)) Active->TrySnapToActor(Hit);
    Active->SetHologramLocationAndRotation(Hit);
    Active->PostHologramPlacement(Hit, false);
    // Keep the connector's own snapping. Only if it still ended up not flat to the wall, correct the angle (position untouched).
    if (bWall && FVector::DotProduct(Active->GetActorForwardVector(), Hit.ImpactNormal.GetSafeNormal()) < 0.98f)
        Active->SetActorRotation(FRotationMatrix::MakeFromX(Hit.ImpactNormal).Rotator());
    bEndIsChild = true; bEndChildIsWall = bWall;
    HoverAnchor.Owner = Active;
    HoverAnchor.AttachmentKey = bWall ? FName(TEXT("W")) : FName(TEXT("P"));
}

AActor* AMulticoreHologram::Construct(TArray<AActor*>& OutChildren, FNetConstructionID Id)
{
    AActor* Result = Super::Construct(OutChildren, Id);
    if (AMulticoreSpan* Span = Cast<AMulticoreSpan>(Result))
        if (bEndIsChild)
            for (AActor* C : OutChildren)
                if (C && C->IsA<AFGBuildablePowerPole>())
                {
                    FMulticoreAnchor End; End.Owner = C; End.AttachmentKey = TEXT("A");
                    Span->SetEndAnchor(End);
                    break;
                }
    return Result;
}

void AMulticoreHologram::UpdateHighlight()
{
    UFGOutlineComponent* Outline = GetWorld() ? UFGOutlineComponent::Get(GetWorld()) : nullptr;
    if (!Outline) return;
    AActor* Now = HoverAnchor.Owner.Get();
    if (Now && Now->IsA<AFGHologram>()) Now = nullptr;
    if (HighlightedActor.Get() && HighlightedActor.Get() != Now) Outline->HideOutline(HighlightedActor.Get());
    HighlightedActor = Now;
    if (Now) Outline->ShowOutline(Now, LastReject == EMulticoreReject::None ? EOutlineColor::OC_HOLOGRAM : EOutlineColor::OC_INVALIDHOLOGRAM);
}

void AMulticoreHologram::Destroyed()
{
    if (AActor* A = HighlightedActor.Get())
        if (GetWorld()) if (UFGOutlineComponent* O = UFGOutlineComponent::Get(GetWorld())) O->HideOutline(A);
    Super::Destroyed();
}

float AMulticoreHologram::CurrentLengthCm() const
{
    FVector A, B, D;
    const FMulticoreAnchor& EndA = EndAnchor.IsSet() ? EndAnchor : HoverAnchor;
    return (AMulticoreSpan::GetAnchorFrame(StartAnchor, A, D) && AMulticoreSpan::GetAnchorFrame(EndA, B, D)) ? FVector::Dist(A, B) : 0.f;
}

int32 AMulticoreHologram::GetBaseCostMultiplier() const
{
    // Quote shown by the build gun: recipe quantity x number of length units (rounded up, at least one).
    return FMath::Max(1, FMath::CeilToInt(CurrentLengthCm() / LengthPerCostCm));
}

void AMulticoreHologram::CheckValidPlacement()
{
    Super::CheckValidPlacement();
    LastReject = EMulticoreReject::None;
    AMulticoreNetworkSubsystem* Net = AMulticoreNetworkSubsystem::Get(this);
    if (!HoverAnchor.IsSet()) LastReject = EMulticoreReject::Unsupported;
    else if (!Net) LastReject = EMulticoreReject::Unloaded;
    else if (!StartAnchor.IsSet()) LastReject = Net->ValidateAnchor(HoverAnchor);
    else if (bEndIsChild)
    {
        FVector A, B, D;
        LastReject = (AMulticoreSpan::GetAnchorFrame(StartAnchor, A, D) && AMulticoreSpan::GetAnchorFrame(HoverAnchor, B, D) && FVector::Dist(A, B) > MaxReachCm)
            ? EMulticoreReject::OutOfReach : EMulticoreReject::None;
    }
    else LastReject = Net->ValidateNewSpan(StartAnchor, HoverAnchor, MaxReachCm);

    // A standard power line already on an outlet means a multicore cannot share it (and the reverse is enforced by the span).
    if (LastReject == EMulticoreReject::None && HoverAnchor.Owner.IsValid() && AMulticoreSpan::OutletHasStandardLine(HoverAnchor.Owner.Get()))
        LastReject = EMulticoreReject::OutletInUse;
    UpdateHighlight();
    if (LastReject != EMulticoreReject::None) AddConstructDisqualifier(MulticoreDisq::For(LastReject));
}

bool AMulticoreHologram::DoMultiStepPlacement(bool)
{
    if (LastReject != EMulticoreReject::None || !HoverAnchor.IsSet()) return false;   // nothing happens, nothing is charged
    if (!StartAnchor.IsSet()) { StartAnchor = HoverAnchor; return false; }              // click 1: remember the start
    // A real connector under the aim always wins over a proposed one, whatever the last frame left behind.
    if (HoverAnchor.Owner.IsValid() && !HoverAnchor.Owner->IsA<AFGHologram>()) DisableEndChildren();
    EndAnchor = HoverAnchor;                                                           // click 2: done, Construct() may run
    return true;
}

void AMulticoreHologram::UpdatePreview()
{
    FVector A, DA, B, DB;
    if (!AMulticoreSpan::GetAnchorFrame(StartAnchor, A, DA) || !AMulticoreSpan::GetAnchorFrame(HoverAnchor, B, DB) || StartAnchor.Owner == HoverAnchor.Owner) { if (Preview) Preview->SetVisibility(false); return; }
    if (!Preview)
    {
        UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/MultiCorePower/Meshes/SM_MC_Trunk.SM_MC_Trunk"));
        if (!Mesh) return;
        Preview = NewObject<USplineMeshComponent>(this, TEXT("Preview"));
        Preview->SetMobility(EComponentMobility::Movable);
        Preview->SetStaticMesh(Mesh);
        Preview->SetForwardAxis(ESplineMeshAxis::X);
        Preview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Preview->RegisterComponent();
        ApplyHologramLook();
    }
    Preview->SetVisibility(true);
    AMulticoreSpan::ShapeSpline(Preview, A, DA, B, DB);
}

void AMulticoreHologram::ConfigureActor(AFGBuildable* Buildable) const
{
    Super::ConfigureActor(Buildable);
    if (AMulticoreSpan* S = Cast<AMulticoreSpan>(Buildable))
    {
        S->Initialise(StartAnchor, bEndIsChild ? FMulticoreAnchor() : EndAnchor);
        S->LengthCm = CurrentLengthCm();
    }
}

void AMulticoreHologram::SerializeConstructMessage(FArchive& Ar, FNetConstructionID Id)
{
    Super::SerializeConstructMessage(Ar, Id);
    // The server builds its own hologram from this message, so both anchors must travel with it.
    UObject* S = StartAnchor.Owner.Get();
    UObject* E = EndAnchor.Owner.Get();
    Ar << S << E << StartAnchor.AttachmentKey << EndAnchor.AttachmentKey << bEndIsChild;
    if (Ar.IsLoading())
    {
        StartAnchor.Owner = Cast<AActor>(S);
        EndAnchor.Owner = bEndIsChild ? nullptr : Cast<AActor>(E);
    }
}

void AMulticoreHologram::ApplyHologramLook()
{
    if (!Preview) return;
    // Same recipe the game uses: the hologram's own valid/invalid material, tinted by the stencil for the current state.
    const EHologramMaterialState State = GetHologramMaterialState();
    UMaterialInstance* Mat = (State == EHologramMaterialState::HMS_ERROR) ? mInvalidPlacementMaterial.Get() : mValidPlacementMaterial.Get();
    if (Mat) for (int32 i = 0; i < Preview->GetNumMaterials(); ++i) Preview->SetMaterial(i, Mat);
    Preview->SetRenderCustomDepth(true);
    Preview->SetCustomDepthStencilValue(GetStencilForHologramMaterialState(State));
}

void AMulticoreHologram::SetMaterialState(EHologramMaterialState State)
{
    Super::SetMaterialState(State);
    ApplyHologramLook();
}

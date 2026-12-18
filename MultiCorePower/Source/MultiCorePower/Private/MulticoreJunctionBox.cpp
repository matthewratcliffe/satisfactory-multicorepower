#include "MulticoreJunctionBox.h"
#include "MulticorePower.h"
#include "MulticoreSocketComponent.h"
#include "MulticoreNetworkSubsystem.h"
#include "FGPowerConnectionComponent.h"
#include "Net/UnrealNetwork.h"
#include "Components/StaticMeshComponent.h"

AMulticoreJunctionBox::AMulticoreJunctionBox()
{
    PanelRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PanelRoot"));
    PanelRoot->SetupAttachment(RootComponent);
    PostMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PostMesh"));
    PostMesh->SetupAttachment(RootComponent);
    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
    BodyMesh->SetupAttachment(RootComponent);   // not under PanelRoot: holograms clone mesh components flat, so it carries its own transform

    // Four rows of four, numbered left to right, top to bottom. Source-space centimetres from the art kit:
    // front face at X=40, 24 cm horizontal and 26 cm vertical pitch, terminal 01 upper left.
    // If the engine mirrors Y on import, negate the Y term here (verify against the visible 01 label).
    for (int32 i = 0; i < Multicore::NumCores; ++i)
    {
        const FName TName(*FString::Printf(TEXT("Terminal%02d"), i + 1));
        const FName BName(*FString::Printf(TEXT("Bridge%02d"), i + 1));
        UFGPowerConnectionComponent* T = CreateDefaultSubobject<UFGPowerConnectionComponent>(TName);
        T->SetupAttachment(PanelRoot);
        T->SetRelativeLocation(FVector(40.0, -36.0 + 24.0 * (i % 4), 105.0 - 26.0 * (i / 4)));
        Terminals.Add(T);

        UFGPowerConnectionComponent* B = CreateDefaultSubobject<UFGPowerConnectionComponent>(BName);
        B->SetupAttachment(PanelRoot);
        Bridges.Add(B);
    }
    TrunkSocket = CreateDefaultSubobject<UMulticoreSocketComponent>(TEXT("TrunkSocket"));
    TrunkSocket->SetupAttachment(PanelRoot);
    TrunkSocket->SetRelativeLocation(FVector(22.0, 0.0, 150.0));   // top port, centre of the roof
    CoreStates.Init(EMulticoreCoreState::Unused, Multicore::NumCores);
    bReplicates = true;
}

void AMulticoreJunctionBox::BeginPlay()
{
    // Hidden flag must be set before any link is made. Vanilla terminals stay visible.
    for (UFGPowerConnectionComponent* B : Bridges) if (B) B->SetIsHidden(true);
    Super::BeginPlay();
    if (HasAuthority())
    {
        if (!BoxId.IsValid()) BoxId = FGuid::NewGuid();
        if (AMulticoreNetworkSubsystem* Net = AMulticoreNetworkSubsystem::Get(this)) Net->RegisterBox(this);
    }
}

void AMulticoreJunctionBox::EndPlay(const EEndPlayReason::Type Reason)
{
    // Only treat as removal when destroyed; unload / relevancy loss must not touch links.
    if (HasAuthority() && Reason == EEndPlayReason::Destroyed)
        if (AMulticoreNetworkSubsystem* Net = AMulticoreNetworkSubsystem::Get(this)) Net->OnBoxRemoved(this);
    Super::EndPlay(Reason);
}

void AMulticoreJunctionBox::Dismantle_Implementation()
{
    // Disconnect old path first, then let the standard flow refund the box. Incident spans are dismantled by the subsystem.
    if (AMulticoreNetworkSubsystem* Net = AMulticoreNetworkSubsystem::Get(this)) Net->OnBoxRemoved(this);
    Super::Dismantle_Implementation();
}

void AMulticoreJunctionBox::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AMulticoreJunctionBox, BoxId);
    DOREPLIFETIME(AMulticoreJunctionBox, RouteState);
    DOREPLIFETIME(AMulticoreJunctionBox, CoreStates);
    DOREPLIFETIME(AMulticoreJunctionBox, DestinationLabel);
}

UFGPowerConnectionComponent* AMulticoreJunctionBox::GetTerminal(int32 I) const { return Terminals.IsValidIndex(I) ? Terminals[I].Get() : nullptr; }
UFGPowerConnectionComponent* AMulticoreJunctionBox::GetBridge(int32 I) const { return Bridges.IsValidIndex(I) ? Bridges[I].Get() : nullptr; }

bool AMulticoreJunctionBox::HasLocalWire(int32 I) const
{
    const UFGPowerConnectionComponent* T = GetTerminal(I);
    return T && T->GetNumConnections() > 0;   // excludes hidden connections
}

bool AMulticoreJunctionBox::IsCoreLive(int32 I) const
{
    const UFGPowerConnectionComponent* T = GetTerminal(I);
    return T && T->HasPower();
}

void AMulticoreJunctionBox::PublishStatus(EMulticoreRouteState S, const TArray<EMulticoreCoreState>& Cores, const FString& Dest)
{
    RouteState = S; CoreStates = Cores; DestinationLabel = Dest;
    OnRep_Status();
}

void AMulticoreJunctionBox::OnRep_Status() { OnStatusChanged(); }

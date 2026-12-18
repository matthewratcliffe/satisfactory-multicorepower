#include "MulticoreCircuitAdapter.h"
#include "MulticorePower.h"
#include "FGCircuitConnectionComponent.h"

bool FMulticoreCircuitAdapter::HasLink(UFGCircuitConnectionComponent* H, UFGCircuitConnectionComponent* V)
{
    return H && V && H->HasHiddenConnection(V);
}

bool FMulticoreCircuitAdapter::EnsureLink(UFGCircuitConnectionComponent* H, UFGCircuitConnectionComponent* V, const FString& RouteId, int32 Core)
{
    if (!H || !V) { UE_LOG(LogMulticore, Error, TEXT("EnsureLink null component route=%s core=%d"), *RouteId, Core); return false; }
    if (HasLink(H, V)) return true;               // restored from save or already present: never add twice
    H->AddHiddenConnection(V);                     // Engine requires one endpoint hidden; H is.
    const bool bOk = HasLink(H, V);
    if (!bOk) UE_LOG(LogMulticore, Error, TEXT("EnsureLink failed route=%s core=%d"), *RouteId, Core);
    return bOk;
}

bool FMulticoreCircuitAdapter::RemoveOwnedLink(UFGCircuitConnectionComponent* H, UFGCircuitConnectionComponent* V, const FString& RouteId, int32 Core)
{
    if (!H || !V) return false;
    if (!HasLink(H, V)) return true;
    H->RemoveHiddenConnection(V);
    const bool bGone = !HasLink(H, V);
    if (!bGone) UE_LOG(LogMulticore, Error, TEXT("RemoveOwnedLink failed route=%s core=%d"), *RouteId, Core);
    return bGone;
}

void FMulticoreCircuitAdapter::GetOwnedLinks(UFGCircuitConnectionComponent* Bridge, TArray<UFGCircuitConnectionComponent*>& Out)
{
    if (Bridge) Bridge->GetHiddenConnections(Out);
}

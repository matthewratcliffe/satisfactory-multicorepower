#pragma once
#include "CoreMinimal.h"

class UFGCircuitConnectionComponent;

/** Isolates every native link call. Add/Remove return void in the game, so each helper verifies topology afterwards. */
struct MULTICOREPOWER_API FMulticoreCircuitAdapter
{
    static bool HasLink(UFGCircuitConnectionComponent* Hidden, UFGCircuitConnectionComponent* Visible);
    /** Adds once (never duplicates) and verifies. */
    static bool EnsureLink(UFGCircuitConnectionComponent* Hidden, UFGCircuitConnectionComponent* Visible, const FString& RouteId, int32 Core);
    static bool RemoveOwnedLink(UFGCircuitConnectionComponent* Hidden, UFGCircuitConnectionComponent* Visible, const FString& RouteId, int32 Core);
    /** Hidden neighbours of a private bridge (the only links this mod owns). */
    static void GetOwnedLinks(UFGCircuitConnectionComponent* Bridge, TArray<UFGCircuitConnectionComponent*>& Out);
};

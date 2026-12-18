#pragma once
#include "CoreMinimal.h"
#include "MulticoreAnchor.h"

enum class EMulticoreReject : uint8
{
    None, SameAnchor, Duplicate, BoxFull, OutletFull, Loop, Branch, Unsupported, Unloaded, OutOfReach, OutletInUse
};

/** Engine-free route validation so it can be unit tested. Nodes are owner IDs; edges are spans. */
struct FMulticoreEdge
{
    FGuid SpanId;
    FGuid A, B;   // owner (box or outlet) ids
};

struct FMulticorePathResult
{
    EMulticoreRouteState State = EMulticoreRouteState::OpenEnd;
    FGuid BoxLow, BoxHigh;   // complete path only; BoxLow has lower persistent ID (elected bridge bank)
    TArray<FGuid> SpanIds;   // all spans in the component
    FString Reason;
};

namespace MulticorePath
{
    /**
     * Analyse the connected component containing Start.
     * IsBox tells whether an owner id is a junction box. Valid complete path: exactly two boxes, each degree 1,
     * every other node degree 2, no cycle, one component.
     */
    MULTICOREPOWER_API FMulticorePathResult Analyse(const FGuid& Start, const TArray<FMulticoreEdge>& AllEdges, TFunctionRef<bool(const FGuid&)> IsBox);

    MULTICOREPOWER_API const TCHAR* RejectText(EMulticoreReject Code);

    /** Occupancy-only check for a single owner (used for the first click). */
    MULTICOREPOWER_API EMulticoreReject CheckOwner(const FGuid& Owner, const TArray<FMulticoreEdge>& Edges, TFunctionRef<bool(const FGuid&)> IsBox);

    /** Placement checks for a new span between two owners. */
    MULTICOREPOWER_API EMulticoreReject CheckNewSpan(const FGuid& A, const FGuid& B, const TArray<FMulticoreEdge>& Edges, TFunctionRef<bool(const FGuid&)> IsBox);
}

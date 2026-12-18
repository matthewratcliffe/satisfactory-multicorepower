#include "MulticorePathLogic.h"
#include "MulticorePower.h"

namespace
{
    int32 Degree(const FGuid& N, const TArray<FMulticoreEdge>& E)
    {
        int32 D = 0;
        for (const FMulticoreEdge& e : E) { D += (e.A == N) + (e.B == N); }
        return D;
    }
}

FMulticorePathResult MulticorePath::Analyse(const FGuid& Start, const TArray<FMulticoreEdge>& All, TFunctionRef<bool(const FGuid&)> IsBox)
{
    FMulticorePathResult R;
    TSet<FGuid> Nodes; TArray<FGuid> Stack{Start}; TSet<FGuid> Spans;
    while (Stack.Num())
    {
        FGuid N = Stack.Pop();
        if (Nodes.Contains(N)) continue;
        Nodes.Add(N);
        for (const FMulticoreEdge& e : All)
        {
            if (e.A != N && e.B != N) continue;
            Spans.Add(e.SpanId);
            Stack.Add(e.A == N ? e.B : e.A);
        }
    }
    R.SpanIds = Spans.Array();

    TArray<FGuid> Boxes; bool bBadDegree = false;
    for (const FGuid& N : Nodes)
    {
        const int32 D = Degree(N, All);
        if (IsBox(N)) { Boxes.Add(N); if (D != 1) bBadDegree = true; }
        else if (D > 2) bBadDegree = true;
    }
    // A tree path has edges == nodes-1; more means a cycle.
    if (Spans.Num() > Nodes.Num() - 1 && Nodes.Num() > 0) { R.State = EMulticoreRouteState::Invalid; R.Reason = TEXT("Loop"); return R; }
    if (bBadDegree || Boxes.Num() > 2) { R.State = EMulticoreRouteState::Invalid; R.Reason = TEXT("Branch or box with several spans"); return R; }

    int32 EndNodes = 0; for (const FGuid& N : Nodes) EndNodes += (Degree(N, All) == 1);
    if (Boxes.Num() == 2 && EndNodes == 2)
    {
        R.State = EMulticoreRouteState::Complete;
        const bool bFirstLower = Boxes[0] < Boxes[1];   // FGuid has operator<
        R.BoxLow = bFirstLower ? Boxes[0] : Boxes[1];
        R.BoxHigh = bFirstLower ? Boxes[1] : Boxes[0];
        return R;
    }
    R.State = EMulticoreRouteState::OpenEnd;
    R.Reason = TEXT("Open end");
    return R;
}

const TCHAR* MulticorePath::RejectText(EMulticoreReject C)
{
    switch (C)
    {
    case EMulticoreReject::SameAnchor:  return TEXT("Both ends are the same anchor");
    case EMulticoreReject::Duplicate:   return TEXT("A multicore span already joins these two");
    case EMulticoreReject::BoxFull:     return TEXT("Junction box already has a trunk");
    case EMulticoreReject::OutletFull:  return TEXT("Outlet already has a multicore in and out: only one more trunk is allowed");
    case EMulticoreReject::Loop:        return TEXT("A multicore route cannot loop");
    case EMulticoreReject::Branch:      return TEXT("A multicore route cannot branch");
    case EMulticoreReject::OutletInUse: return TEXT("This outlet already has a standard power line");
    case EMulticoreReject::Unsupported: return TEXT("Aim at a junction box or a wall outlet");
    case EMulticoreReject::Unloaded:    return TEXT("Target is not loaded");
    case EMulticoreReject::OutOfReach:  return TEXT("Out of reach");
    default: return TEXT("");
    }
}

EMulticoreReject MulticorePath::CheckOwner(const FGuid& N, const TArray<FMulticoreEdge>& E, TFunctionRef<bool(const FGuid&)> IsBox)
{
    // Only multicore spans are counted. Ordinary wires and the outlet's native connection limit are irrelevant.
    const bool bBox = IsBox(N);
    const int32 Cap = bBox ? Multicore::MaxSpansPerBox : Multicore::MaxSpansPerOutlet;
    if (Degree(N, E) >= Cap) return bBox ? EMulticoreReject::BoxFull : EMulticoreReject::OutletFull;
    return EMulticoreReject::None;
}

EMulticoreReject MulticorePath::CheckNewSpan(const FGuid& A, const FGuid& B, const TArray<FMulticoreEdge>& E, TFunctionRef<bool(const FGuid&)> IsBox)
{
    if (A == B) return EMulticoreReject::SameAnchor;
    for (const FMulticoreEdge& e : E)
        if ((e.A == A && e.B == B) || (e.A == B && e.B == A)) return EMulticoreReject::Duplicate;
    for (const FGuid& N : {A, B})
    {
        const EMulticoreReject C = CheckOwner(N, E, IsBox);
        if (C != EMulticoreReject::None) return C;
    }
    TArray<FMulticoreEdge> Trial = E;
    Trial.Add({FGuid::NewGuid(), A, B});
    const FMulticorePathResult R = Analyse(A, Trial, IsBox);
    if (R.State == EMulticoreRouteState::Invalid) return R.Reason == TEXT("Loop") ? EMulticoreReject::Loop : EMulticoreReject::Branch;
    return EMulticoreReject::None;
}

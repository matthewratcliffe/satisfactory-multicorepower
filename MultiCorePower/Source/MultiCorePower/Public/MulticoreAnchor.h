#pragma once
#include "CoreMinimal.h"
#include "MulticoreAnchor.generated.h"

/** Reference to a junction box or vanilla outlet plus a stable attachment key. Never identifies an outlet by coordinates. */
USTRUCT(BlueprintType)
struct MULTICOREPOWER_API FMulticoreAnchor
{
    GENERATED_BODY()

    /** Junction box or vanilla outlet. Soft so a not-yet-loaded actor is "pending", not "missing". */
    UPROPERTY(SaveGame, BlueprintReadWrite) TSoftObjectPtr<AActor> Owner;
    /** Stable key of the snap position on the owner (box: "Trunk"; outlet: "A"/"B" for double outlets). */
    UPROPERTY(SaveGame, BlueprintReadWrite) FName AttachmentKey;

    bool IsSet() const { return !Owner.IsNull(); }
    bool operator==(const FMulticoreAnchor& O) const { return Owner == O.Owner && AttachmentKey == O.AttachmentKey; }
    bool SameOwner(const FMulticoreAnchor& O) const { return Owner == O.Owner; }
    friend uint32 GetTypeHash(const FMulticoreAnchor& A) { return HashCombine(GetTypeHash(A.Owner), GetTypeHash(A.AttachmentKey)); }
};

UENUM(BlueprintType)
enum class EMulticoreRouteState : uint8
{
    OpenEnd,      // incomplete route
    Complete,     // valid, bridged
    Invalid,      // loop / branch / bad degree; stays disconnected
    Fault         // reconciliation failed; links may remain
};

UENUM(BlueprintType)
enum class EMulticoreCoreState : uint8
{
    Unused, Idle, Live, Tripped
};

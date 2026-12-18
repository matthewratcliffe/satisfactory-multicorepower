#pragma once
#include "CoreMinimal.h"
#include "FGConstructDisqualifier.h"
#include "MulticorePathLogic.h"
#include "MulticoreDisqualifiers.generated.h"

/** One class per rejection reason: the game shows the class's text and charges nothing. */
UCLASS()
class MULTICOREPOWER_API UMCDisqSameAnchor : public UFGConstructDisqualifier
{
    GENERATED_BODY()
public:
    UMCDisqSameAnchor() { mDisqfualifyingText = FText::FromString(TEXT("Both ends are the same anchor")); }
};

UCLASS()
class MULTICOREPOWER_API UMCDisqDuplicate : public UFGConstructDisqualifier
{
    GENERATED_BODY()
public:
    UMCDisqDuplicate() { mDisqfualifyingText = FText::FromString(TEXT("A multicore span already joins these two")); }
};

UCLASS()
class MULTICOREPOWER_API UMCDisqBoxFull : public UFGConstructDisqualifier
{
    GENERATED_BODY()
public:
    UMCDisqBoxFull() { mDisqfualifyingText = FText::FromString(TEXT("Junction box already has a trunk")); }
};

UCLASS()
class MULTICOREPOWER_API UMCDisqOutletFull : public UFGConstructDisqualifier
{
    GENERATED_BODY()
public:
    UMCDisqOutletFull() { mDisqfualifyingText = FText::FromString(TEXT("Outlet already has a multicore in and out: only one more trunk is allowed")); }
};

UCLASS()
class MULTICOREPOWER_API UMCDisqLoop : public UFGConstructDisqualifier
{
    GENERATED_BODY()
public:
    UMCDisqLoop() { mDisqfualifyingText = FText::FromString(TEXT("A multicore route cannot loop")); }
};

UCLASS()
class MULTICOREPOWER_API UMCDisqBranch : public UFGConstructDisqualifier
{
    GENERATED_BODY()
public:
    UMCDisqBranch() { mDisqfualifyingText = FText::FromString(TEXT("A multicore route cannot branch")); }
};

UCLASS()
class MULTICOREPOWER_API UMCDisqOutletInUse : public UFGConstructDisqualifier
{
    GENERATED_BODY()
public:
    UMCDisqOutletInUse() { mDisqfualifyingText = FText::FromString(TEXT("This outlet already has a standard power line")); }
};

UCLASS()
class MULTICOREPOWER_API UMCDisqUnsupported : public UFGConstructDisqualifier
{
    GENERATED_BODY()
public:
    UMCDisqUnsupported() { mDisqfualifyingText = FText::FromString(TEXT("Aim at a junction box or a wall outlet")); }
};

UCLASS()
class MULTICOREPOWER_API UMCDisqUnloaded : public UFGConstructDisqualifier
{
    GENERATED_BODY()
public:
    UMCDisqUnloaded() { mDisqfualifyingText = FText::FromString(TEXT("Target is not loaded")); }
};

UCLASS()
class MULTICOREPOWER_API UMCDisqOutOfReach : public UFGConstructDisqualifier
{
    GENERATED_BODY()
public:
    UMCDisqOutOfReach() { mDisqfualifyingText = FText::FromString(TEXT("Out of reach")); }
};

namespace MulticoreDisq
{
    inline TSubclassOf<UFGConstructDisqualifier> For(EMulticoreReject C)
    {
        switch (C)
        {
        case EMulticoreReject::SameAnchor: return UMCDisqSameAnchor::StaticClass();
        case EMulticoreReject::Duplicate: return UMCDisqDuplicate::StaticClass();
        case EMulticoreReject::BoxFull: return UMCDisqBoxFull::StaticClass();
        case EMulticoreReject::OutletFull: return UMCDisqOutletFull::StaticClass();
        case EMulticoreReject::Loop: return UMCDisqLoop::StaticClass();
        case EMulticoreReject::Branch: return UMCDisqBranch::StaticClass();
        case EMulticoreReject::Unloaded: return UMCDisqUnloaded::StaticClass();
        case EMulticoreReject::OutOfReach: return UMCDisqOutOfReach::StaticClass();
        case EMulticoreReject::OutletInUse: return UMCDisqOutletInUse::StaticClass();
        default: return UMCDisqUnsupported::StaticClass();
        }
    }
}

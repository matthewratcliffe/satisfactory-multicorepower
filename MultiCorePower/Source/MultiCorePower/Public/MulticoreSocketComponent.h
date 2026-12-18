#pragma once
#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "MulticoreAnchor.h"
#include "MulticoreSocketComponent.generated.h"

/** Trunk-only snap target on a box. Vanilla outlets are supported through FMulticoreAnchor with an attachment key instead. */
UCLASS(ClassGroup=(Multicore), meta=(BlueprintSpawnableComponent))
class MULTICOREPOWER_API UMulticoreSocketComponent : public USceneComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly) FName AttachmentKey = TEXT("Trunk");
    UPROPERTY(EditDefaultsOnly) int32 MaxSpans = 1;
    UPROPERTY(Transient) int32 UsedSpans = 0;

    FMulticoreAnchor MakeAnchor() const;
    FTransform GetAttachmentTransform() const { return GetComponentTransform(); }
    int32 RemainingCapacity() const { return FMath::Max(0, MaxSpans - UsedSpans); }
};

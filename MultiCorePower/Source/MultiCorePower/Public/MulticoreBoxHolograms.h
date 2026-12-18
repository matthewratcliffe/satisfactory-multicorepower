#pragma once
#include "CoreMinimal.h"
#include "Hologram/FGFactoryHologram.h"
#include "Hologram/FGWallAttachmentHologram.h"
#include "MulticoreBoxHolograms.generated.h"

/**
 * Plain game holograms leave their valid/invalid materials empty (the game's Blueprint children fill them in),
 * which makes the preview invisible. These two simply fill them in.
 */
UCLASS()
class MULTICOREPOWER_API AMulticoreStandingBoxHologram : public AFGFactoryHologram
{
    GENERATED_BODY()
public:
    AMulticoreStandingBoxHologram();
};

UCLASS()
class MULTICOREPOWER_API AMulticoreWallBoxHologram : public AFGWallAttachmentHologram
{
    GENERATED_BODY()
public:
    AMulticoreWallBoxHologram();
};

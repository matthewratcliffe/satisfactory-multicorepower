#include "MulticoreBoxHolograms.h"
#include "Materials/MaterialInstance.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    const TCHAR* ValidPath   = TEXT("/Game/FactoryGame/Equipment/BuildGun/Material/Hologram_Blue_Inst.Hologram_Blue_Inst");
    const TCHAR* InvalidPath = TEXT("/Game/FactoryGame/Equipment/BuildGun/Material/Hologram_Red_Inst.Hologram_Red_Inst");
}

AMulticoreStandingBoxHologram::AMulticoreStandingBoxHologram()
{
    static ConstructorHelpers::FObjectFinder<UMaterialInstance> Valid(ValidPath);
    static ConstructorHelpers::FObjectFinder<UMaterialInstance> Invalid(InvalidPath);
    if (Valid.Succeeded())   mValidPlacementMaterial = Valid.Object;
    if (Invalid.Succeeded()) mInvalidPlacementMaterial = Invalid.Object;
}

AMulticoreWallBoxHologram::AMulticoreWallBoxHologram()
{
    static ConstructorHelpers::FObjectFinder<UMaterialInstance> Valid(ValidPath);
    static ConstructorHelpers::FObjectFinder<UMaterialInstance> Invalid(InvalidPath);
    if (Valid.Succeeded())   mValidPlacementMaterial = Valid.Object;
    if (Invalid.Succeeded()) mInvalidPlacementMaterial = Invalid.Object;
}

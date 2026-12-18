import unreal
def cdo(p): return unreal.get_default_object(unreal.load_asset(p).generated_class())
def show(v):
    s = str(v); return s if len(s) < 150 else s[:150] + "..."
def compare(label, names, a, b):
    for n in names:
        try: x = show(a.get_editor_property(n))
        except Exception: x = "<n/a>"
        try: y = show(b.get_editor_property(n))
        except Exception: y = "<n/a>"
        if x != y: unreal.log("MCP_C %s %s | mine=%s | vanilla=%s" % (label, n, x, y))
compare("recipe", ["mDisplayNameOverride","mDisplayName","mIngredients","mProduct","mOverriddenCategory","mManufacturingMenuPriority","mManufactoringDuration","mManualManufacturingMultiplier","mProducedIn","mMaterialCustomizationRecipe","mGameplayTags","mRelevantEvents","mVariablePowerConsumptionConstant","mVariablePowerConsumptionFactor"], cdo("/MultiCorePower/Recipes/Recipe_MC_Trunk"), cdo("/Game/FactoryGame/Recipes/Buildings/Recipe_PowerLine"))
compare("desc", ["mUseDisplayNameAndDescription","mDisplayName","mDescription","mAbbreviatedDisplayName","mStackSize","mCanBeDiscarded","mRememberPickUp","mEnergyValue","mRadioactiveDecay","mForm","mGasType","mSmallIcon","mPersistentBigIcon","mCrosshairMaterial","mDescriptorStatBars","mIsAlienItem","mInventorySettingsWidget","mConveyorMesh","mCategory","mSubCategories","mQuickSwitchGroup","mMenuPriority","mCompatibleItemDescriptors","mClassToScanFor","mCustomScannableDetails","mScannableType","mRequiredSchematicToScan","mShouldOverrideScannerDisplayText","mScannerDisplayText","mScannerLightColor","mNeedsPickUpMarker","mGameplayTags","mResourceSinkPoints","mCachedStackSize","mItemIndex","mBuildableClass","mUsesDistanceForZooping"], cdo("/MultiCorePower/Descriptors/Desc_MC_Trunk"), cdo("/Game/FactoryGame/Buildable/Factory/PowerLine/Desc_PowerLine"))
unreal.log("MCP_C_DONE")

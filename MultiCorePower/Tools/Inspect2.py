import unreal
NAMES = ["mType","mDisplayName","mDescription","mStatisticGameplayTag","mSchematicCategory","mSubCategories","mMenuPriority","mTechTier","mCost","mTimeToComplete","mRelevantShopSchematics","mIsPlayerSpecific","mUnlocks","mSchematicIcon","mSmallSchematicIcon","mSchematicDependencies","mDependenciesBlocksSchematicAccess","mHiddenUntilDependenciesMet","mRelevantEvents","mDependsOnSchematic","mAdditionalSchematicDependencies","mSchematicUnlockTag","mGameplayTags","mAssetBundleData","mIncludeInBuilds"]
def cdo(p): return unreal.get_default_object(unreal.load_asset(p).generated_class())
mine = cdo("/MultiCorePower/Schematics/Schematic_MC_MultiCore")
van = cdo("/Game/FactoryGame/Schematics/Progression/Schematic_2-1")
def show(v):
    s = str(v)
    return s if len(s) < 160 else s[:160] + "..."
for n in NAMES:
    try: a = mine.get_editor_property(n)
    except Exception as e: a = "ERR"
    try: b = van.get_editor_property(n)
    except Exception as e: b = "ERR"
    flag = "SAME" if str(a) == str(b) else "DIFF"
    unreal.log("MCP_P %s %s | mine=%s | vanilla=%s" % (flag, n, show(a), show(b)))
vu = van.get_editor_property("mUnlocks")
for u in vu:
    unreal.log("MCP_P vanilla unlock %s" % u.get_class().get_name())
    for k in ("mRecipes","mUnlockName","mUnlockDescription","mUnlockIconSmall","mUnlockIconBig"):
        try: unreal.log("MCP_P    %s = %s" % (k, show(u.get_editor_property(k))))
        except Exception: pass
mu = mine.get_editor_property("mUnlocks")[0]
for k in ("mRecipes","mUnlockName","mUnlockDescription","mUnlockIconSmall","mUnlockIconBig"):
    try: unreal.log("MCP_P mine unlock %s = %s" % (k, show(mu.get_editor_property(k))))
    except Exception: pass
unreal.log("MCP_P_DONE")

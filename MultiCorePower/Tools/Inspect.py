import unreal
def load(p): return unreal.load_asset(p)
def cdo(p): return unreal.get_default_object(load(p).generated_class())
m = cdo("/MultiCorePower/GameWorldModule_MultiCorePower")
unreal.log("MCP_I root=%s schematics=%s subsystems=%s" % (m.get_editor_property("bRootModule"), m.get_editor_property("mSchematics"), m.get_editor_property("ModSubsystems")))
s = cdo("/MultiCorePower/Schematics/Schematic_MC_MultiCore")
for k in ("mType","mTechTier","mCost","mUnlocks","mSchematicCategory","mDisplayName"):
    unreal.log("MCP_I schem %s = %s" % (k, s.get_editor_property(k)))
u = s.get_editor_property("mUnlocks")
if u: unreal.log("MCP_I unlock recipes=%s" % u[0].get_editor_property("mRecipes"))
r = cdo("/MultiCorePower/Recipes/Recipe_MC_Trunk")
for k in ("mIngredients","mProduct","mProducedIn"):
    unreal.log("MCP_I recipe %s = %s" % (k, r.get_editor_property(k)))
d = cdo("/MultiCorePower/Descriptors/Desc_MC_Trunk")
unreal.log("MCP_I desc buildable=%s subcat=%s" % (d.get_editor_property("mBuildableClass"), d.get_editor_property("mSubCategories")))
# vanilla milestone for comparison
v = unreal.load_asset("/Game/FactoryGame/Schematics/Progression/Schematic_2-1")
if v:
    vc = unreal.get_default_object(v.generated_class())
    for k in ("mType","mTechTier","mSchematicCategory","mSubCategories"):
        unreal.log("MCP_I vanilla2-1 %s = %s" % (k, vc.get_editor_property(k)))
unreal.log("MCP_I_DONE")

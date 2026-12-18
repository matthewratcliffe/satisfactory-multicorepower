# Creates blueprints, descriptors, recipes, schematic and the root Game World Module for MultiCore Power.
# Run: UnrealEditor-Cmd.exe FactoryGame.uproject -ExecutePythonScript="<this file>" -unattended -nosplash
import unreal, traceback

ROOT = "/MultiCorePower"
at = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
bel = unreal.BlueprintEditorLibrary

def cls(path):
    c = unreal.load_class(None, path)
    if not c: unreal.log_error("MCP_MISSING_CLASS " + path)
    return c

def step(name, fn):
    try:
        fn(); unreal.log("MCP_OK " + name)
    except Exception:
        unreal.log_error("MCP_FAIL %s\n%s" % (name, traceback.format_exc()))

def make_bp(name, parent, folder):
    path = "%s/%s/%s" % (ROOT, folder, name)
    if eal.does_asset_exist(path): eal.delete_asset(path)
    f = unreal.BlueprintFactory(); f.set_editor_property("parent_class", parent)
    bp = at.create_asset(name, "%s/%s" % (ROOT, folder), unreal.Blueprint, f)
    bel.compile_blueprint(bp)
    return bp

def cdo(bp): return unreal.get_default_object(bp.generated_class())

def item(path, amount):
    st = unreal.ItemAmount()
    st.set_editor_property("item_class", cls(path))
    st.set_editor_property("amount", amount)
    return st

CABLE = "/Game/FactoryGame/Resource/Parts/Cable/Desc_Cable.Desc_Cable_C"
PLATE = "/Game/FactoryGame/Resource/Parts/IronPlate/Desc_IronPlate.Desc_IronPlate_C"
BUILDGUN = "/Game/FactoryGame/Equipment/BuildGun/BP_BuildGun.BP_BuildGun_C"
SUBCAT = "/Game/FactoryGame/Interface/UI/InGame/BuildMenu/BuildCategories/Sub_Power/SC_PowerPoles.SC_PowerPoles_C"
SCHEM_CAT = "/Game/FactoryGame/Schematics/SchematicCategories/SC_pOWER.SC_pOWER_C"

# Old single-box assets from earlier builds
for old in ("/Blueprints/BP_MulticoreJunctionBox", "/Descriptors/Desc_MC_JunctionBox", "/Recipes/Recipe_MC_JunctionBox"):
    if eal.does_asset_exist(ROOT + old): eal.delete_asset(ROOT + old)

bp_span = unreal.load_asset(ROOT + "/Blueprints/BP_MulticoreSpan")
mesh_box = unreal.load_asset(ROOT + "/Meshes/SM_MC_JunctionBox")
mesh_post = unreal.load_asset(ROOT + "/Meshes/SM_MC_Post")
icons = {"box": unreal.load_asset(ROOT + "/UI/T_MC_JunctionBox"), "trunk": unreal.load_asset(ROOT + "/UI/T_MC_Trunk"), "glyph": unreal.load_asset(ROOT + "/UI/T_MC_Milestone")}

BOX_DESC = "Sixteen numbered power terminals feeding one multicore trunk. Place identical boxes at both ends."

# ---- the cable buildable
def span_defaults():
    c = cdo(bp_span)
    c.set_editor_property("mHologramClass", cls("/Script/MultiCorePower.MulticoreHologram"))
    c.set_editor_property("mDisplayName", unreal.Text("Multicore Cable"))
    c.set_editor_property("mDescription", unreal.Text("Carries sixteen independent power circuits between two junction boxes. Terminal 07 always reaches terminal 07."))
    bel.compile_blueprint(bp_span); eal.save_loaded_asset(bp_span)
step("span hologram class and name", span_defaults)

# ---- the two junction box buildables
boxes = {}
def make_box(key, name, display, holo, standing):
    def go():
        bp = make_bp(name, cls("/Script/MultiCorePower.MulticoreJunctionBox"), "Blueprints")
        c = cdo(bp)
        # Without a hologram class the build gun dereferences null when the item is selected.
        c.set_editor_property("mHologramClass", cls(holo))
        c.set_editor_property("mDisplayName", unreal.Text(display))
        c.set_editor_property("mDescription", unreal.Text(BOX_DESC))
        c.get_editor_property("body_mesh").set_editor_property("static_mesh", mesh_box)
        # 3x the art kit's size: scale the whole panel (housing, terminals, trunk socket) together.
        panel = c.get_editor_property("panel_root")
        panel.set_editor_property("relative_scale3d", unreal.Vector(3.0, 3.0, 3.0))
        body = c.get_editor_property("body_mesh")
        body.set_editor_property("relative_scale3d", unreal.Vector(3.0, 3.0, 3.0))
        if standing:
            # Post art kit: pivot at the centre of the underside, seat at (0,0,100); the panel origin goes at (-16,0,100).
            # Everything is 3x, so the post and the panel offset are 3x too.
            post = c.get_editor_property("post_mesh")
            post.set_editor_property("static_mesh", mesh_post)
            post.set_editor_property("relative_scale3d", unreal.Vector(3.0, 3.0, 3.0))
            panel.set_editor_property("relative_location", unreal.Vector(-48.0, 0.0, 300.0))
            body.set_editor_property("relative_location", unreal.Vector(-48.0, 0.0, 300.0))
        bel.compile_blueprint(bp); eal.save_loaded_asset(bp)
        boxes[key] = bp
    step("box " + name, go)

make_box("boxwall", "BP_MulticoreJunctionBox_Wall", "Multicore Junction Box (Wall)", "/Script/MultiCorePower.MulticoreWallBoxHologram", False)
make_box("boxstand", "BP_MulticoreJunctionBox_Standing", "Multicore Junction Box (Standing)", "/Script/MultiCorePower.MulticoreStandingBoxHologram", True)

# ---- descriptors
descs = {}
def make_desc(key, name, text, desc_text, buildable_bp, prio, icon):
    def go():
        bp = make_bp(name, cls("/Script/FactoryGame.FGBuildingDescriptor"), "Descriptors")
        c = cdo(bp)
        c.set_editor_property("mBuildableClass", buildable_bp.generated_class())
        c.set_editor_property("mDisplayName", unreal.Text(text))
        c.set_editor_property("mDescription", unreal.Text(desc_text))
        c.set_editor_property("mSmallIcon", icons[icon])
        c.set_editor_property("mPersistentBigIcon", icons[icon])
        c.set_editor_property("mCategory", cls("/Game/FactoryGame/Interface/UI/InGame/BuildMenu/BuildCategories/BC_Power.BC_Power_C"))
        c.set_editor_property("mSubCategories", [cls(SUBCAT)])
        c.set_editor_property("mMenuPriority", prio)
        bel.compile_blueprint(bp); eal.save_loaded_asset(bp)
        descs[key] = bp
    step("descriptor " + name, go)

make_desc("boxwall", "Desc_MC_JunctionBoxWall", "Multicore Junction Box (Wall)", BOX_DESC + " Mounts on a wall.", boxes["boxwall"], 40.0, "box")
make_desc("boxstand", "Desc_MC_JunctionBoxStanding", "Multicore Junction Box (Standing)", BOX_DESC + " Stands on its own post.", boxes["boxstand"], 40.5, "box")
make_desc("trunk", "Desc_MC_Trunk", "Multicore Cable",
          "Carries sixteen independent power circuits between two junction boxes. Terminal 07 always reaches terminal 07.", bp_span, 41.0, "trunk")

# ---- recipes
recipes = {}
def item_for_bp(bp):
    st = unreal.ItemAmount()
    st.set_editor_property("item_class", bp.generated_class())
    st.set_editor_property("amount", 1)
    return st

def make_recipe(key, name, ingredients):
    def go():
        bp = make_bp(name, cls("/Script/FactoryGame.FGRecipe"), "Recipes")
        c = cdo(bp)
        c.set_editor_property("mIngredients", ingredients)
        c.set_editor_property("mProduct", [item_for_bp(descs[key])])
        c.set_editor_property("mManufactoringDuration", 1.0)
        c.set_editor_property("mProducedIn", [cls(BUILDGUN)])
        bel.compile_blueprint(bp); eal.save_loaded_asset(bp)
        recipes[key] = bp
    step("recipe " + name, go)

# Costs: boxes = 200 Cable + 200 Iron Plate; trunk = 16x the ordinary power line per unit of length (spec section 1) = 16 Cable; milestone = 1,000 Cable.
make_recipe("boxwall", "Recipe_MC_JunctionBoxWall", [item(CABLE, 200), item(PLATE, 200)])
make_recipe("boxstand", "Recipe_MC_JunctionBoxStanding", [item(CABLE, 200), item(PLATE, 200)])
make_recipe("trunk", "Recipe_MC_Trunk", [item(CABLE, 16)])

# ---- schematic
schem = {}
def make_schematic():
    bp = make_bp("Schematic_MC_MultiCore", cls("/Script/FactoryGame.FGSchematic"), "Schematics")
    c = cdo(bp)
    c.set_editor_property("mType", unreal.SchematicType.EST_MILESTONE)
    c.set_editor_property("mDisplayName", unreal.Text("Multicore Power"))
    c.set_editor_property("mDescription", unreal.Text("Run up to sixteen independent power circuits through one thick cable."))
    c.set_editor_property("mTechTier", 2)
    c.set_editor_property("mSchematicCategory", cls(SCHEM_CAT))
    c.set_editor_property("mCost", [item(CABLE, 1000)])
    brush = unreal.SlateBrush()
    brush.set_editor_property("resource_object", icons["glyph"])
    try:
        sz = unreal.DeprecateSlateVector2D()
        sz.set_editor_property("x", 256.0); sz.set_editor_property("y", 256.0)
        brush.set_editor_property("image_size", sz)
    except Exception:
        unreal.log_warning("MCP_WARN could not set brush image size")
    brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.IMAGE)
    c.set_editor_property("mSchematicIcon", brush)
    c.set_editor_property("mSmallSchematicIcon", icons["glyph"])
    unlock = unreal.new_object(cls("/Game/FactoryGame/Unlocks/BP_UnlockRecipe.BP_UnlockRecipe_C"), outer=c)
    unlock.set_editor_property("mRecipes", [recipes["boxwall"].generated_class(), recipes["boxstand"].generated_class(), recipes["trunk"].generated_class()])
    c.set_editor_property("mUnlocks", [unlock])
    bel.compile_blueprint(bp); eal.save_loaded_asset(bp)
    schem["s"] = bp
step("schematic", make_schematic)

def world_module():
    bp = make_bp("GameWorldModule_MultiCorePower", cls("/Script/SML.GameWorldModule"), "")
    c = cdo(bp)
    c.set_editor_property("bRootModule", True)
    c.set_editor_property("mSchematics", [schem["s"].generated_class()])
    c.set_editor_property("ModSubsystems", [cls("/Script/MultiCorePower.MulticoreNetworkSubsystem")])
    bel.compile_blueprint(bp); eal.save_loaded_asset(bp)
step("world module", world_module)
unreal.log("MCP_GAMEPLAY_DONE")

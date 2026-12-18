# Run: UnrealEditor-Cmd.exe FactoryGame.uproject -ExecutePythonScript="<this file>" -unattended -nosplash
import unreal, os

ART = r"D:/Modding/SatisfactoryModLoader/Mods/MultiCorePower/Content/Art"
ROOT = "/MultiCorePower"
at = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary

def import_file(src, dest_dir, name, factory_opts=None):
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = dest_dir
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    if factory_opts: task.options = factory_opts
    at.import_asset_tasks([task])
    return unreal.load_asset(dest_dir + "/" + name)

# --- textures
base = import_file(ART + "/Textures/T_MC_BaseColor.png", ROOT + "/Textures", "T_MC_BaseColor")
orm  = import_file(ART + "/Textures/T_MC_ORM.png", ROOT + "/Textures", "T_MC_ORM")
orm.set_editor_property("srgb", False)
orm.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
for icon in ("T_MC_JunctionBox", "T_MC_Trunk"):
    t = import_file(ART + "/Icons/%s.png" % icon, ROOT + "/UI", icon)
    t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    t.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    eal.save_loaded_asset(t)
eal.save_loaded_asset(base); eal.save_loaded_asset(orm)

# --- material M_MC_Industrial
mat_name = "M_MC_Industrial"
if eal.does_asset_exist(ROOT + "/Materials/" + mat_name):
    eal.delete_asset(ROOT + "/Materials/" + mat_name)
mat = at.create_asset(mat_name, ROOT + "/Materials", unreal.Material, unreal.MaterialFactoryNew())
mel = unreal.MaterialEditingLibrary
def tex_node(tex, x, y, sampler):
    n = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, x, y)
    n.set_editor_property("texture", tex)
    n.set_editor_property("sampler_type", sampler)
    return n
n_base = tex_node(base, -600, -200, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
n_orm = tex_node(orm, -600, 200, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
mel.connect_material_property(n_base, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(n_orm, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
mel.connect_material_property(n_orm, "G", unreal.MaterialProperty.MP_ROUGHNESS)
mel.connect_material_property(n_orm, "B", unreal.MaterialProperty.MP_METALLIC)
mat.set_editor_property("used_with_spline_meshes", True)
mel.recompile_material(mat)
eal.save_loaded_asset(mat)

# --- meshes (unit conversion on, scale 1, imported normals, no material/texture generation)
def mesh_opts():
    o = unreal.FbxImportUI()
    o.set_editor_property("import_mesh", True)
    o.set_editor_property("import_as_skeletal", False)
    o.set_editor_property("import_materials", False)
    o.set_editor_property("import_textures", False)
    sm = o.static_mesh_import_data
    sm.set_editor_property("import_uniform_scale", 1.0)
    sm.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    sm.set_editor_property("convert_scene_unit", True)
    return o

meshes = {}
for m in ("SM_MC_JunctionBox", "SM_MC_Trunk", "SM_MC_Collar"):
    mesh = import_file(ART + "/Meshes/%s.fbx" % m, ROOT + "/Meshes", m, mesh_opts())
    mesh.set_material(0, mat)
    eal.save_loaded_asset(mesh)
    meshes[m] = mesh
    b = mesh.get_bounds()
    unreal.log("MCP_BOUNDS %s extent=%s origin=%s" % (m, b.box_extent, b.origin))

# --- Blueprints
def make_bp(name, parent):
    path = ROOT + "/Blueprints/" + name
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    f = unreal.BlueprintFactory()
    f.set_editor_property("parent_class", parent)
    return at.create_asset(name, ROOT + "/Blueprints", unreal.Blueprint, f)

box_cls = unreal.load_class(None, "/Script/MultiCorePower.MulticoreJunctionBox")
span_cls = unreal.load_class(None, "/Script/MultiCorePower.MulticoreSpan")
bp_box = make_bp("BP_MulticoreJunctionBox", box_cls)
bp_span = make_bp("BP_MulticoreSpan", span_cls)
unreal.BlueprintEditorLibrary.compile_blueprint(bp_box)
unreal.BlueprintEditorLibrary.compile_blueprint(bp_span)
cdo_box = unreal.get_default_object(bp_box.generated_class())
cdo_box.get_editor_property("body_mesh").set_editor_property("static_mesh", meshes["SM_MC_JunctionBox"])
cdo_span = unreal.get_default_object(bp_span.generated_class())
cdo_span.set_editor_property("trunk_mesh", meshes["SM_MC_Trunk"])
unreal.BlueprintEditorLibrary.compile_blueprint(bp_box)
unreal.BlueprintEditorLibrary.compile_blueprint(bp_span)
eal.save_loaded_asset(bp_box); eal.save_loaded_asset(bp_span)
unreal.log("MCP_IMPORT_DONE")

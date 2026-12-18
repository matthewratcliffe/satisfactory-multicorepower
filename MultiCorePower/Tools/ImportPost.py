# Imports the post mesh and milestone glyph. Run before CreateGameplay.py.
import unreal
ART = r"D:/Modding/SatisfactoryModLoader/Mods/MultiCorePower/Content/Art2"
ROOT = "/MultiCorePower"
at = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary

def import_file(src, dest_dir, name, opts=None):
    t = unreal.AssetImportTask()
    t.filename = src; t.destination_path = dest_dir; t.destination_name = name
    t.automated = True; t.replace_existing = True; t.save = True
    if opts: t.options = opts
    at.import_asset_tasks([t])
    return unreal.load_asset(dest_dir + "/" + name)

glyph = import_file(ART + "/Icons/T_MC_Milestone.png", ROOT + "/UI", "T_MC_Milestone")
glyph.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
glyph.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
glyph.set_editor_property("srgb", True)
eal.save_loaded_asset(glyph)

o = unreal.FbxImportUI()
o.set_editor_property("import_mesh", True)
o.set_editor_property("import_as_skeletal", False)
o.set_editor_property("import_materials", False)
o.set_editor_property("import_textures", False)
sm = o.static_mesh_import_data
sm.set_editor_property("import_uniform_scale", 1.0)
sm.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
sm.set_editor_property("convert_scene_unit", True)
post = import_file(ART + "/Meshes/SM_MC_Post.fbx", ROOT + "/Meshes", "SM_MC_Post", o)
post.set_material(0, unreal.load_asset(ROOT + "/Materials/M_MC_Industrial"))
eal.save_loaded_asset(post)
b = post.get_bounds()
unreal.log("MCP_POST_BOUNDS extent=%s origin=%s" % (b.box_extent, b.origin))
unreal.log("MCP_POST_DONE")

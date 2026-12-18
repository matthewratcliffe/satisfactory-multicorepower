import unreal
for n in ("SM_MC_Trunk","SM_MC_JunctionBox","SM_MC_Post"):
    m = unreal.load_asset("/MultiCorePower/Meshes/"+n)
    bs = m.get_editor_property("body_setup")
    bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    m.set_editor_property("allow_cpu_access", True)
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    unreal.log("MCP_COLL %s" % n)

import unreal
for n in ("SM_MC_Trunk","SM_MC_JunctionBox","SM_MC_Post"):
    m = unreal.load_asset("/MultiCorePower/Meshes/"+n)
    b = m.get_bounds(); bs = m.get_editor_property("body_setup")
    unreal.log("MCP_M %s extent=%s origin=%s trace=%s" % (n, b.box_extent, b.origin, bs.get_editor_property("collision_trace_flag") if bs else None))

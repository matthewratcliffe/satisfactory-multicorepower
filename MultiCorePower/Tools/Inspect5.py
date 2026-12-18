import unreal
c = unreal.get_default_object(unreal.load_asset("/MultiCorePower/Blueprints/BP_MulticoreJunctionBox").generated_class())
s = unreal.get_default_object(unreal.load_asset("/MultiCorePower/Blueprints/BP_MulticoreSpan").generated_class())
unreal.log("MCP_V box holo=%s span holo=%s" % (c.get_editor_property("mHologramClass"), s.get_editor_property("mHologramClass")))

# Editor Python. ARGS: {"meshes": ["/Game/.../SK_X", ...]}
# Which textures each skeletal mesh's materials actually use.
import unreal

out = {}
for path in ARGS["meshes"]:
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    rows = []
    for m in mesh.materials:
        mi = m.material_interface
        tex = []
        if isinstance(mi, unreal.MaterialInstance):
            for p in mi.texture_parameter_values:
                tex.append([str(p.parameter_info.name), p.parameter_value.get_path_name() if p.parameter_value else None])
        else:
            deps = unreal.AssetRegistryHelpers.get_asset_registry().get_dependencies(
                mi.get_outermost().get_name(), unreal.AssetRegistryDependencyOptions())
            tex = [str(d) for d in deps or [] if "Texture" in str(d) or "texture" in str(d)]
        rows.append([str(m.material_slot_name), mi.get_path_name() if mi else None, mi.get_class().get_name() if mi else None, tex])
    out[path.rsplit("/", 1)[1]] = rows
out

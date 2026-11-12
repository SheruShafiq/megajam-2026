# Editor Python. ARGS: {"folders": ["/Game/Anim/Accused", ...]}
# Every package the clips depend on (hard and soft), so we know what must travel with them.
import unreal

reg = unreal.AssetRegistryHelpers.get_asset_registry()
opts = unreal.AssetRegistryDependencyOptions(include_soft_package_references=True, include_hard_package_references=True,
                                              include_searchable_names=False, include_soft_management_references=False,
                                              include_hard_management_references=False)
deps, redirectors, checked = set(), [], 0
for folder in ARGS["folders"]:
    for d in reg.get_assets_by_path(folder, recursive=True):
        if str(d.asset_class_path.asset_name) == "ObjectRedirector":
            redirectors.append(str(d.package_name))
            continue
        checked += 1
        for dep in reg.get_dependencies(d.package_name, opts) or []:
            deps.add(str(dep))
{"checked": checked, "redirectors": redirectors, "depends_on": sorted(deps)}

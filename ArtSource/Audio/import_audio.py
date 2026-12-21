"""Import the six variations per weapon and space. Run in UE editor with -ExecutePythonScript."""
from pathlib import Path
import unreal as u

root = Path(u.Paths.project_saved_dir()).resolve() / "Dock04/Audio/Waves"
dest = "/Game/PointBlank/Audio/Guns"
lib = u.EditorAssetLibrary
tasks = []
for slot in range(3):
    for room in range(3):
        for variant in range(6):
            name = f"W{slot}_{room}_{variant}"
            source = root / (name + ".wav")
            assert source.is_file()
            if lib.does_asset_exist(dest + "/" + name):
                continue
            task = u.AssetImportTask()
            task.filename = str(source)
            task.destination_path = dest
            task.destination_name = name
            task.automated = True
            task.save = True
            tasks.append(task)
if tasks:
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    assert all(len(t.imported_object_paths) == 1 for t in tasks)
u.log("PB Audio complete bank")
name = "MS_PB_Shot"
if not lib.does_asset_exist(dest + "/" + name):
    engine = u.get_engine_subsystem(u.MetaSoundBuilderSubsystem)
    editor = u.get_editor_subsystem(u.MetaSoundEditorSubsystem)
    def check(result):
        if result != u.MetaSoundBuilderResult.SUCCEEDED:
            raise RuntimeError(str(result))
    def handle(pair):
        check(pair[1])
        return pair[0]
    graph, trigger, finish, outputs, result = engine.create_source_builder("PBShot")
    check(result)
    node_class = u.MetasoundFrontendClassName()
    for key, value in [("namespace", "UE"), ("name", "Wave Player"), ("variant", "Mono")]:
        node_class.set_editor_property(key, value)
    player = handle(graph.add_node_by_class_name(node_class))
    def pin(label):
        return handle(graph.find_node_input_by_name(player, label))
    def out(label):
        return handle(graph.find_node_output_by_name(player, label))
    wave = engine.create_object_meta_sound_literal(u.load_asset(dest + "/W0_0_0"))
    sample = handle(graph.add_graph_input_node("Report", "WaveAsset", wave))
    check(graph.connect_nodes(sample, pin("Wave Asset")))
    check(graph.connect_nodes(trigger, pin("Play")))
    check(graph.connect_nodes(out("On Finished"), finish))
    check(graph.connect_nodes(out("Out Mono"), outputs[0]))
    asset = handle(editor.build_to_asset(graph, "PointBlank", name, dest))
    assert lib.save_loaded_asset(asset, False)
u.log("PB Audio MetaSound complete")

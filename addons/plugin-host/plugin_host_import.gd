@tool
extends EditorPlugin

var plugin_host_dock: EditorPluginHostInstances


func _enter_tree():
	if DisplayServer.get_name() != "headless":
		plugin_host_dock = (
			preload("res://addons/plugin-host/editor_plugin_host_instances.tscn").instantiate()
		)
		plugin_host_dock.editor_interface = get_editor_interface()
		plugin_host_dock.undo_redo = get_undo_redo()

		add_control_to_bottom_panel(plugin_host_dock, "Audio Plugins")


func _exit_tree():
	if DisplayServer.get_name() != "headless" and plugin_host_dock:
		remove_control_from_bottom_panel(plugin_host_dock)

	if plugin_host_dock:
		plugin_host_dock.queue_free()


func _has_main_screen():
	return false


func _make_visible(_visible):
	pass


func _get_plugin_name():
	return "PluginHost"


func _get_plugin_icon():
	return EditorInterface.get_editor_theme().get_icon("Node", "EditorIcons")

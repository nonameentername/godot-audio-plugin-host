@tool
extends EditorPlugin

var audio_plugin_host_dock: EditorAudioPluginHostInstances


func _enter_tree():
	if DisplayServer.get_name() != "headless":
		audio_plugin_host_dock = (
			preload("res://addons/audio-plugin-host/editor_audio_plugin_host_instances.tscn")
			. instantiate()
		)
		audio_plugin_host_dock.editor_interface = get_editor_interface()
		audio_plugin_host_dock.undo_redo = get_undo_redo()

		add_control_to_bottom_panel(audio_plugin_host_dock, "Audio Plugins")


func _exit_tree():
	if DisplayServer.get_name() != "headless" and audio_plugin_host_dock:
		remove_control_from_bottom_panel(audio_plugin_host_dock)

	if audio_plugin_host_dock:
		audio_plugin_host_dock.queue_free()


func _has_main_screen():
	return false


func _make_visible(_visible):
	pass


func _get_plugin_name():
	return "AudioPluginHost"


func _get_plugin_icon():
	return EditorInterface.get_editor_theme().get_icon("Node", "EditorIcons")

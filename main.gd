extends Node2D

@onready var dropdown: OptionButton = $OptionButton
var editor: PluginEditor
var plugin: AudioPluginHostInstance
var bus = 0
var channel = 0


func _ready():
	if DisplayServer.get_name() != "headless":
		OS.open_midi_inputs()

	editor = $plugin_editor
	print(
		"godot-audio-plugin-host version: ",
		AudioPluginHostServer.get_version(),
		" build: ",
		AudioPluginHostServer.get_build()
	)
	AudioPluginHostServer.layout_changed.connect(_on_layout_changed)
	AudioPluginHostServer.plugin_ready.connect(_on_plugin_ready)


func _on_layout_changed():
	pass


func _input(input_event):
	if input_event is InputEventMIDI and plugin != null:
		_send_midi_info(input_event)


func _send_midi_info(midi_event):
	if midi_event.message == MIDI_MESSAGE_NOTE_ON:
		plugin.note_on(bus, channel, midi_event.pitch, midi_event.velocity)
	if midi_event.message == MIDI_MESSAGE_NOTE_OFF:
		plugin.note_off(bus, channel, midi_event.pitch)
	if midi_event.message == MIDI_MESSAGE_CONTROL_CHANGE:
		plugin.control_change(
			bus, channel, midi_event.controller_number, midi_event.controller_value
		)
	if midi_event.message == MIDI_MESSAGE_PITCH_BEND:
		plugin.pitch_bend(bus, channel, midi_event.pitch)


func _on_plugin_ready(_instance_name: String):
	plugin = AudioPluginHostServer.get_instance("Main")
	if plugin == null:
		return

	dropdown.clear()
	for preset in plugin.get_presets():
		dropdown.add_item(preset)

	editor.initialize(plugin)


func _process(_delta):
	pass


func _on_check_button_toggled(toggled_on: bool):
	if plugin == null:
		return
	if toggled_on:
		plugin.note_on(bus, channel, 60, 90)
	else:
		plugin.note_off(bus, channel, 60)


func _on_check_button_2_toggled(toggled_on: bool):
	if plugin == null:
		return
	if toggled_on:
		plugin.note_on(bus, channel, 64, 90)
	else:
		plugin.note_off(bus, channel, 64)


func _on_check_button_3_toggled(toggled_on: bool):
	if plugin == null:
		return
	if toggled_on:
		plugin.note_on(bus, channel, 67, 90)
	else:
		plugin.note_off(bus, channel, 67)


func _on_v_slider_value_changed(value: float):
	if plugin != null and plugin.get_input_parameters().size() > 0:
		plugin.set_input_parameter(0, value)
		editor.update(plugin)


func _on_option_button_item_selected(index: int) -> void:
	if plugin == null:
		return
	var preset = dropdown.get_item_text(index)
	plugin.load_preset(preset)
	editor.update(plugin)

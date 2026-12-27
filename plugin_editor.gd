extends Node2D
class_name PluginEditor

var plugin: AudioPluginHostInstance
var slider_scene: PackedScene
var dropdown_scene: PackedScene
var container: VBoxContainer
var controls_by_index: Dictionary = {}


func _ready():
	slider_scene = preload("res://plugin_control_slider.tscn")
	dropdown_scene = preload("res://plugin_control_dropdown.tscn")
	container = $ScrollContainer/VBoxContainer


func initialize(plugin_instance: AudioPluginHostInstance):
	plugin = plugin_instance
	controls_by_index.clear()
	for child in container.get_children():
		child.queue_free()

	for param in plugin_instance.get_input_parameters():
		if param.hidden:
			continue

		var value := plugin_instance.get_input_parameter(param.index)

		if param.get_choice_count() > 0:
			var dropdown: PluginControlDropdown = dropdown_scene.instantiate()
			dropdown.call_deferred("initialize", param, value)
			dropdown.value_changed.connect(_on_value_changed)
			container.add_child(dropdown)
			controls_by_index[param.index] = dropdown
		else:
			var slider: PluginControlSlider = slider_scene.instantiate()
			slider.call_deferred("initialize", param, value)
			slider.value_changed.connect(_on_value_changed)
			container.add_child(slider)
			controls_by_index[param.index] = slider


func update(plugin_instance: AudioPluginHostInstance):
	plugin = plugin_instance
	for param in plugin_instance.get_input_parameters():
		if not controls_by_index.has(param.index):
			continue
		var value := plugin_instance.get_input_parameter(param.index)
		var control = controls_by_index[param.index]
		if control is PluginControlDropdown:
			control.set_value(value)
		elif control is PluginControlSlider:
			control.set_value(value, false)


func _on_value_changed(param_index: int, value: float):
	if plugin:
		plugin.set_input_parameter(param_index, value)

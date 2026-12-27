extends HBoxContainer
class_name PluginControlDropdown

signal value_changed(param_index: int, value: float)

@onready var label: Label = $Label
@onready var dropdown: OptionButton = $OptionButton

var param_index: int
var _updating := false


func initialize(param: AudioPluginHostParameter, value: float) -> void:
	param_index = param.index
	label.text = param.name if not param.name.is_empty() else param.symbol

	dropdown.clear()
	var choices := param.get_choices()
	for choice_label in choices:
		var idx := dropdown.item_count
		dropdown.add_item(str(choice_label))
		dropdown.set_item_metadata(idx, float(choices[choice_label]))

	set_value(value)


func set_value(value: float) -> void:
	_updating = true
	for i in range(dropdown.item_count):
		var meta = dropdown.get_item_metadata(i)
		if meta != null and is_equal_approx(float(meta), value):
			dropdown.select(i)
			break
	_updating = false


func _on_option_button_item_selected(index: int) -> void:
	if _updating:
		return
	var meta = dropdown.get_item_metadata(index)
	if meta != null:
		emit_signal("value_changed", param_index, float(meta))

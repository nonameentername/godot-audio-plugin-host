extends HBoxContainer
class_name PluginControlSlider

signal value_changed(param_index: int, value: float)

@onready var label: Label = $Label
@onready var slider: HSlider = $HSlider
@onready var line_edit: LineEdit = $LineEdit

var param_index: int
var min_value: float
var max_value: float
var logarithmic: bool
var stepped: bool
var decimals: int = 3

var _updating := false

const EPSILON := 0.0001


func initialize(param: AudioPluginHostParameter, value: float) -> void:
	param_index = param.index
	min_value = param.min_value
	max_value = param.max_value
	logarithmic = param.logarithmic
	stepped = param.stepped or param.toggle

	var display := param.name if not param.name.is_empty() else param.symbol
	if not param.unit.is_empty():
		display = "%s (%s)" % [display, param.unit]
	label.text = display

	if logarithmic:
		slider.min_value = 0.0
		slider.max_value = 1.0
		slider.step = 0.001
	else:
		slider.min_value = min_value
		slider.max_value = max_value

		if stepped:
			slider.step = 1.0
		elif param.step_count > 0:
			slider.step = (max_value - min_value) / float(param.step_count)
		else:
			slider.step = 0.001

	set_value(value, false)


func set_value(value: float, emit: bool = false) -> void:
	_update_ui_from_parameter(value, emit)


func _normalized_to_log(normalized_value: float) -> float:
	if max_value <= 0.0:
		return 0.0

	if min_value == max_value:
		return min_value

	if min_value <= 0.0:
		if normalized_value <= 0.0:
			return 0.0
		return EPSILON * pow(max_value / EPSILON, normalized_value)

	return min_value * pow(max_value / min_value, normalized_value)


func _log_to_norm(value: float) -> float:
	if max_value <= 0.0:
		return 0.0

	if min_value == max_value:
		return 0.0

	if min_value <= 0.0:
		if value <= 0.0:
			return 0.0
		return log(value / EPSILON) / log(max_value / EPSILON)

	return log(value / min_value) / log(max_value / min_value)


func _format_value(value: float) -> String:
	if stepped:
		value = round(value)

	return str(snapped(value, pow(10.0, -decimals)))


func _clamp_and_quantize(value: float) -> float:
	var low_value := min_value

	if logarithmic and min_value <= 0.0:
		low_value = 0.0

	value = clamp(value, low_value, max_value)

	if stepped:
		value = round(value)

	return value


func _on_h_slider_value_changed(sv: float) -> void:
	if _updating:
		return

	_updating = true
	var param_value: float

	if logarithmic:
		param_value = _normalized_to_log(sv)
	else:
		param_value = sv

	param_value = _clamp_and_quantize(param_value)
	line_edit.text = _format_value(param_value)

	emit_signal("value_changed", param_index, param_value)

	_updating = false


func _apply_text(text: String) -> void:
	if _updating:
		return

	text = text.strip_edges()

	if text == "" or not text.is_valid_float():
		return

	_updating = true
	var value := _clamp_and_quantize(text.to_float())

	if logarithmic:
		var normalized_value := _log_to_norm(value)
		slider.value = clamp(normalized_value, 0.0, 1.0)
	else:
		slider.value = value

	line_edit.text = _format_value(value)

	emit_signal("value_changed", param_index, value)

	_updating = false


func _update_ui_from_parameter(value: float, emit: bool = true) -> void:
	value = _clamp_and_quantize(value)
	_updating = true

	if logarithmic:
		var normalized_value := _log_to_norm(value)
		slider.value = clamp(normalized_value, 0.0, 1.0)
	else:
		slider.value = value

	line_edit.text = _format_value(value)

	if emit:
		emit_signal("value_changed", param_index, value)

	_updating = false


func _on_line_edit_text_submitted(text: String) -> void:
	_apply_text(text)


func _on_line_edit_focus_exited() -> void:
	_apply_text(line_edit.text)

@tool
extends PanelContainer
class_name EditorAudioPluginHostInstance

var editor_interface: EditorInterface
var dark_theme = false
var audio_meter: EditorAudioMeterNotchesAudioPluginHost
var audio_meter2: EditorAudioMeterNotchesAudioPluginHost
var audio_value_preview_box: Panel
var audio_value_preview_label: Label
var solo: Button
var mute: Button
var bypass: Button
var ui_btn: Button
var options: MenuButton
var tree: Tree
var add_instrument: TreeItem
var slider: VSlider
var preview_timer: Timer
var initialized = false
var updating_instance: bool
var plugin_name_edit: LineEdit
var is_main: bool
var enabled_vu: GradientTexture2D
var disabled_vu: GradientTexture2D
var active_bus_texture: Texture2D
var hovering_drop: bool
var editor_instances: EditorAudioPluginHostInstances
var undo_redo: EditorUndoRedoManager
var channel_container: BoxContainer
var plugin_uri_label: LineEdit
var plugin_file_hbox: HBoxContainer
var plugin_option: OptionButton


class Channel:
	var prev_active: bool
	var peak: float = 0
	var vu: TextureProgressBar


var channels: Array[Channel]
var named_channels: Array[Channel]


func _init():
	add_user_signal("duplicate_request")
	add_user_signal("delete_request")
	add_user_signal("vol_reset_request")
	add_user_signal("drop_end_request")
	add_user_signal("dropped")

	updating_instance = false
	hovering_drop = false


func _ready():
	plugin_name_edit = $VBoxContainer/LineEdit
	channel_container = $VBoxContainer/HBoxContainer2/Channels
	slider = $VBoxContainer/HBoxContainer2/Channels/Slider
	audio_value_preview_box = $VBoxContainer/HBoxContainer2/Channels/Slider/AudioValuePreview
	audio_value_preview_label = $VBoxContainer/HBoxContainer2/Channels/Slider/AudioValuePreview/AudioPreviewHBox/AudioPreviewLabel
	solo = $VBoxContainer/HBoxContainer/LeftHBox/solo
	mute = $VBoxContainer/HBoxContainer/LeftHBox/mute
	bypass = $VBoxContainer/HBoxContainer/LeftHBox/bypass
	ui_btn = $VBoxContainer/HBoxContainer/LeftHBox/ui
	options = $VBoxContainer/HBoxContainer/RightHBox/options
	tree = $VBoxContainer/Tree
	plugin_uri_label = $VBoxContainer/HBoxContainer3/LeftHBox/Label
	plugin_file_hbox = $VBoxContainer/HBoxContainer3/RightHBox
	preview_timer = $Timer
	plugin_option = $VBoxContainer/HBoxContainer3/LeftHBox/PluginOption

	var custom_theme = Theme.new()
	var empty_texture = ImageTexture.new()
	empty_texture.create_placeholder()

	custom_theme.set_icon("radio_checked", "PopupMenu", empty_texture)
	custom_theme.set_icon("radio_unchecked", "PopupMenu", empty_texture)

	var popup_menu = plugin_option.get_popup()
	popup_menu.theme = custom_theme

	_populate_plugin_options()

	initialized = true

	focus_mode = Control.FOCUS_CLICK

	options.shortcut_context = self
	var popup = options.get_popup()

	popup.clear()

	var input_event: InputEventKey = InputEventKey.new()
	input_event.ctrl_pressed = true
	input_event.command_or_control_autoremap = true
	input_event.keycode = KEY_D
	var shortcut: Shortcut = Shortcut.new()
	shortcut.events = [input_event]
	shortcut.resource_name = "Duplicate Audio Plugin"

	popup.add_shortcut(shortcut, 1)

	input_event = InputEventKey.new()
	input_event.keycode = KEY_DELETE
	shortcut = Shortcut.new()
	shortcut.events = [input_event]
	shortcut.resource_name = "Delete Audio Plugin"
	popup.add_shortcut(shortcut)
	popup.set_item_disabled(1, is_main)

	shortcut = Shortcut.new()
	shortcut.resource_name = "Reset volume"
	popup.add_shortcut(shortcut)

	popup.connect("index_pressed", _popup_pressed)

	tree.hide_root = true
	tree.hide_folding = true
	tree.allow_rmb_select = true
	tree.focus_mode = FOCUS_CLICK
	tree.allow_reselect = true

	update_instance()
	_update_theme()


func _populate_plugin_options():
	plugin_option.clear()

	var backends := AudioPluginHostServer.get_backends()
	var show_format_groups := backends.size() > 1

	for format_id in backends:
		var format_plugins := AudioPluginHostServer.get_plugins(format_id)
		if format_plugins.is_empty():
			continue

		var display_name := AudioPluginHostServer.get_backend_display_name(format_id)
		if display_name.is_empty():
			display_name = format_id.to_upper()

		if show_format_groups:
			plugin_option.add_separator(display_name)

		for plugin_uri in format_plugins:
			var plugin_name := AudioPluginHostServer.get_plugin_name(plugin_uri)
			if plugin_name.is_empty():
				plugin_name = plugin_uri
			var label := (
				"[%s] %s" % [display_name, plugin_name] if show_format_groups else plugin_name
			)
			var idx := plugin_option.item_count
			plugin_option.add_item(label)
			plugin_option.set_item_metadata(idx, plugin_uri)


func _create_channel_progress_bar():
	var channel_progress_bar: TextureProgressBar = TextureProgressBar.new()
	channel_progress_bar.fill_mode = TextureProgressBar.FILL_BOTTOM_TO_TOP
	channel_progress_bar.min_value = -80
	channel_progress_bar.max_value = 24
	channel_progress_bar.step = 0.1

	channel_progress_bar.texture_under = enabled_vu
	channel_progress_bar.tint_under = EditorInterface.get_editor_settings().get_setting(
		"editors/audio_buses/tint_under_color"
	)
	channel_progress_bar.tint_over = EditorInterface.get_editor_settings().get_setting(
		"editors/audio_buses/tint_over_color"
	)
	channel_progress_bar.texture_progress = enabled_vu

	return channel_progress_bar


func _create_channel():
	var channel: Channel = Channel.new()
	channel.peak = -200
	channel.prev_active = false

	return channel


func _update_visible_channels():
	for channel in channel_container.get_children():
		if is_instance_of(channel, TextureProgressBar):
			channel_container.remove_child(channel)
			channel.queue_free()

	channels.clear()
	var channel_count := AudioPluginHostServer.get_channel_count(get_index())
	channels.resize(channel_count)

	for i in range(0, channel_count):
		var channel: Channel = _create_channel()
		var channel_progress_bar: TextureProgressBar = _create_channel_progress_bar()
		channel.vu = channel_progress_bar
		channels[i] = channel
		channel_container.add_child(channel_progress_bar)

	if is_instance_valid(audio_meter):
		channel_container.move_child(audio_meter, channel_container.get_child_count())

	named_channels.clear()


func _process(_delta):
	if not initialized:
		return

	if channels.size() != AudioPluginHostServer.get_channel_count(get_index()):
		_update_visible_channels()

	for i in range(0, channels.size()):
		var real_peak = -100

		if AudioPluginHostServer.is_channel_active(get_index(), i):
			real_peak = max(
				real_peak, AudioPluginHostServer.get_channel_peak_volume_db(get_index(), i)
			)

		_update_channel_vu(channels[i], real_peak)

	_sync_ui_button()


func _update_channel_vu(channel, real_peak):
	if real_peak > channel.peak:
		channel.peak = real_peak
	else:
		channel.peak -= get_process_delta_time() * 60.0
	channel.vu.value = channel.peak

	if _scaled_db_to_normalized_volume(channel.peak) > 0:
		channel.vu.texture_over = null
	else:
		channel.vu.texture_over = disabled_vu


func _notification(what):
	match what:
		NOTIFICATION_THEME_CHANGED:
			if not initialized:
				return
			_update_theme()

		NOTIFICATION_DRAW:
			if is_main:
				draw_style_box(
					get_theme_stylebox("master", "EditorAudioBus"), Rect2(Vector2(), size)
				)
			elif has_focus():
				draw_style_box(
					get_theme_stylebox("focus", "EditorAudioBus"), Rect2(Vector2(), size)
				)
			else:
				draw_style_box(
					get_theme_stylebox("normal", "EditorAudioBus"), Rect2(Vector2(), size)
				)

			if get_index() != 0 and hovering_drop:
				var accent: Color = get_theme_color("accent_color", "Editor")
				accent.a *= 0.7
				draw_rect(Rect2(Vector2(), size), accent, false)

		NOTIFICATION_PROCESS:
			pass

		NOTIFICATION_MOUSE_EXIT:
			if hovering_drop:
				hovering_drop = false
				queue_redraw()

		NOTIFICATION_DRAG_END:
			if hovering_drop:
				hovering_drop = false
				queue_redraw()


func _hide_value_preview():
	audio_value_preview_box.hide()


func _show_value(value):
	var db: float
	if Input.is_key_pressed(KEY_CTRL):
		db = round(_normalized_volume_to_scaled_db(value))
	else:
		db = _normalized_volume_to_scaled_db(value)

	var text: String

	if is_zero_approx(snapped(db, 0.1)):
		text = " 0.0 dB"
	else:
		text = "%.1f dB" % db

	slider.tooltip_text = text
	audio_value_preview_label.text = text
	var slider_size: Vector2 = slider.size
	var slider_position: Vector2 = slider.global_position
	var vert_padding: float = 10.0
	var box_position: Vector2 = Vector2(
		slider_size.x, (slider_size.y - vert_padding) * (1.0 - slider.value) - vert_padding
	)
	audio_value_preview_box.position = slider_position + box_position
	audio_value_preview_box.size = audio_value_preview_label.size

	if slider.has_focus() and not audio_value_preview_box.visible:
		audio_value_preview_box.show()
	preview_timer.start()


func _tab_changed(_tab: int):
	if updating_instance:
		return

	_update_slider()


func _value_changed(normalized):
	if updating_instance:
		return

	updating_instance = true

	var db: float = _normalized_volume_to_scaled_db(normalized)
	if Input.is_key_pressed(KEY_CTRL):
		slider.value = _scaled_db_to_normalized_volume(round(db))

	undo_redo.create_action("Change Plugin Volume", UndoRedo.MERGE_ENDS)
	undo_redo.add_do_method(AudioPluginHostServer, "set_volume_db", get_index(), db)
	undo_redo.add_undo_method(
		AudioPluginHostServer,
		"set_volume_db",
		get_index(),
		AudioPluginHostServer.get_volume_db(get_index())
	)
	undo_redo.add_do_method(editor_instances, "_update_instance", get_index())
	undo_redo.add_undo_method(editor_instances, "_update_instance", get_index())
	undo_redo.commit_action()

	updating_instance = false


func _normalized_volume_to_scaled_db(normalized):
	if normalized > 0.6:
		return 22.22 * normalized - 16.2
	elif normalized < 0.05:
		return 830.72 * normalized - 80.0
	else:
		return 45.0 * pow(normalized - 1.0, 3)


func _scaled_db_to_normalized_volume(db):
	if db > -2.88:
		return (db + 16.2) / 22.22
	elif db < -38.602:
		return (db + 80.0) / 830.72
	else:
		if db < 0.0:
			var positive_x: float = pow(abs(db) / 45.0, 1.0 / 3.0) + 1.0
			var translation: Vector2 = Vector2(1.0, 0.0) - Vector2(positive_x, abs(db))
			var reflected_position: Vector2 = Vector2(1.0, 0.0) + translation
			return reflected_position.x
		else:
			return pow(db / 45.0, 1.0 / 3.0) + 1.0


func _update_theme():
	if not editor_interface:
		return

	var base_color: Color = EditorInterface.get_editor_settings().get_setting(
		"interface/theme/base_color"
	)

	dark_theme = base_color.v < .5

	var solo_color = Color(1.0, 0.89, 0.22) if dark_theme else Color(1.0, 0.92, 0.44)
	solo.add_theme_color_override("icon_pressed_color", solo_color)
	solo.icon = get_theme_icon("AudioBusSolo", "EditorIcons")

	var mute_color = Color(1.0, 0.16, 0.16) if dark_theme else Color(1.0, 0.44, 0.44)
	mute.add_theme_color_override("icon_pressed_color", mute_color)
	mute.icon = get_theme_icon("AudioBusMute", "EditorIcons")

	var bypass_color = Color(0.13, 0.8, 1.0) if dark_theme else Color(0.44, 0.87, 1.0)
	bypass.add_theme_color_override("icon_pressed_color", bypass_color)
	bypass.icon = get_theme_icon("AudioBusBypass", "EditorIcons")

	if ui_btn:
		var ui_color = Color(0.4, 0.9, 0.55) if dark_theme else Color(0.2, 0.72, 0.35)
		ui_btn.add_theme_color_override("icon_pressed_color", ui_color)
		ui_btn.icon = get_theme_icon("Edit", "EditorIcons")

	options.icon = get_theme_icon("GuiTabMenuHl", "EditorIcons")

	audio_value_preview_label.add_theme_color_override(
		"font_color", get_theme_color("font_color", "TooltipLabel")
	)
	audio_value_preview_label.add_theme_color_override(
		"font_shadow_color", get_theme_color("font_shadow_color", "TooltipLabel")
	)
	audio_value_preview_box.add_theme_stylebox_override(
		"panel", get_theme_stylebox("panel", "TooltipPanel")
	)

	tree.custom_minimum_size = Vector2.ZERO
	tree.clear()
	tree.create_item()

	if not tree.button_clicked.is_connected(_tree_button_clicked):
		tree.button_clicked.connect(_tree_button_clicked)
	if not tree.custom_item_clicked.is_connected(_tree_custom_item_clicked):
		tree.custom_item_clicked.connect(_tree_custom_item_clicked)

	var gradient_offsets = [0.0, 0.72, 0.74]

	enabled_vu = GradientTexture2D.new()
	enabled_vu.gradient = Gradient.new()
	enabled_vu.gradient.offsets = gradient_offsets
	enabled_vu.gradient.colors = [
		EditorInterface.get_editor_settings().get_setting(
			"editors/audio_buses/active_min_db_color"
		),
		EditorInterface.get_editor_settings().get_setting(
			"editors/audio_buses/active_normalized_db_color"
		),
		EditorInterface.get_editor_settings().get_setting("editors/audio_buses/active_max_db_color")
	]

	enabled_vu.width = 16 * EditorInterface.get_editor_scale()
	enabled_vu.height = 128 * EditorInterface.get_editor_scale()
	enabled_vu.fill_from = Vector2(0.0, 1.0)
	enabled_vu.fill_to = Vector2(0.0, 0.0)

	disabled_vu = GradientTexture2D.new()
	disabled_vu.gradient = Gradient.new()
	disabled_vu.gradient.offsets = gradient_offsets
	disabled_vu.gradient.colors = [
		EditorInterface.get_editor_settings().get_setting(
			"editors/audio_buses/inactive_min_db_color"
		),
		EditorInterface.get_editor_settings().get_setting(
			"editors/audio_buses/inactive_normalized_db_color"
		),
		EditorInterface.get_editor_settings().get_setting(
			"editors/audio_buses/inactive_max_db_color"
		)
	]

	disabled_vu.width = 16 * EditorInterface.get_editor_scale()
	disabled_vu.height = 128 * EditorInterface.get_editor_scale()
	disabled_vu.fill_from = Vector2(0.0, 1.0)
	disabled_vu.fill_to = Vector2(0.0, 0.0)

	if not is_instance_valid(audio_meter):
		audio_meter = EditorAudioMeterNotchesAudioPluginHost.new()
		channel_container.add_child(audio_meter)

	if not is_instance_valid(audio_meter2):
		audio_meter2 = EditorAudioMeterNotchesAudioPluginHost.new()


func _tree_button_clicked(item: TreeItem, _column: int, _id: int, _mouse_button_index: int):
	if item == add_instrument:
		pass


func _tree_custom_item_clicked(_mouse_button_index: int):
	pass


func _get_drag_data(at_position):
	if get_index() == 0:
		return

	var control: Control = Control.new()
	var panel: Panel = Panel.new()
	control.add_child(panel)
	panel.modulate = Color(1, 1, 1, 0.7)
	panel.add_theme_stylebox_override("panel", get_theme_stylebox("focus", "Button"))
	panel.set_size(get_size())
	panel.set_position(-at_position)
	set_drag_preview(control)
	var dictionary: Dictionary = {"type": "move_instance", "index": get_index()}

	if get_index() < AudioPluginHostServer.get_instance_count() - 1:
		emit_signal("drop_end_request")

	return dictionary


func _can_drop_data(_at_position, data):
	if get_index() == 0:
		return false

	if data.has("type") and data["type"] == "move_instance" and int(data["index"]) != get_index():
		hovering_drop = true
		return true

	return false


func _drop_data(_at_position, data):
	emit_signal("dropped", data["index"], get_index())


func _popup_pressed(option: int):
	match option:
		2:
			emit_signal("vol_reset_request")
		1:
			emit_signal("delete_request")
		0:
			emit_signal("duplicate_request", get_index())


func update_instance():
	if updating_instance:
		return

	updating_instance = true

	var index: int = get_index()

	var db_value: float = AudioPluginHostServer.get_volume_db(index)
	slider.value = _scaled_db_to_normalized_volume(db_value)
	plugin_name_edit.text = AudioPluginHostServer.get_instance_name(index)

	if is_main:
		plugin_name_edit.editable = false

	solo.button_pressed = AudioPluginHostServer.is_solo(index)
	mute.button_pressed = AudioPluginHostServer.is_mute(index)
	bypass.button_pressed = AudioPluginHostServer.is_bypassing(index)
	_sync_ui_button()

	var plugin_uri := AudioPluginHostServer.get_uri(index)

	if plugin_uri:
		plugin_uri_label.text = plugin_uri
		var matched := false
		for i in range(plugin_option.item_count):
			if plugin_option.get_item_metadata(i) == plugin_uri:
				plugin_option.select(i)
				matched = true
				break
		if not matched:
			plugin_option.select(-1)
	else:
		plugin_uri_label.text = "<empty>"
		plugin_option.select(-1)

	_update_slider()

	updating_instance = false


func _update_slider():
	pass


func _solo_toggled():
	updating_instance = true

	undo_redo.create_action("Toggle Plugin Solo")
	undo_redo.add_do_method(AudioPluginHostServer, "set_solo", get_index(), solo.is_pressed())
	undo_redo.add_undo_method(
		AudioPluginHostServer, "set_solo", get_index(), AudioPluginHostServer.is_solo(get_index())
	)
	undo_redo.add_do_method(editor_instances, "_update_instance", get_index())
	undo_redo.add_undo_method(editor_instances, "_update_instance", get_index())
	undo_redo.commit_action()

	updating_instance = false


func _mute_toggled():
	updating_instance = true

	undo_redo.create_action("Toggle Plugin Mute")
	undo_redo.add_do_method(AudioPluginHostServer, "set_mute", get_index(), mute.is_pressed())
	undo_redo.add_undo_method(
		AudioPluginHostServer, "set_mute", get_index(), AudioPluginHostServer.is_mute(get_index())
	)
	undo_redo.add_do_method(editor_instances, "_update_instance", get_index())
	undo_redo.add_undo_method(editor_instances, "_update_instance", get_index())
	undo_redo.commit_action()

	updating_instance = false


func _bypass_toggled():
	updating_instance = true

	undo_redo.create_action("Toggle Plugin Bypass")
	undo_redo.add_do_method(AudioPluginHostServer, "set_bypass", get_index(), bypass.is_pressed())
	undo_redo.add_undo_method(
		AudioPluginHostServer,
		"set_bypass",
		get_index(),
		AudioPluginHostServer.is_bypassing(get_index())
	)
	undo_redo.add_do_method(editor_instances, "_update_instance", get_index())
	undo_redo.add_undo_method(editor_instances, "_update_instance", get_index())
	undo_redo.commit_action()

	updating_instance = false


func _sync_ui_button():
	if not ui_btn:
		return
	var inst_name := AudioPluginHostServer.get_instance_name(get_index())
	var inst := AudioPluginHostServer.get_instance(inst_name)
	if inst == null or not inst.has_ui():
		ui_btn.disabled = true
		ui_btn.set_pressed_no_signal(false)
		return
	ui_btn.disabled = false
	ui_btn.set_pressed_no_signal(inst.is_ui_open())


func _ui_toggled():
	var inst_name := AudioPluginHostServer.get_instance_name(get_index())
	var inst := AudioPluginHostServer.get_instance(inst_name)
	if inst == null:
		ui_btn.set_pressed_no_signal(false)
		return

	if ui_btn.is_pressed():
		if not inst.open_ui():
			ui_btn.set_pressed_no_signal(false)
	else:
		inst.close_ui()
		AudioPluginHostServer.set_edited(true)


func _name_changed(new_name: String):
	if updating_instance:
		return

	updating_instance = true

	if new_name == AudioPluginHostServer.get_instance_name(get_index()):
		updating_instance = false
		return new_name

	var attempt: String = new_name
	var attempts: int = 1

	while true:
		var name_free: bool = true
		for i in range(0, AudioPluginHostServer.get_instance_count()):
			if AudioPluginHostServer.get_instance_name(i) == attempt:
				name_free = false
				break

		if name_free:
			break

		attempts += 1
		attempt = new_name + " " + str(attempts)

	var current: String = AudioPluginHostServer.get_instance_name(get_index())

	undo_redo.create_action("Rename Audio Plugin")
	undo_redo.add_do_method(editor_instances, "_set_renaming", true)
	undo_redo.add_undo_method(editor_instances, "_set_renaming", true)

	undo_redo.add_do_method(AudioPluginHostServer, "set_instance_name", get_index(), attempt)
	undo_redo.add_undo_method(AudioPluginHostServer, "set_instance_name", get_index(), current)

	undo_redo.add_do_method(editor_instances, "_update_instance", get_index())
	undo_redo.add_undo_method(editor_instances, "_update_instance", get_index())

	undo_redo.add_do_method(editor_instances, "_set_renaming", false)
	undo_redo.add_undo_method(editor_instances, "_set_renaming", false)
	undo_redo.commit_action()

	updating_instance = false

	return attempt


func _resource_changed(_resource: Resource):
	pass


func _name_focus_exit():
	plugin_name_edit.text = _name_changed(plugin_name_edit.get_text())


func resource_saved(_resource: Resource):
	pass


func _resource_selected(resource: Resource, _inspect: bool):
	EditorInterface.edit_resource(resource)


func _on_plugin_option_item_selected(index: int) -> void:
	var uri = plugin_option.get_item_metadata(index)
	if uri == null:
		return

	updating_instance = true

	undo_redo.create_action("Set Plugin URI")
	undo_redo.add_do_method(AudioPluginHostServer, "set_uri", get_index(), str(uri))
	undo_redo.add_undo_method(
		AudioPluginHostServer, "set_uri", get_index(), AudioPluginHostServer.get_uri(get_index())
	)
	undo_redo.add_do_method(editor_instances, "_update_instance", get_index())
	undo_redo.add_undo_method(editor_instances, "_update_instance", get_index())
	undo_redo.commit_action()

	updating_instance = false

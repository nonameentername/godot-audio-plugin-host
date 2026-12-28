extends SceneTree

var plugin: AudioPluginHostInstance
var passed: bool = false
var frames_waited: int = 0


func _init():
	var main_scene = preload("res://main.tscn")
	AudioPluginHostServer.layout_changed.connect(_on_layout_changed)
	AudioPluginHostServer.plugin_ready.connect(_on_ready)
	change_scene_to_packed(main_scene)


func _process(_delta: float) -> bool:
	frames_waited += 1

	if passed:
		return true

	if frames_waited > 120:
		push_error("Timed out waiting for plugin_ready")
		quit(1)
		return true

	return false


func _on_layout_changed():
	print("layout_changed")


func _on_ready(instance_name: String):
	print("plugin_ready: ", instance_name)

	var backends := AudioPluginHostServer.get_backends()
	print("Backends: ", backends)
	assert(backends.has("dummy"), "Expected dummy backend to be auto-discovered")
	assert(
		AudioPluginHostServer.get_backend_display_name("dummy") == "Dummy",
		"Expected Dummy display name"
	)

	var plugins := AudioPluginHostServer.get_plugins()
	print("Plugins: ", plugins)
	assert(plugins.has("dummy://sine"), "Expected dummy://sine plugin")
	assert(
		AudioPluginHostServer.get_plugin_name("dummy://sine") == "Dummy Sine Synth",
		"Expected Dummy Sine Synth name"
	)
	assert(
		AudioPluginHostServer.get_plugin_format("dummy://sine") == "dummy", "Expected dummy format"
	)

	plugin = AudioPluginHostServer.get_instance("Main")
	assert(plugin != null, "Expected Main instance")
	assert(plugin.get_format() == "dummy", "Expected dummy format on instance")
	assert(plugin.get_output_channel_count() == 2, "Expected 2 output channels")
	assert(plugin.get_input_midi_count() == 1, "Expected 1 MIDI input")

	var in_params := plugin.get_input_parameters()
	print("Input params: ", in_params.size())
	assert(in_params.size() == 3, "Expected 3 input parameters")
	var gain_param: AudioPluginHostParameter = in_params[0]
	var wave_param: AudioPluginHostParameter = in_params[1]
	assert(gain_param.symbol == "gain" and is_equal_approx(gain_param.default_value, 0.25))
	assert(wave_param.enumeration and wave_param.get_choice_count() == 3)

	plugin.set_input_parameter(0, 0.5)
	assert(is_equal_approx(plugin.get_input_parameter(0), 0.5), "Expected updated gain 0.5")

	var presets := plugin.get_presets()
	print("Presets: ", presets)
	assert(presets.size() == 2, "Expected 2 presets")
	plugin.load_preset("Bright Saw")
	assert(is_equal_approx(plugin.get_input_parameter(1), 2.0), "Expected Bright Saw waveform=2")

	var saved_state := plugin.get_state()
	assert(saved_state.size() > 0, "Expected non-empty state from dummy backend")
	plugin.load_preset("Init")
	assert(is_equal_approx(plugin.get_input_parameter(1), 0.0), "Expected Init waveform=0")
	assert(plugin.set_state(saved_state), "Expected set_state to restore saved state")
	assert(
		is_equal_approx(plugin.get_input_parameter(1), 2.0),
		"Expected restored waveform=2 after set_state"
	)
	assert(not plugin.has_ui(), "Expected dummy backend to report has_ui() == false")
	assert(not plugin.is_ui_open(), "Expected is_ui_open() == false")

	plugin.note_on(0, 0, 64, 64)
	plugin.control_change(0, 0, 1, 64)
	plugin.pitch_bend(0, 0, 8192)
	plugin.note_off(0, 0, 64)

	print("it works!")
	passed = true
	quit(0)

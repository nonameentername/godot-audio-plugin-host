extends SceneTree

var plugin: PluginHostInstance
var passed: bool = false
var frames_waited: int = 0


func _init():
	PluginHostServer.layout_changed.connect(_on_layout_changed)
	PluginHostServer.plugin_ready.connect(_on_ready)


func _process(_delta: float) -> bool:
	frames_waited += 1

	if frames_waited == 2:
		var backends := PluginHostServer.get_backends()
		print("Backends: ", backends)
		assert(backends.has("dummy"), "Expected dummy backend to be auto-discovered")
		assert(
			PluginHostServer.get_backend_display_name("dummy") == "Dummy",
			"Expected Dummy display name"
		)

		var plugins := PluginHostServer.get_plugins()
		print("Plugins: ", plugins)
		assert(plugins.has("dummy://sine"), "Expected dummy://sine plugin")
		assert(
			PluginHostServer.get_plugin_name("dummy://sine") == "Dummy Sine Synth",
			"Expected Dummy Sine Synth name"
		)
		assert(
			PluginHostServer.get_plugin_format("dummy://sine") == "dummy", "Expected dummy format"
		)

		PluginHostServer.set_uri(0, "dummy://sine")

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
	plugin = PluginHostServer.get_instance("Main")
	assert(plugin != null, "Expected Main instance")
	assert(plugin.get_format() == "dummy", "Expected dummy format on instance")
	assert(plugin.get_output_channel_count() == 2, "Expected 2 output channels")
	assert(plugin.get_input_midi_count() == 1, "Expected 1 MIDI input")

	var in_params := plugin.get_input_parameters()
	print("Input params: ", in_params.size())
	assert(in_params.size() == 3, "Expected 3 input parameters")
	var gain_param: PluginHostParameter = in_params[0]
	var wave_param: PluginHostParameter = in_params[1]
	assert(gain_param.symbol == "gain" and is_equal_approx(gain_param.default_value, 0.25))
	assert(wave_param.enumeration and wave_param.get_choice_count() == 3)

	plugin.set_input_parameter(0, 0.5)
	assert(is_equal_approx(plugin.get_input_parameter(0), 0.5), "Expected updated gain 0.5")

	var presets := plugin.get_presets()
	print("Presets: ", presets)
	assert(presets.size() == 2, "Expected 2 presets")
	plugin.load_preset("Bright Saw")
	assert(is_equal_approx(plugin.get_input_parameter(1), 2.0), "Expected Bright Saw waveform=2")

	var stream := AudioStreamPluginHost.new()
	assert(stream.get_instance_name() == "Main", "Expected AudioStreamPluginHost default Main")

	plugin.note_on(0, 0, 64, 64)
	plugin.control_change(0, 0, 1, 64)
	plugin.pitch_bend(0, 0, 8192)
	plugin.note_off(0, 0, 64)

	print("it works!")
	passed = true
	quit(0)

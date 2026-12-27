#include "plugin_host_instance.h"
#include "plugin_host_server.h"

#include <godot_cpp/classes/audio_server.hpp>
#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/error_macros.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

PluginHostInstance::PluginHostInstance() {
    if (AudioServer::get_singleton() != nullptr) {
        mix_rate = AudioServer::get_singleton()->get_mix_rate();
    }

    mutex.instantiate();
    semaphore.instantiate();

    temp_buffer.resize(PLUGIN_HOST_BUFFER_FRAME_SIZE);
    for (int i = 0; i < PLUGIN_HOST_BUFFER_FRAME_SIZE; i++) {
        temp_buffer.ptrw()[i] = 0.0f;
    }
}

PluginHostInstance::~PluginHostInstance() {
    finish();
    destroy_host_handle();
}

void PluginHostInstance::destroy_host_handle() {
    if (host_handle != nullptr) {
        plugin_host_destroy_instance(host_handle);
        host_handle = nullptr;
    }
}

Ref<PluginHostParameter> PluginHostInstance::build_parameter(const PluginHostParamInfo &p_info) const {
    Ref<PluginHostParameter> param = memnew(PluginHostParameter);
    param->set_index(p_info.index);
    param->set_id(static_cast<int>(p_info.id));
    param->set_symbol(p_info.symbol ? String::utf8(p_info.symbol) : String());
    param->set_name(p_info.name ? String::utf8(p_info.name) : String());
    param->set_module(p_info.module ? String::utf8(p_info.module) : String());
    param->set_unit(p_info.unit ? String::utf8(p_info.unit) : String());
    param->set_min_value(p_info.min_value);
    param->set_max_value(p_info.max_value);
    param->set_default_value(p_info.default_value);
    param->set_step_count(p_info.step_count);

    param->set_logarithmic((p_info.flags & PLUGIN_HOST_PARAM_FLAG_LOGARITHMIC) != 0);
    param->set_stepped((p_info.flags & PLUGIN_HOST_PARAM_FLAG_STEPPED) != 0);
    param->set_enumeration((p_info.flags & PLUGIN_HOST_PARAM_FLAG_ENUMERATION) != 0);
    param->set_toggle((p_info.flags & PLUGIN_HOST_PARAM_FLAG_TOGGLE) != 0);
    param->set_automatable((p_info.flags & PLUGIN_HOST_PARAM_FLAG_AUTOMATABLE) != 0);
    param->set_read_only((p_info.flags & PLUGIN_HOST_PARAM_FLAG_READ_ONLY) != 0);
    param->set_hidden((p_info.flags & PLUGIN_HOST_PARAM_FLAG_HIDDEN) != 0);
    param->set_bypass((p_info.flags & PLUGIN_HOST_PARAM_FLAG_BYPASS) != 0);
    param->set_wrap_around((p_info.flags & PLUGIN_HOST_PARAM_FLAG_WRAP_AROUND) != 0);
    param->set_normalized((p_info.flags & PLUGIN_HOST_PARAM_FLAG_NORMALIZED) != 0);

    if (p_info.choices != nullptr) {
        for (size_t j = 0; j < p_info.choice_count; ++j) {
            String label = p_info.choices[j].label ? String::utf8(p_info.choices[j].label) : String();
            param->set_choice(label, p_info.choices[j].value);
        }
    }

    return param;
}

void PluginHostInstance::configure() {
    lock();

    destroy_host_handle();
    input_parameters.clear();
    output_parameters.clear();
    presets.clear();
    input_channels.clear();
    output_channels.clear();

    if (uri.is_empty()) {
        unlock();
        return;
    }

    PluginHostServer *server = PluginHostServer::get_singleton();
    if (server == nullptr || server->get_host_context() == nullptr) {
        unlock();
        return;
    }

    if (AudioServer::get_singleton() != nullptr) {
        mix_rate = AudioServer::get_singleton()->get_mix_rate();
    }

    const CharString uri_utf8 = uri.utf8();
    host_handle = plugin_host_create_instance(server->get_host_context(), uri_utf8.get_data(), mix_rate,
                                              PLUGIN_HOST_BUFFER_FRAME_SIZE);
    if (host_handle == nullptr) {
        UtilityFunctions::push_warning("PluginHostInstance: Failed to load plugin: " + uri);
        unlock();
        return;
    }

    if (plugin_host_instance_prepare(host_handle, PLUGIN_HOST_BUFFER_FRAME_SIZE) == 0) {
        UtilityFunctions::push_warning("PluginHostInstance: Failed to prepare plugin buffers: " + uri);
        destroy_host_handle();
        unlock();
        return;
    }

    const int in_param_count = plugin_host_instance_get_input_parameter_count(host_handle);
    for (int i = 0; i < in_param_count; i++) {
        PluginHostParamInfo info{};
        if (plugin_host_instance_get_input_parameter_info(host_handle, i, &info) != 0) {
            input_parameters.append(build_parameter(info));
            plugin_host_instance_free_parameter_info(host_handle, &info);
        }
    }

    const int out_param_count = plugin_host_instance_get_output_parameter_count(host_handle);
    for (int i = 0; i < out_param_count; i++) {
        PluginHostParamInfo info{};
        if (plugin_host_instance_get_output_parameter_info(host_handle, i, &info) != 0) {
            output_parameters.append(build_parameter(info));
            plugin_host_instance_free_parameter_info(host_handle, &info);
        }
    }

    input_channels.resize(static_cast<size_t>(plugin_host_instance_get_input_channel_count(host_handle)));
    output_channels.resize(static_cast<size_t>(plugin_host_instance_get_output_channel_count(host_handle)));

    PluginHostStringList host_presets{};
    if (plugin_host_instance_get_presets(host_handle, &host_presets) != 0) {
        for (size_t i = 0; i < host_presets.count; ++i) {
            if (host_presets.items[i] != nullptr) {
                presets.push_back(String::utf8(host_presets.items[i]));
            }
        }
        plugin_host_instance_free_string_list(host_handle, &host_presets);
    }

    unlock();
}

void PluginHostInstance::start() {
    if (host_handle != nullptr) {
        if (plugin_host_instance_activate(host_handle) == 0) {
            UtilityFunctions::push_warning("PluginHostInstance: Failed to activate plugin: " + uri);
            return;
        }

        initialized = true;
        finished = false;
        start_thread();

        emit_signal("plugin_ready", instance_name);
    }
}

void PluginHostInstance::stop() {
    bool prev_initialized = initialized;
    initialized = false;
    stop_thread();

    if (host_handle != nullptr) {
        plugin_host_instance_deactivate(host_handle);
        if (prev_initialized) {
            cleanup_channels();
        }
    }
}

void PluginHostInstance::finish() {
    stop();
    finished = true;
}

void PluginHostInstance::reset() {
    bool prev_initialized = initialized;
    initialized = false;
    stop_thread();

    if (host_handle != nullptr) {
        plugin_host_instance_deactivate(host_handle);
        if (prev_initialized) {
            cleanup_channels();
        }
        destroy_host_handle();
    }
}

void PluginHostInstance::cleanup_channels() {
    lock();
    input_channels.clear();
    output_channels.clear();
    unlock();
}

int PluginHostInstance::process_sample(AudioFrame *p_buffer, float p_rate, int p_frames) {
    if (finished) {
        return 0;
    }

    lock();

    if (temp_buffer.size() < p_frames) {
        temp_buffer.resize(p_frames);
    }

    if (Time::get_singleton() != nullptr) {
        last_mix_time = Time::get_singleton()->get_ticks_usec();
    }

    if (!initialized || output_channels.empty()) {
        for (int frame = 0; frame < p_frames; frame++) {
            p_buffer[frame].left = 0.0f;
            p_buffer[frame].right = 0.0f;
        }
    } else if (output_channels.size() > 1) {
        if (output_channels[0].buffer.read_channel(temp_buffer.ptrw(), p_frames) > 0) {
            for (int frame = 0; frame < p_frames; frame++) {
                p_buffer[frame].left = temp_buffer[frame];
            }
        } else {
            for (int frame = 0; frame < p_frames; frame++) {
                p_buffer[frame].left = 0.0f;
            }
        }

        if (output_channels[1].buffer.read_channel(temp_buffer.ptrw(), p_frames) > 0) {
            for (int frame = 0; frame < p_frames; frame++) {
                p_buffer[frame].right = temp_buffer[frame];
            }
        } else {
            for (int frame = 0; frame < p_frames; frame++) {
                p_buffer[frame].right = 0.0f;
            }
        }
    } else {
        if (output_channels[0].buffer.read_channel(temp_buffer.ptrw(), p_frames) > 0) {
            for (int frame = 0; frame < p_frames; frame++) {
                p_buffer[frame].left = temp_buffer[frame];
                p_buffer[frame].right = temp_buffer[frame];
            }
        } else {
            for (int frame = 0; frame < p_frames; frame++) {
                p_buffer[frame].left = 0.0f;
                p_buffer[frame].right = 0.0f;
            }
        }
    }

    for (size_t channel = 0; channel < output_channels.size(); channel++) {
        output_channels[channel].buffer.update_read_index(p_frames);
    }

    unlock();

    semaphore->post();

    return p_frames;
}

void PluginHostInstance::set_channel_sample(const AudioFrame *p_buffer, float p_rate, int p_frames, int p_left,
                                            int p_right) {
    bool has_left_channel = p_left >= 0 && static_cast<size_t>(p_left) < input_channels.size();
    bool has_right_channel = p_right >= 0 && static_cast<size_t>(p_right) < input_channels.size();

    if ((!has_left_channel && !has_right_channel) || !active) {
        return;
    }

    lock();

    if (temp_buffer.size() < p_frames) {
        temp_buffer.resize(p_frames);
    }

    if (has_left_channel) {
        for (int frame = 0; frame < p_frames; frame++) {
            temp_buffer.ptrw()[frame] = p_buffer[frame].left;
        }
        input_channels[static_cast<size_t>(p_left)].write_channel(temp_buffer.ptr(), p_frames);
    }

    if (has_right_channel) {
        for (int frame = 0; frame < p_frames; frame++) {
            temp_buffer.ptrw()[frame] = p_buffer[frame].right;
        }
        input_channels[static_cast<size_t>(p_right)].write_channel(temp_buffer.ptr(), p_frames);
    }

    unlock();
}

int PluginHostInstance::get_channel_sample(AudioFrame *p_buffer, float p_rate, int p_frames, int p_left, int p_right) {
    bool has_left_channel = p_left >= 0 && static_cast<size_t>(p_left) < output_channels.size();
    bool has_right_channel = p_right >= 0 && static_cast<size_t>(p_right) < output_channels.size();

    if (finished) {
        return 0;
    }

    lock();

    if (temp_buffer.size() < p_frames) {
        temp_buffer.resize(p_frames);
    }

    if (has_left_channel && active &&
        output_channels[static_cast<size_t>(p_left)].buffer.read_channel(temp_buffer.ptrw(), p_frames) > 0) {
        for (int frame = 0; frame < p_frames; frame++) {
            p_buffer[frame].left = temp_buffer[frame];
        }
    } else {
        for (int frame = 0; frame < p_frames; frame++) {
            p_buffer[frame].left = 0.0f;
        }
    }

    if (has_right_channel && active &&
        output_channels[static_cast<size_t>(p_right)].buffer.read_channel(temp_buffer.ptrw(), p_frames) > 0) {
        for (int frame = 0; frame < p_frames; frame++) {
            p_buffer[frame].right = temp_buffer[frame];
        }
    } else {
        for (int frame = 0; frame < p_frames; frame++) {
            p_buffer[frame].right = 0.0f;
        }
    }

    unlock();

    return p_frames;
}

void PluginHostInstance::program_select(int p_midi_bus, int p_chan, int p_preset_num) {
    if (!initialized || host_handle == nullptr) {
        return;
    }

    PluginHostMidiEvent event{};
    event.frame = 0;
    event.size = 2;
    event.data[0] = static_cast<uint8_t>((MIDIMessage::MIDI_MESSAGE_PROGRAM_CHANGE << 4) | (p_chan & 0x0F));
    event.data[1] = static_cast<uint8_t>(p_preset_num & 0x7F);
    event.data[2] = 0;

    plugin_host_instance_write_midi_in(host_handle, p_midi_bus, &event);
}

void PluginHostInstance::note_on(int p_midi_bus, int p_chan, int p_key, int p_vel) {
    if (!initialized || host_handle == nullptr) {
        return;
    }

    PluginHostMidiEvent event{};
    event.frame = 0;
    event.size = 3;
    if (p_vel > 0) {
        event.data[0] = static_cast<uint8_t>((MIDIMessage::MIDI_MESSAGE_NOTE_ON << 4) | (p_chan & 0x0F));
    } else {
        event.data[0] = static_cast<uint8_t>((MIDIMessage::MIDI_MESSAGE_NOTE_OFF << 4) | (p_chan & 0x0F));
    }
    event.data[1] = static_cast<uint8_t>(p_key & 0x7F);
    event.data[2] = static_cast<uint8_t>(p_vel & 0x7F);

    plugin_host_instance_write_midi_in(host_handle, p_midi_bus, &event);
}

void PluginHostInstance::note_off(int p_midi_bus, int p_chan, int p_key) {
    if (!initialized || host_handle == nullptr) {
        return;
    }

    PluginHostMidiEvent event{};
    event.frame = 0;
    event.size = 3;
    event.data[0] = static_cast<uint8_t>((MIDIMessage::MIDI_MESSAGE_NOTE_OFF << 4) | (p_chan & 0x0F));
    event.data[1] = static_cast<uint8_t>(p_key & 0x7F);
    event.data[2] = 0;

    plugin_host_instance_write_midi_in(host_handle, p_midi_bus, &event);
}

void PluginHostInstance::control_change(int p_midi_bus, int p_chan, int p_control, int p_value) {
    if (!initialized || host_handle == nullptr) {
        return;
    }

    PluginHostMidiEvent event{};
    event.frame = 0;
    event.size = 3;
    event.data[0] = static_cast<uint8_t>((MIDIMessage::MIDI_MESSAGE_CONTROL_CHANGE << 4) | (p_chan & 0x0F));
    event.data[1] = static_cast<uint8_t>(p_control & 0x7F);
    event.data[2] = static_cast<uint8_t>(p_value & 0x7F);

    plugin_host_instance_write_midi_in(host_handle, p_midi_bus, &event);
}

void PluginHostInstance::pitch_bend(int p_midi_bus, int p_chan, int p_val) {
    if (!initialized || host_handle == nullptr) {
        return;
    }

    int clamped = CLAMP(p_val, 0, 16383);
    PluginHostMidiEvent event{};
    event.frame = 0;
    event.size = 3;
    event.data[0] = static_cast<uint8_t>((MIDIMessage::MIDI_MESSAGE_PITCH_BEND << 4) | (p_chan & 0x0F));
    event.data[1] = static_cast<uint8_t>(clamped & 0x7F);
    event.data[2] = static_cast<uint8_t>((clamped >> 7) & 0x7F);

    plugin_host_instance_write_midi_in(host_handle, p_midi_bus, &event);
}

void PluginHostInstance::set_input_parameter(int p_index, float p_value) {
    if (!initialized || host_handle == nullptr) {
        return;
    }
    plugin_host_instance_set_input_parameter_value(host_handle, p_index, p_value);
}

float PluginHostInstance::get_input_parameter(int p_index) const {
    if (!initialized || host_handle == nullptr) {
        return 0.0f;
    }
    return plugin_host_instance_get_input_parameter_value(host_handle, p_index);
}

void PluginHostInstance::set_output_parameter(int p_index, float p_value) {
    if (!initialized || host_handle == nullptr) {
        return;
    }
    plugin_host_instance_set_output_parameter_value(host_handle, p_index, p_value);
}

float PluginHostInstance::get_output_parameter(int p_index) const {
    if (!initialized || host_handle == nullptr) {
        return 0.0f;
    }
    return plugin_host_instance_get_output_parameter_value(host_handle, p_index);
}

void PluginHostInstance::thread_func() {
    const int p_frames = PLUGIN_HOST_BUFFER_FRAME_SIZE;

    while (!exit_thread) {
        if (!initialized || host_handle == nullptr) {
            semaphore->wait();
            continue;
        }

        last_mix_frames = p_frames;

        lock();

        float volume = UtilityFunctions::db_to_linear(volume_db);

        PluginHostServer *server = PluginHostServer::get_singleton();
        if (server != nullptr && server->get_solo_mode()) {
            if (!solo) {
                volume = 0.0f;
            }
        } else if (mute) {
            volume = 0.0f;
        }

        Vector<float> channel_peak;
        channel_peak.resize(static_cast<int64_t>(output_channels.size()));
        for (size_t i = 0; i < output_channels.size(); i++) {
            channel_peak.ptrw()[static_cast<int64_t>(i)] = 0.0f;
        }

        const int in_ch_count = plugin_host_instance_get_input_channel_count(host_handle);
        for (int channel = 0; channel < in_ch_count && static_cast<size_t>(channel) < input_channels.size();
             channel++) {
            float *in_buf = plugin_host_instance_get_input_channel_buffer(host_handle, channel);
            if (in_buf == nullptr) {
                continue;
            }
            if (input_channels[static_cast<size_t>(channel)].read_channel(temp_buffer.ptrw(), p_frames) > 0) {
                for (int frame = 0; frame < p_frames; frame++) {
                    in_buf[frame] = temp_buffer[frame];
                }
            } else {
                for (int frame = 0; frame < p_frames; frame++) {
                    in_buf[frame] = 0.0f;
                }
            }
            input_channels[static_cast<size_t>(channel)].update_read_index(p_frames);
        }

        int result = plugin_host_instance_perform(host_handle, p_frames);
        if (result == 0) {
            finished = true;
        }

        const int out_ch_count = plugin_host_instance_get_output_channel_count(host_handle);
        if (bypass) {
            for (int channel = 0; channel < out_ch_count && static_cast<size_t>(channel) < output_channels.size();
                 channel++) {
                if (static_cast<size_t>(channel) < input_channels.size() &&
                    input_channels[static_cast<size_t>(channel)].read_channel(temp_buffer.ptrw(), p_frames) > 0) {
                    // temp_buffer already populated
                } else {
                    for (int frame = 0; frame < p_frames; frame++) {
                        temp_buffer.ptrw()[frame] = 0.0f;
                    }
                }
                output_channels[static_cast<size_t>(channel)].buffer.write_channel(temp_buffer.ptr(), p_frames);
            }
        } else {
            for (int channel = 0; channel < out_ch_count && static_cast<size_t>(channel) < output_channels.size();
                 channel++) {
                const float *out_buf = plugin_host_instance_get_output_channel_buffer(host_handle, channel);
                for (int frame = 0; frame < p_frames; frame++) {
                    float value = (out_buf != nullptr ? out_buf[frame] : 0.0f) * volume;
                    float p = Math::abs(value);
                    if (p > channel_peak[channel]) {
                        channel_peak.ptrw()[channel] = p;
                    }
                    temp_buffer.ptrw()[frame] = value;
                }
                output_channels[static_cast<size_t>(channel)].buffer.write_channel(temp_buffer.ptr(), p_frames);
            }
        }

        for (size_t channel = 0; channel < output_channels.size(); channel++) {
            output_channels[channel].peak_volume = UtilityFunctions::linear_to_db(
                channel_peak[static_cast<int64_t>(channel)] + PLUGIN_HOST_AUDIO_PEAK_OFFSET);
            output_channels[channel].active = channel_peak[static_cast<int64_t>(channel)] > 0.0f;
        }

        unlock();

        semaphore->wait();
    }
}

Error PluginHostInstance::start_thread() {
    if (thread.is_null()) {
        thread.instantiate();
        exit_thread = false;
        thread->start(callable_mp(this, &PluginHostInstance::thread_func), Thread::PRIORITY_HIGH);
    }
    return OK;
}

void PluginHostInstance::stop_thread() {
    if (thread.is_valid()) {
        exit_thread = true;
        semaphore->post();
        thread->wait_to_finish();
        thread.unref();
    }
}

void PluginHostInstance::lock() {
    if (thread.is_null() || mutex.is_null()) {
        return;
    }
    mutex->lock();
}

void PluginHostInstance::unlock() {
    if (thread.is_null() || mutex.is_null()) {
        return;
    }
    mutex->unlock();
}

void PluginHostInstance::initialize() {
    if (uri.length() > 0) {
        configure();
        start();
    }
}

void PluginHostInstance::set_instance_name(const String &p_name) {
    instance_name = p_name;
}

const String &PluginHostInstance::get_instance_name() const {
    return instance_name;
}

void PluginHostInstance::set_uri(const String &p_uri) {
    reset();
    uri = p_uri;
    configure();
    start();
}

String PluginHostInstance::get_uri() const {
    return uri;
}

String PluginHostInstance::get_format() const {
    PluginHostServer *server = PluginHostServer::get_singleton();
    if (server == nullptr || uri.is_empty()) {
        return String();
    }
    return server->get_plugin_format(uri);
}

int PluginHostInstance::get_input_channel_count() const {
    if (host_handle != nullptr) {
        return plugin_host_instance_get_input_channel_count(host_handle);
    }
    return 0;
}

int PluginHostInstance::get_output_channel_count() const {
    if (host_handle != nullptr) {
        return plugin_host_instance_get_output_channel_count(host_handle);
    }
    return 0;
}

int PluginHostInstance::get_input_midi_count() const {
    if (host_handle != nullptr) {
        return plugin_host_instance_get_input_midi_count(host_handle);
    }
    return 0;
}

int PluginHostInstance::get_output_midi_count() const {
    if (host_handle != nullptr) {
        return plugin_host_instance_get_output_midi_count(host_handle);
    }
    return 0;
}

TypedArray<PluginHostParameter> PluginHostInstance::get_input_parameters() const {
    return input_parameters;
}

TypedArray<PluginHostParameter> PluginHostInstance::get_output_parameters() const {
    return output_parameters;
}

TypedArray<String> PluginHostInstance::get_presets() const {
    return presets;
}

void PluginHostInstance::load_preset(const String &p_preset) {
    if (host_handle == nullptr) {
        return;
    }
    CharString preset_utf8 = p_preset.utf8();
    plugin_host_instance_load_preset(host_handle, preset_utf8.get_data());
}

double PluginHostInstance::get_time_since_last_mix() const {
    if (Time::get_singleton() == nullptr) {
        return 0.0;
    }
    return (Time::get_singleton()->get_ticks_usec() - last_mix_time) / 1000000.0;
}

double PluginHostInstance::get_time_to_next_mix() const {
    if (AudioServer::get_singleton() == nullptr) {
        return 0.0;
    }
    double total = get_time_since_last_mix();
    double mix_buffer = last_mix_frames / AudioServer::get_singleton()->get_mix_rate();
    return mix_buffer - total;
}

void PluginHostInstance::set_active(bool p_active) {
    active = p_active;
    channels_cleared = false;
    if (finished && p_active) {
        reset();
        finished = false;
        configure();
        start();
    }
}

bool PluginHostInstance::is_active() const {
    return active;
}

void PluginHostInstance::_bind_methods() {
    ClassDB::bind_method(D_METHOD("initialize"), &PluginHostInstance::initialize);
    ClassDB::bind_method(D_METHOD("finish"), &PluginHostInstance::finish);

    ClassDB::bind_method(D_METHOD("program_select", "midi_bus", "chan", "preset_num"),
                         &PluginHostInstance::program_select);
    ClassDB::bind_method(D_METHOD("note_on", "midi_bus", "chan", "key", "vel"), &PluginHostInstance::note_on);
    ClassDB::bind_method(D_METHOD("note_off", "midi_bus", "chan", "key"), &PluginHostInstance::note_off);
    ClassDB::bind_method(D_METHOD("control_change", "midi_bus", "chan", "control", "value"),
                         &PluginHostInstance::control_change);
    ClassDB::bind_method(D_METHOD("pitch_bend", "midi_bus", "chan", "val"), &PluginHostInstance::pitch_bend);

    ClassDB::bind_method(D_METHOD("set_input_parameter", "index", "value"), &PluginHostInstance::set_input_parameter);
    ClassDB::bind_method(D_METHOD("get_input_parameter", "index"), &PluginHostInstance::get_input_parameter);

    ClassDB::bind_method(D_METHOD("set_output_parameter", "index", "value"), &PluginHostInstance::set_output_parameter);
    ClassDB::bind_method(D_METHOD("get_output_parameter", "index"), &PluginHostInstance::get_output_parameter);

    ClassDB::bind_method(D_METHOD("set_instance_name", "name"), &PluginHostInstance::set_instance_name);
    ClassDB::bind_method(D_METHOD("get_instance_name"), &PluginHostInstance::get_instance_name);

    ClassDB::bind_method(D_METHOD("set_uri", "uri"), &PluginHostInstance::set_uri);
    ClassDB::bind_method(D_METHOD("get_uri"), &PluginHostInstance::get_uri);
    ClassDB::bind_method(D_METHOD("get_format"), &PluginHostInstance::get_format);

    ClassDB::bind_method(D_METHOD("get_input_channel_count"), &PluginHostInstance::get_input_channel_count);
    ClassDB::bind_method(D_METHOD("get_output_channel_count"), &PluginHostInstance::get_output_channel_count);
    ClassDB::bind_method(D_METHOD("get_input_midi_count"), &PluginHostInstance::get_input_midi_count);
    ClassDB::bind_method(D_METHOD("get_output_midi_count"), &PluginHostInstance::get_output_midi_count);

    ClassDB::bind_method(D_METHOD("get_input_parameters"), &PluginHostInstance::get_input_parameters);
    ClassDB::bind_method(D_METHOD("get_output_parameters"), &PluginHostInstance::get_output_parameters);

    ClassDB::bind_method(D_METHOD("get_presets"), &PluginHostInstance::get_presets);
    ClassDB::bind_method(D_METHOD("load_preset", "preset"), &PluginHostInstance::load_preset);

    ClassDB::bind_method(D_METHOD("set_active", "active"), &PluginHostInstance::set_active);
    ClassDB::bind_method(D_METHOD("is_active"), &PluginHostInstance::is_active);

    ClassDB::add_property("PluginHostInstance", PropertyInfo(Variant::STRING, "instance_name"), "set_instance_name",
                          "get_instance_name");

    ADD_SIGNAL(MethodInfo("plugin_ready", PropertyInfo(Variant::STRING, "name")));
}

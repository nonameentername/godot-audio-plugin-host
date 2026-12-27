#include "audio_stream_audio_plugin_host.h"
#include "audio_plugin_host_server.h"
#include "audio_stream_player_audio_plugin_host.h"

#include <godot_cpp/classes/engine.hpp>

namespace godot {

AudioStreamAudioPluginHost::AudioStreamAudioPluginHost() {
    if (AudioPluginHostServer::get_singleton() != nullptr) {
        AudioPluginHostServer::get_singleton()->connect("layout_changed", Callable(this, "on_layout_changed"));
        AudioPluginHostServer::get_singleton()->connect("plugin_ready", Callable(this, "on_plugin_ready"));
    }
}

AudioStreamAudioPluginHost::~AudioStreamAudioPluginHost() {
}

Ref<AudioStreamPlayback> AudioStreamAudioPluginHost::_instantiate_playback() const {
    Ref<AudioStreamPlaybackAudioPluginHost> playback;
    playback.instantiate();
    playback->base = Ref<AudioStreamAudioPluginHost>(this);
    return playback;
}

void AudioStreamAudioPluginHost::set_active(bool p_active) {
    active = p_active;

    AudioPluginHostInstance *instance = get_instance();
    if (instance != nullptr) {
        instance->set_active(active);
    }
}

bool AudioStreamAudioPluginHost::is_active() {
    AudioPluginHostInstance *instance = get_instance();
    if (instance != nullptr) {
        return instance->is_active();
    }
    return false;
}

void AudioStreamAudioPluginHost::set_instance_name(const String &p_name) {
    instance_name = p_name;
}

const String &AudioStreamAudioPluginHost::get_instance_name() const {
    static const String default_name = "Main";
    if (instance_name.is_empty()) {
        return default_name;
    }

    AudioPluginHostServer *server = AudioPluginHostServer::get_singleton();
    if (server != nullptr) {
        for (int i = 0; i < server->get_instance_count(); i++) {
            if (server->get_instance_name(i) == instance_name) {
                return instance_name;
            }
        }
    }

    return default_name;
}

String AudioStreamAudioPluginHost::get_stream_name() const {
    return "AudioPluginHost";
}

float AudioStreamAudioPluginHost::get_length() const {
    return 0.0f;
}

bool AudioStreamAudioPluginHost::_set(const StringName &p_name, const Variant &p_value) {
    if (String(p_name) == "instance_name") {
        set_instance_name(p_value);
        return true;
    }
    return false;
}

bool AudioStreamAudioPluginHost::_get(const StringName &p_name, Variant &r_ret) const {
    if (String(p_name) == "instance_name") {
        r_ret = get_instance_name();
        return true;
    }
    return false;
}

void AudioStreamAudioPluginHost::on_layout_changed() {
    notify_property_list_changed();
}

void AudioStreamAudioPluginHost::on_plugin_ready(const String &p_instance_name) {
    if (get_instance_name() == p_instance_name) {
        AudioPluginHostInstance *instance = get_instance();
        if (instance != nullptr) {
            instance->set_active(active);
        }
    }
}

AudioPluginHostInstance *AudioStreamAudioPluginHost::get_instance() {
    AudioPluginHostServer *server = AudioPluginHostServer::get_singleton();
    if (server != nullptr) {
        return server->get_instance(get_instance_name());
    }
    return nullptr;
}

int AudioStreamAudioPluginHost::process_sample(AudioFrame *p_buffer, float p_rate, int p_frames) {
    AudioPluginHostInstance *instance = get_instance();
    if (instance != nullptr) {
        return instance->process_sample(p_buffer, p_rate, p_frames);
    }

    for (int frame = 0; frame < p_frames; frame++) {
        p_buffer[frame].left = 0.0f;
        p_buffer[frame].right = 0.0f;
    }

    return p_frames;
}

void AudioStreamAudioPluginHost::_get_property_list(List<PropertyInfo> *p_list) const {
    String options;
    if (AudioPluginHostServer::get_singleton() != nullptr) {
        options = AudioPluginHostServer::get_singleton()->get_name_options();
    }
    p_list->push_back(PropertyInfo(Variant::STRING_NAME, "instance_name", PROPERTY_HINT_ENUM, options));
}

void AudioStreamAudioPluginHost::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_stream_name"), &AudioStreamAudioPluginHost::get_stream_name);
    ClassDB::bind_method(D_METHOD("set_instance_name", "name"), &AudioStreamAudioPluginHost::set_instance_name);
    ClassDB::bind_method(D_METHOD("get_instance_name"), &AudioStreamAudioPluginHost::get_instance_name);
    ClassDB::bind_method(D_METHOD("on_layout_changed"), &AudioStreamAudioPluginHost::on_layout_changed);
    ClassDB::bind_method(D_METHOD("on_plugin_ready", "instance_name"), &AudioStreamAudioPluginHost::on_plugin_ready);
}

} // namespace godot

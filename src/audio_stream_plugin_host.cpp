#include "audio_stream_plugin_host.h"
#include "audio_stream_player_plugin_host.h"
#include "plugin_host_server.h"

#include <godot_cpp/classes/engine.hpp>

namespace godot {

AudioStreamPluginHost::AudioStreamPluginHost() {
    if (PluginHostServer::get_singleton() != nullptr) {
        PluginHostServer::get_singleton()->connect("layout_changed", Callable(this, "on_layout_changed"));
        PluginHostServer::get_singleton()->connect("plugin_ready", Callable(this, "on_plugin_ready"));
    }
}

AudioStreamPluginHost::~AudioStreamPluginHost() {
}

Ref<AudioStreamPlayback> AudioStreamPluginHost::_instantiate_playback() const {
    Ref<AudioStreamPlaybackPluginHost> playback;
    playback.instantiate();
    playback->base = Ref<AudioStreamPluginHost>(this);
    return playback;
}

void AudioStreamPluginHost::set_active(bool p_active) {
    active = p_active;

    PluginHostInstance *instance = get_instance();
    if (instance != nullptr) {
        instance->set_active(active);
    }
}

bool AudioStreamPluginHost::is_active() {
    PluginHostInstance *instance = get_instance();
    if (instance != nullptr) {
        return instance->is_active();
    }
    return false;
}

void AudioStreamPluginHost::set_instance_name(const String &p_name) {
    instance_name = p_name;
}

const String &AudioStreamPluginHost::get_instance_name() const {
    static const String default_name = "Main";
    if (instance_name.is_empty()) {
        return default_name;
    }

    PluginHostServer *server = PluginHostServer::get_singleton();
    if (server != nullptr) {
        for (int i = 0; i < server->get_instance_count(); i++) {
            if (server->get_instance_name(i) == instance_name) {
                return instance_name;
            }
        }
    }

    return default_name;
}

String AudioStreamPluginHost::get_stream_name() const {
    return "PluginHost";
}

float AudioStreamPluginHost::get_length() const {
    return 0.0f;
}

bool AudioStreamPluginHost::_set(const StringName &p_name, const Variant &p_value) {
    if (String(p_name) == "instance_name") {
        set_instance_name(p_value);
        return true;
    }
    return false;
}

bool AudioStreamPluginHost::_get(const StringName &p_name, Variant &r_ret) const {
    if (String(p_name) == "instance_name") {
        r_ret = get_instance_name();
        return true;
    }
    return false;
}

void AudioStreamPluginHost::on_layout_changed() {
    notify_property_list_changed();
}

void AudioStreamPluginHost::on_plugin_ready(const String &p_instance_name) {
    if (get_instance_name() == p_instance_name) {
        PluginHostInstance *instance = get_instance();
        if (instance != nullptr) {
            instance->set_active(active);
        }
    }
}

PluginHostInstance *AudioStreamPluginHost::get_instance() {
    PluginHostServer *server = PluginHostServer::get_singleton();
    if (server != nullptr) {
        return server->get_instance(get_instance_name());
    }
    return nullptr;
}

int AudioStreamPluginHost::process_sample(AudioFrame *p_buffer, float p_rate, int p_frames) {
    PluginHostInstance *instance = get_instance();
    if (instance != nullptr) {
        return instance->process_sample(p_buffer, p_rate, p_frames);
    }

    for (int frame = 0; frame < p_frames; frame++) {
        p_buffer[frame].left = 0.0f;
        p_buffer[frame].right = 0.0f;
    }

    return p_frames;
}

void AudioStreamPluginHost::_get_property_list(List<PropertyInfo> *p_list) const {
    String options;
    if (PluginHostServer::get_singleton() != nullptr) {
        options = PluginHostServer::get_singleton()->get_name_options();
    }
    p_list->push_back(PropertyInfo(Variant::STRING_NAME, "instance_name", PROPERTY_HINT_ENUM, options));
}

void AudioStreamPluginHost::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_stream_name"), &AudioStreamPluginHost::get_stream_name);
    ClassDB::bind_method(D_METHOD("set_instance_name", "name"), &AudioStreamPluginHost::set_instance_name);
    ClassDB::bind_method(D_METHOD("get_instance_name"), &AudioStreamPluginHost::get_instance_name);
    ClassDB::bind_method(D_METHOD("on_layout_changed"), &AudioStreamPluginHost::on_layout_changed);
    ClassDB::bind_method(D_METHOD("on_plugin_ready", "instance_name"), &AudioStreamPluginHost::on_plugin_ready);
}

} // namespace godot

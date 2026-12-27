#include "audio_stream_plugin_host_channel.h"
#include "audio_stream_player_plugin_host_channel.h"
#include "plugin_host_instance.h"
#include "plugin_host_server.h"

using namespace godot;

AudioStreamPluginHostChannel::AudioStreamPluginHostChannel() {
    if (PluginHostServer::get_singleton() != nullptr) {
        PluginHostServer::get_singleton()->connect("layout_changed", Callable(this, "layout_changed"));
    }
}

AudioStreamPluginHostChannel::~AudioStreamPluginHostChannel() {
}

void AudioStreamPluginHostChannel::set_instance_name(const String &p_name) {
    instance_name = p_name;
}

const String &AudioStreamPluginHostChannel::get_instance_name() const {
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

String AudioStreamPluginHostChannel::get_stream_name() const {
    return "PluginHostChannel";
}

float AudioStreamPluginHostChannel::get_length() const {
    return 0.0f;
}

Ref<AudioStreamPlayback> AudioStreamPluginHostChannel::_instantiate_playback() const {
    Ref<AudioStreamPlaybackPluginHostChannel> playback;
    playback.instantiate();
    playback->base = Ref<AudioStreamPluginHostChannel>(this);
    return playback;
}

int AudioStreamPluginHostChannel::process_sample(AudioFrame *p_buffer, float p_rate, int p_frames) {
    PluginHostServer *server = PluginHostServer::get_singleton();
    if (server != nullptr) {
        PluginHostInstance *instance = server->get_instance(get_instance_name());
        if (instance != nullptr && instance->is_active()) {
            return instance->get_channel_sample(p_buffer, p_rate, p_frames, channel_left, channel_right);
        }
    }

    for (int frame = 0; frame < p_frames; frame++) {
        p_buffer[frame].left = 0.0f;
        p_buffer[frame].right = 0.0f;
    }

    return p_frames;
}

void AudioStreamPluginHostChannel::set_channel_left(int p_channel_left) {
    channel_left = p_channel_left;
}

int AudioStreamPluginHostChannel::get_channel_left() const {
    return channel_left;
}

void AudioStreamPluginHostChannel::set_channel_right(int p_channel_right) {
    channel_right = p_channel_right;
}

int AudioStreamPluginHostChannel::get_channel_right() const {
    return channel_right;
}

bool AudioStreamPluginHostChannel::_set(const StringName &p_name, const Variant &p_value) {
    if (String(p_name) == "instance_name") {
        set_instance_name(p_value);
        return true;
    }
    return false;
}

bool AudioStreamPluginHostChannel::_get(const StringName &p_name, Variant &r_ret) const {
    if (String(p_name) == "instance_name") {
        r_ret = get_instance_name();
        return true;
    }
    return false;
}

void AudioStreamPluginHostChannel::layout_changed() {
    notify_property_list_changed();
}

void AudioStreamPluginHostChannel::_get_property_list(List<PropertyInfo> *p_list) const {
    String options;
    if (PluginHostServer::get_singleton() != nullptr) {
        options = PluginHostServer::get_singleton()->get_name_options();
    }
    p_list->push_back(PropertyInfo(Variant::STRING_NAME, "instance_name", PROPERTY_HINT_ENUM, options));
}

void AudioStreamPluginHostChannel::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_stream_name"), &AudioStreamPluginHostChannel::get_stream_name);
    ClassDB::bind_method(D_METHOD("set_instance_name", "name"), &AudioStreamPluginHostChannel::set_instance_name);
    ClassDB::bind_method(D_METHOD("get_instance_name"), &AudioStreamPluginHostChannel::get_instance_name);

    ClassDB::bind_method(D_METHOD("set_channel_left", "channel"), &AudioStreamPluginHostChannel::set_channel_left);
    ClassDB::bind_method(D_METHOD("get_channel_left"), &AudioStreamPluginHostChannel::get_channel_left);
    ClassDB::add_property("AudioStreamPluginHostChannel", PropertyInfo(Variant::INT, "channel_left"),
                          "set_channel_left", "get_channel_left");

    ClassDB::bind_method(D_METHOD("set_channel_right", "channel"), &AudioStreamPluginHostChannel::set_channel_right);
    ClassDB::bind_method(D_METHOD("get_channel_right"), &AudioStreamPluginHostChannel::get_channel_right);
    ClassDB::add_property("AudioStreamPluginHostChannel", PropertyInfo(Variant::INT, "channel_right"),
                          "set_channel_right", "get_channel_right");

    ClassDB::bind_method(D_METHOD("layout_changed"), &AudioStreamPluginHostChannel::layout_changed);
}

#include "audio_stream_audio_plugin_host_channel.h"
#include "audio_plugin_host_instance.h"
#include "audio_plugin_host_server.h"
#include "audio_stream_player_audio_plugin_host_channel.h"

using namespace godot;

AudioStreamAudioPluginHostChannel::AudioStreamAudioPluginHostChannel() {
    if (AudioPluginHostServer::get_singleton() != nullptr) {
        AudioPluginHostServer::get_singleton()->connect("layout_changed", Callable(this, "layout_changed"));
    }
}

AudioStreamAudioPluginHostChannel::~AudioStreamAudioPluginHostChannel() {
}

void AudioStreamAudioPluginHostChannel::set_instance_name(const String &p_name) {
    instance_name = p_name;
}

const String &AudioStreamAudioPluginHostChannel::get_instance_name() const {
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

String AudioStreamAudioPluginHostChannel::get_stream_name() const {
    return "AudioPluginHostChannel";
}

float AudioStreamAudioPluginHostChannel::get_length() const {
    return 0.0f;
}

Ref<AudioStreamPlayback> AudioStreamAudioPluginHostChannel::_instantiate_playback() const {
    Ref<AudioStreamPlaybackAudioPluginHostChannel> playback;
    playback.instantiate();
    playback->base = Ref<AudioStreamAudioPluginHostChannel>(this);
    return playback;
}

int AudioStreamAudioPluginHostChannel::process_sample(AudioFrame *p_buffer, float p_rate, int p_frames) {
    AudioPluginHostServer *server = AudioPluginHostServer::get_singleton();
    if (server != nullptr) {
        AudioPluginHostInstance *instance = server->get_instance(get_instance_name());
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

void AudioStreamAudioPluginHostChannel::set_channel_left(int p_channel_left) {
    channel_left = p_channel_left;
}

int AudioStreamAudioPluginHostChannel::get_channel_left() const {
    return channel_left;
}

void AudioStreamAudioPluginHostChannel::set_channel_right(int p_channel_right) {
    channel_right = p_channel_right;
}

int AudioStreamAudioPluginHostChannel::get_channel_right() const {
    return channel_right;
}

bool AudioStreamAudioPluginHostChannel::_set(const StringName &p_name, const Variant &p_value) {
    if (String(p_name) == "instance_name") {
        set_instance_name(p_value);
        return true;
    }
    return false;
}

bool AudioStreamAudioPluginHostChannel::_get(const StringName &p_name, Variant &r_ret) const {
    if (String(p_name) == "instance_name") {
        r_ret = get_instance_name();
        return true;
    }
    return false;
}

void AudioStreamAudioPluginHostChannel::layout_changed() {
    notify_property_list_changed();
}

void AudioStreamAudioPluginHostChannel::_get_property_list(List<PropertyInfo> *p_list) const {
    String options;
    if (AudioPluginHostServer::get_singleton() != nullptr) {
        options = AudioPluginHostServer::get_singleton()->get_name_options();
    }
    p_list->push_back(PropertyInfo(Variant::STRING_NAME, "instance_name", PROPERTY_HINT_ENUM, options));
}

void AudioStreamAudioPluginHostChannel::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_stream_name"), &AudioStreamAudioPluginHostChannel::get_stream_name);
    ClassDB::bind_method(D_METHOD("set_instance_name", "name"), &AudioStreamAudioPluginHostChannel::set_instance_name);
    ClassDB::bind_method(D_METHOD("get_instance_name"), &AudioStreamAudioPluginHostChannel::get_instance_name);

    ClassDB::bind_method(D_METHOD("set_channel_left", "channel"), &AudioStreamAudioPluginHostChannel::set_channel_left);
    ClassDB::bind_method(D_METHOD("get_channel_left"), &AudioStreamAudioPluginHostChannel::get_channel_left);
    ClassDB::add_property("AudioStreamAudioPluginHostChannel", PropertyInfo(Variant::INT, "channel_left"),
                          "set_channel_left", "get_channel_left");

    ClassDB::bind_method(D_METHOD("set_channel_right", "channel"),
                         &AudioStreamAudioPluginHostChannel::set_channel_right);
    ClassDB::bind_method(D_METHOD("get_channel_right"), &AudioStreamAudioPluginHostChannel::get_channel_right);
    ClassDB::add_property("AudioStreamAudioPluginHostChannel", PropertyInfo(Variant::INT, "channel_right"),
                          "set_channel_right", "get_channel_right");

    ClassDB::bind_method(D_METHOD("layout_changed"), &AudioStreamAudioPluginHostChannel::layout_changed);
}

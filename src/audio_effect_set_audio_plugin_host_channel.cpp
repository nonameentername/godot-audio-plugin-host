#include "audio_effect_set_audio_plugin_host_channel.h"
#include "audio_plugin_host_server.h"

using namespace godot;

AudioEffectSetAudioPluginHostChannel::AudioEffectSetAudioPluginHostChannel() {
    if (AudioPluginHostServer::get_singleton() != nullptr) {
        AudioPluginHostServer::get_singleton()->connect("layout_changed", Callable(this, "layout_changed"));
    }
}

AudioEffectSetAudioPluginHostChannel::~AudioEffectSetAudioPluginHostChannel() {
}

void AudioEffectSetAudioPluginHostChannel::set_instance_name(const String &p_name) {
    instance_name = p_name;
}

const String &AudioEffectSetAudioPluginHostChannel::get_instance_name() const {
    AudioPluginHostServer *server = AudioPluginHostServer::get_singleton();
    if (server != nullptr) {
        for (int i = 0; i < server->get_instance_count(); i++) {
            if (server->get_instance_name(i) == instance_name) {
                return instance_name;
            }
        }
    }

    static const String default_name = "Main";
    return default_name;
}

void AudioEffectSetAudioPluginHostChannel::set_channel_left(int p_channel_left) {
    channel_left = p_channel_left;
}

int AudioEffectSetAudioPluginHostChannel::get_channel_left() const {
    return channel_left;
}

void AudioEffectSetAudioPluginHostChannel::set_channel_right(int p_channel_right) {
    channel_right = p_channel_right;
}

int AudioEffectSetAudioPluginHostChannel::get_channel_right() const {
    return channel_right;
}

void AudioEffectSetAudioPluginHostChannel::set_forward_audio(bool p_forward_audio) {
    forward_audio = p_forward_audio;
}

bool AudioEffectSetAudioPluginHostChannel::get_forward_audio() const {
    return forward_audio;
}

bool AudioEffectSetAudioPluginHostChannel::_set(const StringName &p_name, const Variant &p_value) {
    if (String(p_name) == "instance_name") {
        set_instance_name(p_value);
        return true;
    }
    return false;
}

bool AudioEffectSetAudioPluginHostChannel::_get(const StringName &p_name, Variant &r_ret) const {
    if (String(p_name) == "instance_name") {
        r_ret = get_instance_name();
        return true;
    }
    return false;
}

void AudioEffectSetAudioPluginHostChannel::layout_changed() {
    notify_property_list_changed();
}

void AudioEffectSetAudioPluginHostChannel::_get_property_list(List<PropertyInfo> *p_list) const {
    String options;
    if (AudioPluginHostServer::get_singleton() != nullptr) {
        options = AudioPluginHostServer::get_singleton()->get_name_options();
    }
    p_list->push_back(PropertyInfo(Variant::STRING_NAME, "instance_name", PROPERTY_HINT_ENUM, options));
}

void AudioEffectSetAudioPluginHostChannel::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_instance_name", "name"),
                         &AudioEffectSetAudioPluginHostChannel::set_instance_name);
    ClassDB::bind_method(D_METHOD("get_instance_name"), &AudioEffectSetAudioPluginHostChannel::get_instance_name);

    ClassDB::bind_method(D_METHOD("set_channel_left", "channel"),
                         &AudioEffectSetAudioPluginHostChannel::set_channel_left);
    ClassDB::bind_method(D_METHOD("get_channel_left"), &AudioEffectSetAudioPluginHostChannel::get_channel_left);
    ClassDB::add_property("AudioEffectSetAudioPluginHostChannel", PropertyInfo(Variant::INT, "channel_left"),
                          "set_channel_left", "get_channel_left");

    ClassDB::bind_method(D_METHOD("set_channel_right", "channel"),
                         &AudioEffectSetAudioPluginHostChannel::set_channel_right);
    ClassDB::bind_method(D_METHOD("get_channel_right"), &AudioEffectSetAudioPluginHostChannel::get_channel_right);
    ClassDB::add_property("AudioEffectSetAudioPluginHostChannel", PropertyInfo(Variant::INT, "channel_right"),
                          "set_channel_right", "get_channel_right");

    ClassDB::bind_method(D_METHOD("set_forward_audio", "forward_audio"),
                         &AudioEffectSetAudioPluginHostChannel::set_forward_audio);
    ClassDB::bind_method(D_METHOD("get_forward_audio"), &AudioEffectSetAudioPluginHostChannel::get_forward_audio);
    ClassDB::add_property("AudioEffectSetAudioPluginHostChannel", PropertyInfo(Variant::BOOL, "forward_audio"),
                          "set_forward_audio", "get_forward_audio");

    ClassDB::bind_method(D_METHOD("layout_changed"), &AudioEffectSetAudioPluginHostChannel::layout_changed);
}

Ref<AudioEffectInstance> AudioEffectSetAudioPluginHostChannel::_instantiate() {
    Ref<AudioEffectSetAudioPluginHostChannelInstance> ins;
    ins.instantiate();
    ins->base = Ref<AudioEffectSetAudioPluginHostChannel>(this);
    return ins;
}

void AudioEffectSetAudioPluginHostChannelInstance::_process(const AudioFrame *p_src_frames, AudioFrame *p_dst_frames,
                                                            int32_t p_frame_count) {
    for (int32_t i = 0; i < p_frame_count; i++) {
        if (base->forward_audio) {
            p_dst_frames[i] = p_src_frames[i];
        } else {
            p_dst_frames[i].left = 0.0f;
            p_dst_frames[i].right = 0.0f;
        }
        if (p_src_frames[i].left != 0.0f || p_src_frames[i].right != 0.0f) {
            has_data = true;
        }
    }

    if (!has_data) {
        return;
    }

    AudioPluginHostServer *server = AudioPluginHostServer::get_singleton();
    AudioPluginHostInstance *instance = server != nullptr ? server->get_instance(base->get_instance_name()) : nullptr;
    if (instance != nullptr) {
        instance->set_channel_sample(p_src_frames, 1.0f, p_frame_count, base->channel_left, base->channel_right);
    }
}

bool AudioEffectSetAudioPluginHostChannelInstance::_process_silence() const {
    return true;
}

void AudioEffectSetAudioPluginHostChannelInstance::_bind_methods() {
}

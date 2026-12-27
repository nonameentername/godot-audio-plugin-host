#include "audio_effect_set_plugin_host_channel.h"
#include "plugin_host_server.h"

using namespace godot;

AudioEffectSetPluginHostChannel::AudioEffectSetPluginHostChannel() {
    if (PluginHostServer::get_singleton() != nullptr) {
        PluginHostServer::get_singleton()->connect("layout_changed", Callable(this, "layout_changed"));
    }
}

AudioEffectSetPluginHostChannel::~AudioEffectSetPluginHostChannel() {
}

void AudioEffectSetPluginHostChannel::set_instance_name(const String &p_name) {
    instance_name = p_name;
}

const String &AudioEffectSetPluginHostChannel::get_instance_name() const {
    PluginHostServer *server = PluginHostServer::get_singleton();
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

void AudioEffectSetPluginHostChannel::set_channel_left(int p_channel_left) {
    channel_left = p_channel_left;
}

int AudioEffectSetPluginHostChannel::get_channel_left() const {
    return channel_left;
}

void AudioEffectSetPluginHostChannel::set_channel_right(int p_channel_right) {
    channel_right = p_channel_right;
}

int AudioEffectSetPluginHostChannel::get_channel_right() const {
    return channel_right;
}

void AudioEffectSetPluginHostChannel::set_forward_audio(bool p_forward_audio) {
    forward_audio = p_forward_audio;
}

bool AudioEffectSetPluginHostChannel::get_forward_audio() const {
    return forward_audio;
}

bool AudioEffectSetPluginHostChannel::_set(const StringName &p_name, const Variant &p_value) {
    if (String(p_name) == "instance_name") {
        set_instance_name(p_value);
        return true;
    }
    return false;
}

bool AudioEffectSetPluginHostChannel::_get(const StringName &p_name, Variant &r_ret) const {
    if (String(p_name) == "instance_name") {
        r_ret = get_instance_name();
        return true;
    }
    return false;
}

void AudioEffectSetPluginHostChannel::layout_changed() {
    notify_property_list_changed();
}

void AudioEffectSetPluginHostChannel::_get_property_list(List<PropertyInfo> *p_list) const {
    String options;
    if (PluginHostServer::get_singleton() != nullptr) {
        options = PluginHostServer::get_singleton()->get_name_options();
    }
    p_list->push_back(PropertyInfo(Variant::STRING_NAME, "instance_name", PROPERTY_HINT_ENUM, options));
}

void AudioEffectSetPluginHostChannel::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_instance_name", "name"), &AudioEffectSetPluginHostChannel::set_instance_name);
    ClassDB::bind_method(D_METHOD("get_instance_name"), &AudioEffectSetPluginHostChannel::get_instance_name);

    ClassDB::bind_method(D_METHOD("set_channel_left", "channel"), &AudioEffectSetPluginHostChannel::set_channel_left);
    ClassDB::bind_method(D_METHOD("get_channel_left"), &AudioEffectSetPluginHostChannel::get_channel_left);
    ClassDB::add_property("AudioEffectSetPluginHostChannel", PropertyInfo(Variant::INT, "channel_left"),
                          "set_channel_left", "get_channel_left");

    ClassDB::bind_method(D_METHOD("set_channel_right", "channel"), &AudioEffectSetPluginHostChannel::set_channel_right);
    ClassDB::bind_method(D_METHOD("get_channel_right"), &AudioEffectSetPluginHostChannel::get_channel_right);
    ClassDB::add_property("AudioEffectSetPluginHostChannel", PropertyInfo(Variant::INT, "channel_right"),
                          "set_channel_right", "get_channel_right");

    ClassDB::bind_method(D_METHOD("set_forward_audio", "forward_audio"),
                         &AudioEffectSetPluginHostChannel::set_forward_audio);
    ClassDB::bind_method(D_METHOD("get_forward_audio"), &AudioEffectSetPluginHostChannel::get_forward_audio);
    ClassDB::add_property("AudioEffectSetPluginHostChannel", PropertyInfo(Variant::BOOL, "forward_audio"),
                          "set_forward_audio", "get_forward_audio");

    ClassDB::bind_method(D_METHOD("layout_changed"), &AudioEffectSetPluginHostChannel::layout_changed);
}

Ref<AudioEffectInstance> AudioEffectSetPluginHostChannel::_instantiate() {
    Ref<AudioEffectSetPluginHostChannelInstance> ins;
    ins.instantiate();
    ins->base = Ref<AudioEffectSetPluginHostChannel>(this);
    return ins;
}

void AudioEffectSetPluginHostChannelInstance::_process(const AudioFrame *p_src_frames, AudioFrame *p_dst_frames,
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

    PluginHostServer *server = PluginHostServer::get_singleton();
    PluginHostInstance *instance = server != nullptr ? server->get_instance(base->get_instance_name()) : nullptr;
    if (instance != nullptr) {
        instance->set_channel_sample(p_src_frames, 1.0f, p_frame_count, base->channel_left, base->channel_right);
    }
}

bool AudioEffectSetPluginHostChannelInstance::_process_silence() const {
    return true;
}

void AudioEffectSetPluginHostChannelInstance::_bind_methods() {
}

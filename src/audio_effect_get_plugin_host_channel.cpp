#include "audio_effect_get_plugin_host_channel.h"
#include "plugin_host_server.h"

#include <cmath>

using namespace godot;

AudioEffectGetPluginHostChannel::AudioEffectGetPluginHostChannel() {
    if (PluginHostServer::get_singleton() != nullptr) {
        PluginHostServer::get_singleton()->connect("layout_changed", Callable(this, "layout_changed"));
    }
}

AudioEffectGetPluginHostChannel::~AudioEffectGetPluginHostChannel() {
}

void AudioEffectGetPluginHostChannel::set_instance_name(const String &p_name) {
    instance_name = p_name;
}

const String &AudioEffectGetPluginHostChannel::get_instance_name() const {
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

void AudioEffectGetPluginHostChannel::set_channel_left(int p_channel_left) {
    channel_left = p_channel_left;
}

int AudioEffectGetPluginHostChannel::get_channel_left() const {
    return channel_left;
}

void AudioEffectGetPluginHostChannel::set_channel_right(int p_channel_right) {
    channel_right = p_channel_right;
}

int AudioEffectGetPluginHostChannel::get_channel_right() const {
    return channel_right;
}

void AudioEffectGetPluginHostChannel::set_mix(float p_mix) {
    mix = std::fmax(std::fmin(p_mix, 1.0f), 0.0f);
}

float AudioEffectGetPluginHostChannel::get_mix() const {
    return mix;
}

bool AudioEffectGetPluginHostChannel::_set(const StringName &p_name, const Variant &p_value) {
    if (String(p_name) == "instance_name") {
        set_instance_name(p_value);
        return true;
    }
    return false;
}

bool AudioEffectGetPluginHostChannel::_get(const StringName &p_name, Variant &r_ret) const {
    if (String(p_name) == "instance_name") {
        r_ret = get_instance_name();
        return true;
    }
    return false;
}

void AudioEffectGetPluginHostChannel::layout_changed() {
    notify_property_list_changed();
}

void AudioEffectGetPluginHostChannel::_get_property_list(List<PropertyInfo> *p_list) const {
    String options;
    if (PluginHostServer::get_singleton() != nullptr) {
        options = PluginHostServer::get_singleton()->get_name_options();
    }
    p_list->push_back(PropertyInfo(Variant::STRING_NAME, "instance_name", PROPERTY_HINT_ENUM, options));
}

void AudioEffectGetPluginHostChannel::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_instance_name", "name"), &AudioEffectGetPluginHostChannel::set_instance_name);
    ClassDB::bind_method(D_METHOD("get_instance_name"), &AudioEffectGetPluginHostChannel::get_instance_name);

    ClassDB::bind_method(D_METHOD("set_channel_left", "channel"), &AudioEffectGetPluginHostChannel::set_channel_left);
    ClassDB::bind_method(D_METHOD("get_channel_left"), &AudioEffectGetPluginHostChannel::get_channel_left);
    ClassDB::add_property("AudioEffectGetPluginHostChannel", PropertyInfo(Variant::INT, "channel_left"),
                          "set_channel_left", "get_channel_left");

    ClassDB::bind_method(D_METHOD("set_channel_right", "channel"), &AudioEffectGetPluginHostChannel::set_channel_right);
    ClassDB::bind_method(D_METHOD("get_channel_right"), &AudioEffectGetPluginHostChannel::get_channel_right);
    ClassDB::add_property("AudioEffectGetPluginHostChannel", PropertyInfo(Variant::INT, "channel_right"),
                          "set_channel_right", "get_channel_right");

    ClassDB::bind_method(D_METHOD("set_mix", "mix"), &AudioEffectGetPluginHostChannel::set_mix);
    ClassDB::bind_method(D_METHOD("get_mix"), &AudioEffectGetPluginHostChannel::get_mix);
    ClassDB::add_property("AudioEffectGetPluginHostChannel",
                          PropertyInfo(Variant::FLOAT, "mix", PROPERTY_HINT_RANGE, "0,1,0.001"), "set_mix", "get_mix");

    ClassDB::bind_method(D_METHOD("layout_changed"), &AudioEffectGetPluginHostChannel::layout_changed);
}

Ref<AudioEffectInstance> AudioEffectGetPluginHostChannel::_instantiate() {
    Ref<AudioEffectGetPluginHostChannelInstance> ins;
    ins.instantiate();
    ins->base = Ref<AudioEffectGetPluginHostChannel>(this);
    return ins;
}

void AudioEffectGetPluginHostChannelInstance::_process(const AudioFrame *p_src_frames, AudioFrame *p_dst_frames,
                                                       int32_t p_frame_count) {
    if (temp_buffer.size() != p_frame_count) {
        temp_buffer.resize(p_frame_count);
    }

    PluginHostServer *server = PluginHostServer::get_singleton();
    PluginHostInstance *instance = server != nullptr ? server->get_instance(base->get_instance_name()) : nullptr;
    if (instance != nullptr) {
        instance->get_channel_sample(temp_buffer.ptrw(), 1.0f, p_frame_count, base->channel_left, base->channel_right);
    } else {
        for (int32_t i = 0; i < p_frame_count; i++) {
            temp_buffer.ptrw()[i] = AudioFrame{0.0f, 0.0f};
        }
    }

    for (int32_t i = 0; i < p_frame_count; i++) {
        p_dst_frames[i].left = (1.0f - base->mix) * p_src_frames[i].left + base->mix * temp_buffer[i].left;
        p_dst_frames[i].right = (1.0f - base->mix) * p_src_frames[i].right + base->mix * temp_buffer[i].right;
    }
}

bool AudioEffectGetPluginHostChannelInstance::_process_silence() const {
    return true;
}

void AudioEffectGetPluginHostChannelInstance::_bind_methods() {
}

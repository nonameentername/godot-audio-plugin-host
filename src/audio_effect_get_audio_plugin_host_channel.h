#ifndef GODOT_AUDIO_EFFECT_GET_AUDIO_PLUGIN_HOST_CHANNEL_H
#define GODOT_AUDIO_EFFECT_GET_AUDIO_PLUGIN_HOST_CHANNEL_H

#include <godot_cpp/classes/audio_effect.hpp>
#include <godot_cpp/classes/audio_effect_instance.hpp>
#include <godot_cpp/classes/audio_frame.hpp>
#include <godot_cpp/classes/audio_server.hpp>
#include <godot_cpp/templates/vector.hpp>

namespace godot {

class AudioEffectGetAudioPluginHostChannel;

class AudioEffectGetAudioPluginHostChannelInstance : public AudioEffectInstance {
    GDCLASS(AudioEffectGetAudioPluginHostChannelInstance, AudioEffectInstance);

private:
    Vector<AudioFrame> temp_buffer;
    friend class AudioEffectGetAudioPluginHostChannel;
    Ref<AudioEffectGetAudioPluginHostChannel> base;
    bool has_data = false;

public:
    virtual void _process(const AudioFrame *p_src_buffer, AudioFrame *p_dst_buffer, int32_t p_frame_count) override;
    virtual bool _process_silence() const override;

protected:
    static void _bind_methods();
};

class AudioEffectGetAudioPluginHostChannel : public AudioEffect {
    GDCLASS(AudioEffectGetAudioPluginHostChannel, AudioEffect)
    friend class AudioEffectGetAudioPluginHostChannelInstance;

    String instance_name;
    int channel_left = 0;
    int channel_right = 1;
    float mix = 1.0f;

protected:
    static void _bind_methods();

public:
    AudioEffectGetAudioPluginHostChannel();
    ~AudioEffectGetAudioPluginHostChannel();

    virtual Ref<AudioEffectInstance> _instantiate() override;

    void set_instance_name(const String &p_name);
    const String &get_instance_name() const;

    void set_channel_left(int p_channel_left);
    int get_channel_left() const;

    void set_channel_right(int p_channel_right);
    int get_channel_right() const;

    void set_mix(float p_mix);
    float get_mix() const;

    bool _set(const StringName &p_name, const Variant &p_value);
    bool _get(const StringName &p_name, Variant &r_ret) const;
    void _get_property_list(List<PropertyInfo> *p_list) const;

    void layout_changed();
};

} // namespace godot

#endif /* GODOT_AUDIO_EFFECT_GET_AUDIO_PLUGIN_HOST_CHANNEL_H */

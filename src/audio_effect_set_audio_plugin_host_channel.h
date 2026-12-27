#ifndef GODOT_AUDIO_EFFECT_SET_AUDIO_PLUGIN_HOST_CHANNEL_H
#define GODOT_AUDIO_EFFECT_SET_AUDIO_PLUGIN_HOST_CHANNEL_H

#include <godot_cpp/classes/audio_effect.hpp>
#include <godot_cpp/classes/audio_effect_instance.hpp>
#include <godot_cpp/classes/audio_frame.hpp>
#include <godot_cpp/classes/audio_server.hpp>

namespace godot {

class AudioEffectSetAudioPluginHostChannel;

class AudioEffectSetAudioPluginHostChannelInstance : public AudioEffectInstance {
    GDCLASS(AudioEffectSetAudioPluginHostChannelInstance, AudioEffectInstance);

private:
    friend class AudioEffectSetAudioPluginHostChannel;
    Ref<AudioEffectSetAudioPluginHostChannel> base;
    bool has_data = false;

public:
    virtual void _process(const AudioFrame *p_src_buffer, AudioFrame *p_dst_buffer, int32_t p_frame_count) override;
    virtual bool _process_silence() const override;

protected:
    static void _bind_methods();
};

class AudioEffectSetAudioPluginHostChannel : public AudioEffect {
    GDCLASS(AudioEffectSetAudioPluginHostChannel, AudioEffect)
    friend class AudioEffectSetAudioPluginHostChannelInstance;

    String instance_name;
    int channel_left = 0;
    int channel_right = 1;
    bool forward_audio = true;

protected:
    static void _bind_methods();

public:
    AudioEffectSetAudioPluginHostChannel();
    ~AudioEffectSetAudioPluginHostChannel();

    virtual Ref<AudioEffectInstance> _instantiate() override;

    void set_instance_name(const String &p_name);
    const String &get_instance_name() const;

    void set_channel_left(int p_channel_left);
    int get_channel_left() const;

    void set_channel_right(int p_channel_right);
    int get_channel_right() const;

    void set_forward_audio(bool p_forward_audio);
    bool get_forward_audio() const;

    bool _set(const StringName &p_name, const Variant &p_value);
    bool _get(const StringName &p_name, Variant &r_ret) const;
    void _get_property_list(List<PropertyInfo> *p_list) const;

    void layout_changed();
};

} // namespace godot

#endif /* GODOT_AUDIO_EFFECT_SET_AUDIO_PLUGIN_HOST_CHANNEL_H */

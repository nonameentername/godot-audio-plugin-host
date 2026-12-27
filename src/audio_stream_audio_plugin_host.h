#ifndef GODOT_AUDIO_STREAM_AUDIO_PLUGIN_HOST_H
#define GODOT_AUDIO_STREAM_AUDIO_PLUGIN_HOST_H

#include "audio_plugin_host_instance.h"

#include <godot_cpp/classes/audio_frame.hpp>
#include <godot_cpp/classes/audio_stream.hpp>
#include <godot_cpp/classes/audio_stream_playback.hpp>
#include <godot_cpp/godot.hpp>

namespace godot {

class AudioStreamAudioPluginHost : public AudioStream {
    GDCLASS(AudioStreamAudioPluginHost, AudioStream)

private:
    friend class AudioStreamPlaybackAudioPluginHost;
    String instance_name;
    bool active = false;

    AudioPluginHostInstance *get_instance();
    void on_layout_changed();
    void on_plugin_ready(const String &p_instance_name);

public:
    virtual String get_stream_name() const;
    virtual float get_length() const;

    int process_sample(AudioFrame *p_buffer, float p_rate, int p_frames);

    AudioStreamAudioPluginHost();
    ~AudioStreamAudioPluginHost();

    virtual Ref<AudioStreamPlayback> _instantiate_playback() const override;
    void set_instance_name(const String &p_name);
    const String &get_instance_name() const;

    void set_active(bool p_active);
    bool is_active();

    bool _set(const StringName &p_name, const Variant &p_value);
    bool _get(const StringName &p_name, Variant &r_ret) const;
    void _get_property_list(List<PropertyInfo> *p_list) const;

protected:
    static void _bind_methods();
};

} // namespace godot

#endif /* GODOT_AUDIO_STREAM_AUDIO_PLUGIN_HOST_H */

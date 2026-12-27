#ifndef GODOT_AUDIO_STREAM_PLAYER_AUDIO_PLUGIN_HOST_H
#define GODOT_AUDIO_STREAM_PLAYER_AUDIO_PLUGIN_HOST_H

#include "audio_stream_audio_plugin_host.h"

#include <godot_cpp/classes/audio_frame.hpp>
#include <godot_cpp/classes/audio_stream_playback.hpp>

namespace godot {

class AudioStreamPlaybackAudioPluginHost : public AudioStreamPlayback {
    GDCLASS(AudioStreamPlaybackAudioPluginHost, AudioStreamPlayback)
    friend class AudioStreamAudioPluginHost;

private:
    Ref<AudioStreamAudioPluginHost> base;
    bool active = false;

public:
    static void _bind_methods();

    virtual void _start(double p_from_pos = 0.0) override;
    virtual void _stop() override;
    virtual bool _is_playing() const override;
    virtual int _get_loop_count() const override;
    virtual double _get_playback_position() const override;
    virtual void _seek(double p_time) override;
    virtual int _mix(AudioFrame *p_buffer, float p_rate_scale, int p_frames) override;
    virtual void _tag_used_streams() override;
    virtual float _get_length() const;
    AudioStreamPlaybackAudioPluginHost();
    ~AudioStreamPlaybackAudioPluginHost();
};

} // namespace godot

#endif /* GODOT_AUDIO_STREAM_PLAYER_AUDIO_PLUGIN_HOST_H */

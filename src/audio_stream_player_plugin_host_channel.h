#ifndef GODOT_AUDIO_STREAM_PLAYER_PLUGIN_HOST_CHANNEL_H
#define GODOT_AUDIO_STREAM_PLAYER_PLUGIN_HOST_CHANNEL_H

#include "audio_stream_plugin_host_channel.h"

#include <godot_cpp/classes/audio_frame.hpp>
#include <godot_cpp/classes/audio_stream_playback.hpp>

namespace godot {

class AudioStreamPlaybackPluginHostChannel : public AudioStreamPlayback {
    GDCLASS(AudioStreamPlaybackPluginHostChannel, AudioStreamPlayback)
    friend class AudioStreamPluginHostChannel;

private:
    Ref<AudioStreamPluginHostChannel> base;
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
    virtual float _get_length() const;
    AudioStreamPlaybackPluginHostChannel();
    ~AudioStreamPlaybackPluginHostChannel();
};

} // namespace godot

#endif /* GODOT_AUDIO_STREAM_PLAYER_PLUGIN_HOST_CHANNEL_H */

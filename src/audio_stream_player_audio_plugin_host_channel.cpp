#include "audio_stream_player_audio_plugin_host_channel.h"

using namespace godot;

AudioStreamPlaybackAudioPluginHostChannel::AudioStreamPlaybackAudioPluginHostChannel() : active(false) {
}

AudioStreamPlaybackAudioPluginHostChannel::~AudioStreamPlaybackAudioPluginHostChannel() {
}

void AudioStreamPlaybackAudioPluginHostChannel::_stop() {
    active = false;
}

void AudioStreamPlaybackAudioPluginHostChannel::_start(double p_from_pos) {
    active = true;
}

void AudioStreamPlaybackAudioPluginHostChannel::_seek(double p_time) {
    if (p_time < 0) {
        p_time = 0;
    }
}

int AudioStreamPlaybackAudioPluginHostChannel::_mix(AudioFrame *p_buffer, float p_rate, int p_frames) {
    ERR_FAIL_COND_V(!active, 0);
    if (!active || base.is_null()) {
        return 0;
    }

    return base->process_sample(p_buffer, p_rate, p_frames);
}

int AudioStreamPlaybackAudioPluginHostChannel::_get_loop_count() const {
    return 10;
}

double AudioStreamPlaybackAudioPluginHostChannel::_get_playback_position() const {
    return 0.0;
}

float AudioStreamPlaybackAudioPluginHostChannel::_get_length() const {
    return 0.0f;
}

bool AudioStreamPlaybackAudioPluginHostChannel::_is_playing() const {
    return active;
}

void AudioStreamPlaybackAudioPluginHostChannel::_bind_methods() {
}

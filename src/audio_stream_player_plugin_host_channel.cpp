#include "audio_stream_player_plugin_host_channel.h"

using namespace godot;

AudioStreamPlaybackPluginHostChannel::AudioStreamPlaybackPluginHostChannel() : active(false) {
}

AudioStreamPlaybackPluginHostChannel::~AudioStreamPlaybackPluginHostChannel() {
}

void AudioStreamPlaybackPluginHostChannel::_stop() {
    active = false;
}

void AudioStreamPlaybackPluginHostChannel::_start(double p_from_pos) {
    active = true;
}

void AudioStreamPlaybackPluginHostChannel::_seek(double p_time) {
    if (p_time < 0) {
        p_time = 0;
    }
}

int AudioStreamPlaybackPluginHostChannel::_mix(AudioFrame *p_buffer, float p_rate, int p_frames) {
    ERR_FAIL_COND_V(!active, 0);
    if (!active || base.is_null()) {
        return 0;
    }

    return base->process_sample(p_buffer, p_rate, p_frames);
}

int AudioStreamPlaybackPluginHostChannel::_get_loop_count() const {
    return 10;
}

double AudioStreamPlaybackPluginHostChannel::_get_playback_position() const {
    return 0.0;
}

float AudioStreamPlaybackPluginHostChannel::_get_length() const {
    return 0.0f;
}

bool AudioStreamPlaybackPluginHostChannel::_is_playing() const {
    return active;
}

void AudioStreamPlaybackPluginHostChannel::_bind_methods() {
}

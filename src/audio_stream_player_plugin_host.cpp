#include "audio_stream_player_plugin_host.h"

using namespace godot;

AudioStreamPlaybackPluginHost::AudioStreamPlaybackPluginHost() : active(false) {
}

AudioStreamPlaybackPluginHost::~AudioStreamPlaybackPluginHost() {
    _stop();
}

void AudioStreamPlaybackPluginHost::_stop() {
    active = false;
    if (base.is_valid()) {
        base->set_active(active);
    }
}

void AudioStreamPlaybackPluginHost::_start(double p_from_pos) {
    active = true;
    if (base.is_valid()) {
        base->set_active(active);
    }
}

void AudioStreamPlaybackPluginHost::_seek(double p_time) {
    if (p_time < 0) {
        p_time = 0;
    }
}

int AudioStreamPlaybackPluginHost::_mix(AudioFrame *p_buffer, float p_rate, int p_frames) {
    ERR_FAIL_COND_V(!active, 0);
    if (!active || base.is_null()) {
        return 0;
    }

    return base->process_sample(p_buffer, p_rate, p_frames);
}

void AudioStreamPlaybackPluginHost::_tag_used_streams() {
}

int AudioStreamPlaybackPluginHost::_get_loop_count() const {
    return 10;
}

double AudioStreamPlaybackPluginHost::_get_playback_position() const {
    return 0.0;
}

float AudioStreamPlaybackPluginHost::_get_length() const {
    return 0.0f;
}

bool AudioStreamPlaybackPluginHost::_is_playing() const {
    return active;
}

void AudioStreamPlaybackPluginHost::_bind_methods() {
}

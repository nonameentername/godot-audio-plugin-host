#include "audio_stream_player_audio_plugin_host.h"

using namespace godot;

AudioStreamPlaybackAudioPluginHost::AudioStreamPlaybackAudioPluginHost() : active(false) {
}

AudioStreamPlaybackAudioPluginHost::~AudioStreamPlaybackAudioPluginHost() {
    _stop();
}

void AudioStreamPlaybackAudioPluginHost::_stop() {
    active = false;
    if (base.is_valid()) {
        base->set_active(active);
    }
}

void AudioStreamPlaybackAudioPluginHost::_start(double p_from_pos) {
    active = true;
    if (base.is_valid()) {
        base->set_active(active);
    }
}

void AudioStreamPlaybackAudioPluginHost::_seek(double p_time) {
    if (p_time < 0) {
        p_time = 0;
    }
}

int AudioStreamPlaybackAudioPluginHost::_mix(AudioFrame *p_buffer, float p_rate, int p_frames) {
    ERR_FAIL_COND_V(!active, 0);
    if (!active || base.is_null()) {
        return 0;
    }

    return base->process_sample(p_buffer, p_rate, p_frames);
}

void AudioStreamPlaybackAudioPluginHost::_tag_used_streams() {
}

int AudioStreamPlaybackAudioPluginHost::_get_loop_count() const {
    return 10;
}

double AudioStreamPlaybackAudioPluginHost::_get_playback_position() const {
    return 0.0;
}

float AudioStreamPlaybackAudioPluginHost::_get_length() const {
    return 0.0f;
}

bool AudioStreamPlaybackAudioPluginHost::_is_playing() const {
    return active;
}

void AudioStreamPlaybackAudioPluginHost::_bind_methods() {
}

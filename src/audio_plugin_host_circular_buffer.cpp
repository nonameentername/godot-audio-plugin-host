#include "audio_plugin_host_circular_buffer.h"

using namespace godot;

template <typename T> AudioPluginHostCircularBuffer<T>::AudioPluginHostCircularBuffer() {
}

template <typename T> AudioPluginHostCircularBuffer<T>::~AudioPluginHostCircularBuffer() {
}

template <typename T> int AudioPluginHostCircularBuffer<T>::get_available() const {
    const int read_index = audio_buffer.read_index;
    const int write_index = audio_buffer.write_index;

    if (write_index >= read_index) {
        return write_index - read_index;
    }
    return (AUDIO_PLUGIN_HOST_RING_BUFFER_SIZE - read_index) + write_index;
}

template <typename T> void AudioPluginHostCircularBuffer<T>::write_channel(const T *p_buffer, int p_frames) {
    for (int frame = 0; frame < p_frames; frame++) {
        audio_buffer.buffer[(audio_buffer.write_index + frame) % AUDIO_PLUGIN_HOST_RING_BUFFER_SIZE] = p_buffer[frame];
    }
    audio_buffer.write_index = (audio_buffer.write_index + p_frames) % AUDIO_PLUGIN_HOST_RING_BUFFER_SIZE;
}

template <typename T> int AudioPluginHostCircularBuffer<T>::read_channel(T *p_buffer, int p_frames) {
    if (get_available() < p_frames) {
        return 0;
    }

    const int read_index = audio_buffer.read_index;
    for (int frame = 0; frame < p_frames; frame++) {
        p_buffer[frame] = audio_buffer.buffer[(read_index + frame) % AUDIO_PLUGIN_HOST_RING_BUFFER_SIZE];
    }

    return p_frames;
}

template <typename T> void AudioPluginHostCircularBuffer<T>::set_read_index(int p_index) {
    audio_buffer.read_index = p_index;
}

template <typename T> void AudioPluginHostCircularBuffer<T>::set_write_index(int p_index) {
    audio_buffer.write_index = p_index;
}

template <typename T> int AudioPluginHostCircularBuffer<T>::update_read_index(int p_frames) {
    if (get_available() < p_frames) {
        return 0;
    }

    audio_buffer.read_index = (audio_buffer.read_index + p_frames) % AUDIO_PLUGIN_HOST_RING_BUFFER_SIZE;
    return p_frames;
}

namespace godot {
template class AudioPluginHostCircularBuffer<float>;
template class AudioPluginHostCircularBuffer<int>;
} // namespace godot

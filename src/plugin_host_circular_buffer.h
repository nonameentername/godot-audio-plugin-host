#ifndef GODOT_PLUGIN_HOST_CIRCULAR_BUFFER_H
#define GODOT_PLUGIN_HOST_CIRCULAR_BUFFER_H

namespace godot {

static constexpr int PLUGIN_HOST_RING_BUFFER_SIZE = 2048;

template <typename T> struct PluginHostRingBuffer {
    int write_index = 0;
    int read_index = 0;

    T buffer[PLUGIN_HOST_RING_BUFFER_SIZE] = {};
};

template <typename T> class PluginHostCircularBuffer {
private:
    PluginHostRingBuffer<T> audio_buffer;

    int get_available() const;

public:
    PluginHostCircularBuffer();
    ~PluginHostCircularBuffer();

    void write_channel(const T *p_buffer, int p_frames);
    int read_channel(T *p_buffer, int p_frames);

    void set_read_index(int p_index);
    void set_write_index(int p_index);
    int update_read_index(int p_frames);
};

} // namespace godot

#endif /* GODOT_PLUGIN_HOST_CIRCULAR_BUFFER_H */

#ifndef GODOT_AUDIO_PLUGIN_HOST_INSTANCE_H
#define GODOT_AUDIO_PLUGIN_HOST_INSTANCE_H

#include "audio_plugin_host.h"
#include "audio_plugin_host_circular_buffer.h"
#include "audio_plugin_host_parameter.h"

#include <godot_cpp/classes/audio_frame.hpp>
#include <godot_cpp/classes/mutex.hpp>
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/semaphore.hpp>
#include <godot_cpp/classes/thread.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <vector>

namespace godot {

static constexpr float AUDIO_PLUGIN_HOST_AUDIO_PEAK_OFFSET = 0.0000000001f;
static constexpr float AUDIO_PLUGIN_HOST_AUDIO_MIN_PEAK_DB = -200.0f;
static constexpr int AUDIO_PLUGIN_HOST_BUFFER_FRAME_SIZE = 512;

class AudioPluginHostInstance : public Object {
    GDCLASS(AudioPluginHostInstance, Object);
    friend class AudioPluginHostServer;

private:
    uint64_t last_mix_time = 0;
    int last_mix_frames = AUDIO_PLUGIN_HOST_BUFFER_FRAME_SIZE;
    bool active = false;
    bool channels_cleared = false;

    AudioPluginHostHandle *host_handle = nullptr;
    bool finished = false;
    String instance_name;
    bool solo = false;
    bool mute = false;
    bool bypass = false;
    float volume_db = 0.0f;
    String uri;
    PackedByteArray pending_state;
    bool initialized = false;
    double mix_rate = 48000.0;

    bool thread_exited = true;
    mutable bool exit_thread = false;
    Ref<Thread> thread;
    Ref<CoreBind::Mutex> mutex;
    Ref<Semaphore> semaphore;

    struct Channel {
        String name;
        bool used = false;
        bool active = false;
        float peak_volume = AUDIO_PLUGIN_HOST_AUDIO_MIN_PEAK_DB;
        AudioPluginHostCircularBuffer<float> buffer;
        Channel() {
        }
    };

    std::vector<AudioPluginHostCircularBuffer<float>> input_channels;
    std::vector<Channel> output_channels;

    Vector<float> temp_buffer;

    TypedArray<AudioPluginHostParameter> input_parameters;
    TypedArray<AudioPluginHostParameter> output_parameters;
    TypedArray<String> presets;

    Ref<AudioPluginHostParameter> build_parameter(const AudioPluginHostParamInfo &p_info) const;
    void configure();
    void destroy_host_handle();

    Error start_thread();
    void stop_thread();
    void lock();
    void unlock();
    void cleanup_channels();

protected:
    static void _bind_methods();

public:
    AudioPluginHostInstance();
    ~AudioPluginHostInstance();

    void start();
    void stop();
    void finish();
    void reset();

    void program_select(int p_midi_bus, int p_chan, int p_preset_num);
    void note_on(int p_midi_bus, int p_chan, int p_key, int p_vel);
    void note_off(int p_midi_bus, int p_chan, int p_key);
    void control_change(int p_midi_bus, int p_chan, int p_control, int p_value);
    void pitch_bend(int p_midi_bus, int p_chan, int p_val);

    void set_input_parameter(int p_index, float p_value);
    float get_input_parameter(int p_index) const;

    void set_output_parameter(int p_index, float p_value);
    float get_output_parameter(int p_index) const;

    int process_sample(AudioFrame *p_buffer, float p_rate, int p_frames);

    void set_channel_sample(const AudioFrame *p_buffer, float p_rate, int p_frames, int p_left, int p_right);
    int get_channel_sample(AudioFrame *p_buffer, float p_rate, int p_frames, int p_left, int p_right);

    void set_instance_name(const String &p_name);
    const String &get_instance_name() const;

    void set_uri(const String &p_uri);
    String get_uri() const;
    String get_format() const;

    int get_input_channel_count() const;
    int get_output_channel_count() const;

    int get_input_midi_count() const;
    int get_output_midi_count() const;

    TypedArray<AudioPluginHostParameter> get_input_parameters() const;
    TypedArray<AudioPluginHostParameter> get_output_parameters() const;

    TypedArray<String> get_presets() const;
    void load_preset(const String &p_preset);

    PackedByteArray get_state() const;
    bool set_state(const PackedByteArray &p_state);

    bool has_ui() const;
    bool open_ui();
    void close_ui();
    bool is_ui_open() const;
    void poll_ui();

    double get_time_since_last_mix() const;
    double get_time_to_next_mix() const;

    void thread_func();
    void initialize();

    void set_active(bool p_active);
    bool is_active() const;
};

} // namespace godot

#endif /* GODOT_AUDIO_PLUGIN_HOST_INSTANCE_H */

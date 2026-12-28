#include "audio_plugin_host_backend.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <queue>
#include <string>
#include <vector>

namespace {

constexpr const char *DUMMY_URI = "dummy://sine";
constexpr const char *DUMMY_NAME = "Dummy Sine Synth";
constexpr double TWO_PI = 6.283185307179586;

struct Voice {
    bool active = false;
    int note = 0;
    float velocity = 0.0f;
    double phase = 0.0;
};

struct DummyInstance {
    double sample_rate = 48000.0;
    int32_t max_frames = 512;
    bool loaded = false;
    bool active = false;

    std::vector<float> out_left;
    std::vector<float> out_right;

    // Input parameters: [0]=gain, [1]=waveform (0=Sine,1=Square,2=Saw), [2]=detune_hz
    std::array<float, 3> input_params = {0.25f, 0.0f, 0.0f};
    // Output parameters: [0]=peak_level
    float output_peak = 0.0f;

    std::array<Voice, 16> voices{};

    std::mutex midi_mutex;
    std::queue<AudioPluginHostMidiEvent> midi_in;
    std::queue<AudioPluginHostMidiEvent> midi_out;
};

struct DummyBackendState {
    std::string search_path;
};

char *dup_str(const char *s) {
    if (!s) {
        return nullptr;
    }
    const size_t n = std::strlen(s);
    char *copy = static_cast<char *>(std::malloc(n + 1));
    if (copy) {
        std::memcpy(copy, s, n + 1);
    }
    return copy;
}

double midi_note_to_freq(int note, float detune_hz) {
    return 440.0 * std::pow(2.0, (static_cast<double>(note) - 69.0) / 12.0) + static_cast<double>(detune_hz);
}

// --- Instance vtable callbacks ---

int dummy_load_plugin(void *user_data, const char *uri) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (!inst || !uri || std::strcmp(uri, DUMMY_URI) != 0) {
        return 0;
    }
    inst->loaded = true;
    return 1;
}

int dummy_prepare(void *user_data, int32_t max_frames) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (!inst || !inst->loaded || max_frames <= 0) {
        return 0;
    }
    inst->max_frames = max_frames;
    inst->out_left.assign(static_cast<size_t>(max_frames), 0.0f);
    inst->out_right.assign(static_cast<size_t>(max_frames), 0.0f);
    return 1;
}

int dummy_activate(void *user_data) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (!inst || !inst->loaded) {
        return 0;
    }
    inst->active = true;
    for (auto &v : inst->voices) {
        v = Voice{};
    }
    return 1;
}

void dummy_deactivate(void *user_data) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (inst) {
        inst->active = false;
    }
}

int dummy_perform(void *user_data, int32_t frames) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (!inst || !inst->active || frames <= 0 || frames > inst->max_frames) {
        return 0;
    }

    // Drain incoming MIDI events
    {
        std::lock_guard<std::mutex> lock(inst->midi_mutex);
        while (!inst->midi_in.empty()) {
            AudioPluginHostMidiEvent ev = inst->midi_in.front();
            inst->midi_in.pop();

            // Echo to MIDI output queue for testing MIDI-out paths
            inst->midi_out.push(ev);

            if (ev.size >= 3) {
                const uint8_t status = ev.data[0] & 0xF0u;
                const int note = ev.data[1] & 0x7Fu;
                const int vel = ev.data[2] & 0x7Fu;

                if (status == 0x90u && vel > 0) {
                    // Reuse matching voice or allocate free voice
                    Voice *slot = nullptr;
                    for (auto &v : inst->voices) {
                        if (v.active && v.note == note) {
                            slot = &v;
                            break;
                        }
                        if (!v.active && slot == nullptr) {
                            slot = &v;
                        }
                    }
                    if (slot != nullptr) {
                        slot->active = true;
                        slot->note = note;
                        slot->velocity = static_cast<float>(vel) / 127.0f;
                        slot->phase = 0.0;
                    }
                } else if (status == 0x80u || (status == 0x90u && vel == 0)) {
                    for (auto &v : inst->voices) {
                        if (v.active && v.note == note) {
                            v.active = false;
                        }
                    }
                }
            }
        }
    }

    const float gain = std::clamp(inst->input_params[0], 0.0f, 1.0f);
    const int waveform = std::clamp(static_cast<int>(std::lrintf(inst->input_params[1])), 0, 2);
    const float detune = inst->input_params[2];

    float peak = 0.0f;
    for (int32_t i = 0; i < frames; ++i) {
        float sum = 0.0f;
        for (auto &v : inst->voices) {
            if (!v.active) {
                continue;
            }
            const double freq = midi_note_to_freq(v.note, detune);
            const double inc = TWO_PI * freq / inst->sample_rate;
            float sample = 0.0f;
            if (waveform == 0) {
                sample = static_cast<float>(std::sin(v.phase));
            } else if (waveform == 1) {
                sample = (v.phase < TWO_PI * 0.5) ? 1.0f : -1.0f;
            } else {
                sample = static_cast<float>((v.phase / TWO_PI) * 2.0 - 1.0);
            }
            v.phase += inc;
            if (v.phase >= TWO_PI) {
                v.phase -= TWO_PI;
            }
            sum += sample * v.velocity * gain;
        }
        sum = std::clamp(sum, -1.0f, 1.0f);
        inst->out_left[static_cast<size_t>(i)] = sum;
        inst->out_right[static_cast<size_t>(i)] = sum;
        const float abs_s = std::fabs(sum);
        if (abs_s > peak) {
            peak = abs_s;
        }
    }

    inst->output_peak = peak;
    return frames;
}

int32_t dummy_get_in_ch(void *) {
    return 0;
}

int32_t dummy_get_out_ch(void *) {
    return 2;
}

float *dummy_get_in_buf(void *, int32_t) {
    return nullptr;
}

float *dummy_get_out_buf(void *user_data, int32_t ch) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (!inst) {
        return nullptr;
    }
    if (ch == 0) {
        return inst->out_left.data();
    }
    if (ch == 1) {
        return inst->out_right.data();
    }
    return nullptr;
}

int32_t dummy_get_in_midi(void *) {
    return 1;
}

int32_t dummy_get_out_midi(void *) {
    return 1;
}

void dummy_write_midi_in(void *user_data, int32_t bus, const AudioPluginHostMidiEvent *ev) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (!inst || bus != 0 || !ev) {
        return;
    }
    std::lock_guard<std::mutex> lock(inst->midi_mutex);
    inst->midi_in.push(*ev);
}

int dummy_read_midi_out(void *user_data, int32_t bus, AudioPluginHostMidiEvent *out_ev) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (!inst || bus != 0 || !out_ev) {
        return 0;
    }
    std::lock_guard<std::mutex> lock(inst->midi_mutex);
    if (inst->midi_out.empty()) {
        return 0;
    }
    *out_ev = inst->midi_out.front();
    inst->midi_out.pop();
    return 1;
}

int32_t dummy_get_in_param_count(void *) {
    return 3;
}

int32_t dummy_get_out_param_count(void *) {
    return 1;
}

int dummy_get_in_param_info(void *, int32_t index, AudioPluginHostParamInfo *out_info) {
    if (!out_info || index < 0 || index >= 3) {
        return 0;
    }
    std::memset(out_info, 0, sizeof(*out_info));
    out_info->index = index;
    out_info->id = static_cast<uint32_t>(index);

    if (index == 0) {
        out_info->symbol = dup_str("gain");
        out_info->name = dup_str("Master Gain");
        out_info->module = dup_str("Output");
        out_info->unit = dup_str("");
        out_info->min_value = 0.0f;
        out_info->max_value = 1.0f;
        out_info->default_value = 0.25f;
        out_info->step_count = 0;
        out_info->flags = AUDIO_PLUGIN_HOST_PARAM_FLAG_AUTOMATABLE;
    } else if (index == 1) {
        out_info->symbol = dup_str("waveform");
        out_info->name = dup_str("Waveform");
        out_info->module = dup_str("Oscillator");
        out_info->unit = dup_str("");
        out_info->min_value = 0.0f;
        out_info->max_value = 2.0f;
        out_info->default_value = 0.0f;
        out_info->step_count = 2;
        out_info->flags = AUDIO_PLUGIN_HOST_PARAM_FLAG_STEPPED | AUDIO_PLUGIN_HOST_PARAM_FLAG_ENUMERATION |
                          AUDIO_PLUGIN_HOST_PARAM_FLAG_AUTOMATABLE;
        out_info->choice_count = 3;
        out_info->choices =
            static_cast<AudioPluginHostParamChoice *>(std::calloc(3, sizeof(AudioPluginHostParamChoice)));
        out_info->choices[0] = {dup_str("Sine"), 0.0f};
        out_info->choices[1] = {dup_str("Square"), 1.0f};
        out_info->choices[2] = {dup_str("Saw"), 2.0f};
    } else {
        out_info->symbol = dup_str("detune_hz");
        out_info->name = dup_str("Detune");
        out_info->module = dup_str("Oscillator");
        out_info->unit = dup_str("Hz");
        out_info->min_value = -50.0f;
        out_info->max_value = 50.0f;
        out_info->default_value = 0.0f;
        out_info->step_count = 0;
        out_info->flags = AUDIO_PLUGIN_HOST_PARAM_FLAG_AUTOMATABLE;
    }
    return 1;
}

int dummy_get_out_param_info(void *, int32_t index, AudioPluginHostParamInfo *out_info) {
    if (!out_info || index != 0) {
        return 0;
    }
    std::memset(out_info, 0, sizeof(*out_info));
    out_info->index = 0;
    out_info->id = 100;
    out_info->symbol = dup_str("peak_level");
    out_info->name = dup_str("Peak Level");
    out_info->module = dup_str("Meter");
    out_info->unit = dup_str("");
    out_info->min_value = 0.0f;
    out_info->max_value = 1.0f;
    out_info->default_value = 0.0f;
    out_info->step_count = 0;
    out_info->flags = AUDIO_PLUGIN_HOST_PARAM_FLAG_READ_ONLY;
    return 1;
}

void dummy_free_param_info(void *, AudioPluginHostParamInfo *info) {
    if (!info) {
        return;
    }
    std::free(const_cast<char *>(info->symbol));
    std::free(const_cast<char *>(info->name));
    std::free(const_cast<char *>(info->module));
    std::free(const_cast<char *>(info->unit));
    if (info->choices) {
        for (size_t i = 0; i < info->choice_count; ++i) {
            std::free(const_cast<char *>(info->choices[i].label));
        }
        std::free(info->choices);
    }
    std::memset(info, 0, sizeof(*info));
}

float dummy_get_in_param_value(void *user_data, int32_t index) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (!inst || index < 0 || index >= 3) {
        return 0.0f;
    }
    return inst->input_params[static_cast<size_t>(index)];
}

void dummy_set_in_param_value(void *user_data, int32_t index, float value) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (!inst || index < 0 || index >= 3) {
        return;
    }
    inst->input_params[static_cast<size_t>(index)] = value;
}

float dummy_get_out_param_value(void *user_data, int32_t index) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (!inst || index != 0) {
        return 0.0f;
    }
    return inst->output_peak;
}

void dummy_set_out_param_value(void *, int32_t, float) {
}

int dummy_get_presets(void *, AudioPluginHostStringList *out_presets) {
    if (!out_presets) {
        return 0;
    }
    out_presets->count = 2;
    out_presets->items = static_cast<const char **>(std::calloc(2, sizeof(const char *)));
    out_presets->items[0] = dup_str("Init");
    out_presets->items[1] = dup_str("Bright Saw");
    return 1;
}

void dummy_free_string_list(void *, AudioPluginHostStringList *list) {
    if (!list || !list->items) {
        return;
    }
    for (size_t i = 0; i < list->count; ++i) {
        std::free(const_cast<char *>(list->items[i]));
    }
    std::free(list->items);
    list->items = nullptr;
    list->count = 0;
}

int dummy_load_preset(void *user_data, const char *preset) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (!inst || !preset) {
        return 0;
    }
    if (std::strcmp(preset, "Init") == 0) {
        inst->input_params = {0.25f, 0.0f, 0.0f};
        return 1;
    }
    if (std::strcmp(preset, "Bright Saw") == 0) {
        inst->input_params = {0.4f, 2.0f, 1.5f};
        return 1;
    }
    return 0;
}

int dummy_get_state(void *user_data, AudioPluginHostBlob *out_state) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    if (!inst || !out_state) {
        return 0;
    }
    constexpr size_t kStateSize = 4 + sizeof(float) * 3;
    auto *buf = static_cast<uint8_t *>(std::malloc(kStateSize));
    if (!buf) {
        return 0;
    }
    std::memcpy(buf, "DUM1", 4);
    std::memcpy(buf + 4, inst->input_params.data(), sizeof(float) * 3);
    out_state->data = buf;
    out_state->size = kStateSize;
    return 1;
}

void dummy_free_state(void *, AudioPluginHostBlob *state) {
    if (!state) {
        return;
    }
    std::free(state->data);
    state->data = nullptr;
    state->size = 0;
}

int dummy_set_state(void *user_data, const uint8_t *data, size_t size) {
    auto *inst = static_cast<DummyInstance *>(user_data);
    constexpr size_t kStateSize = 4 + sizeof(float) * 3;
    if (!inst || !data || size != kStateSize || std::memcmp(data, "DUM1", 4) != 0) {
        return 0;
    }
    std::memcpy(inst->input_params.data(), data + 4, sizeof(float) * 3);
    return 1;
}

void dummy_dump_info(void *) {
    std::printf("DummyBackend: built-in polyphonic test synthesizer (dummy://sine)\n");
}

void dummy_destroy_instance(void *user_data) {
    delete static_cast<DummyInstance *>(user_data);
}

// --- Backend vtable callbacks ---

void dummy_set_search_path(void *user_data, const char *path) {
    auto *state = static_cast<DummyBackendState *>(user_data);
    if (state && path) {
        state->search_path = path;
    }
}

int dummy_can_load(void *, const char *uri) {
    return (uri != nullptr && std::strcmp(uri, DUMMY_URI) == 0) ? 1 : 0;
}

int dummy_get_plugins(void *, int include_names, AudioPluginHostPluginList *out_list) {
    if (!out_list) {
        return 0;
    }
    out_list->count = 1;
    out_list->items = static_cast<AudioPluginHostPluginInfo *>(std::calloc(1, sizeof(AudioPluginHostPluginInfo)));
    out_list->items[0].uri = dup_str(DUMMY_URI);
    out_list->items[0].name = dup_str(include_names ? DUMMY_NAME : "");
    out_list->items[0].format_id = dup_str("dummy");
    return 1;
}

void dummy_free_plugin_list(void *, AudioPluginHostPluginList *list) {
    if (!list || !list->items) {
        return;
    }
    for (size_t i = 0; i < list->count; ++i) {
        std::free(const_cast<char *>(list->items[i].uri));
        std::free(const_cast<char *>(list->items[i].name));
        std::free(const_cast<char *>(list->items[i].format_id));
    }
    std::free(list->items);
    list->items = nullptr;
    list->count = 0;
}

int dummy_get_plugin_name(void *, const char *uri, char *out_buf, size_t buf_size) {
    if (!uri || !out_buf || buf_size == 0 || std::strcmp(uri, DUMMY_URI) != 0) {
        return 0;
    }
    std::snprintf(out_buf, buf_size, "%s", DUMMY_NAME);
    return 1;
}

int dummy_create_instance(void *, double sample_rate, int32_t block_size, AudioPluginHostBackendInstance *out_inst) {
    if (!out_inst) {
        return 0;
    }
    auto *inst = new DummyInstance();
    inst->sample_rate = sample_rate > 0.0 ? sample_rate : 48000.0;
    inst->max_frames = block_size > 0 ? block_size : 512;

    std::memset(out_inst, 0, sizeof(*out_inst));
    out_inst->user_data = inst;
    out_inst->load_plugin = dummy_load_plugin;
    out_inst->prepare = dummy_prepare;
    out_inst->activate = dummy_activate;
    out_inst->deactivate = dummy_deactivate;
    out_inst->perform = dummy_perform;
    out_inst->get_input_channel_count = dummy_get_in_ch;
    out_inst->get_output_channel_count = dummy_get_out_ch;
    out_inst->get_input_channel_buffer = dummy_get_in_buf;
    out_inst->get_output_channel_buffer = dummy_get_out_buf;
    out_inst->get_input_midi_count = dummy_get_in_midi;
    out_inst->get_output_midi_count = dummy_get_out_midi;
    out_inst->write_midi_in = dummy_write_midi_in;
    out_inst->read_midi_out = dummy_read_midi_out;
    out_inst->get_input_parameter_count = dummy_get_in_param_count;
    out_inst->get_output_parameter_count = dummy_get_out_param_count;
    out_inst->get_input_parameter_info = dummy_get_in_param_info;
    out_inst->get_output_parameter_info = dummy_get_out_param_info;
    out_inst->free_parameter_info = dummy_free_param_info;
    out_inst->get_input_parameter_value = dummy_get_in_param_value;
    out_inst->set_input_parameter_value = dummy_set_in_param_value;
    out_inst->get_output_parameter_value = dummy_get_out_param_value;
    out_inst->set_output_parameter_value = dummy_set_out_param_value;
    out_inst->get_presets = dummy_get_presets;
    out_inst->free_string_list = dummy_free_string_list;
    out_inst->load_preset = dummy_load_preset;
    out_inst->dump_info = dummy_dump_info;
    out_inst->destroy = dummy_destroy_instance;
    out_inst->get_state = dummy_get_state;
    out_inst->free_state = dummy_free_state;
    out_inst->set_state = dummy_set_state;
    return 1;
}

void dummy_destroy_backend(void *user_data) {
    delete static_cast<DummyBackendState *>(user_data);
}

} // namespace

extern "C" AUDIO_PLUGIN_HOST_BACKEND_EXPORT int audio_plugin_host_create_backend(AudioPluginHostBackend *out_backend) {
    if (!out_backend) {
        return 0;
    }
    auto *state = new DummyBackendState();
    std::memset(out_backend, 0, sizeof(*out_backend));
    out_backend->abi_version = AUDIO_PLUGIN_HOST_BACKEND_ABI_VERSION;
    out_backend->format_id = "dummy";
    out_backend->display_name = "Dummy";
    out_backend->user_data = state;
    out_backend->set_search_path = dummy_set_search_path;
    out_backend->can_load = dummy_can_load;
    out_backend->get_plugins = dummy_get_plugins;
    out_backend->free_plugin_list = dummy_free_plugin_list;
    out_backend->get_plugin_name = dummy_get_plugin_name;
    out_backend->create_instance = dummy_create_instance;
    out_backend->destroy = dummy_destroy_backend;
    return 1;
}

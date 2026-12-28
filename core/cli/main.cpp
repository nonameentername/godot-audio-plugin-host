#include "audio_plugin_host.h"
#include "backend_manager.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

// Self-contained RAII 16-bit PCM WAV writer (no external libsndfile dependency).
class WavWriter {
private:
    std::ofstream file;
    int32_t sample_rate = 48000;
    int32_t channels = 2;
    uint32_t data_bytes = 0;

    static void write_u16(std::ofstream &out, uint16_t v) {
        char b[2] = {static_cast<char>(v & 0xFFu), static_cast<char>((v >> 8) & 0xFFu)};
        out.write(b, 2);
    }

    static void write_u32(std::ofstream &out, uint32_t v) {
        char b[4] = {
            static_cast<char>(v & 0xFFu),
            static_cast<char>((v >> 8) & 0xFFu),
            static_cast<char>((v >> 16) & 0xFFu),
            static_cast<char>((v >> 24) & 0xFFu),
        };
        out.write(b, 4);
    }

    void write_header() {
        const uint16_t bits_per_sample = 16;
        const uint16_t block_align = static_cast<uint16_t>(channels * (bits_per_sample / 8));
        const uint32_t byte_rate = static_cast<uint32_t>(sample_rate) * block_align;
        const uint32_t riff_size = 36u + data_bytes;

        file.seekp(0, std::ios::beg);
        file.write("RIFF", 4);
        write_u32(file, riff_size);
        file.write("WAVE", 4);

        file.write("fmt ", 4);
        write_u32(file, 16u);
        write_u16(file, 1u); // PCM
        write_u16(file, static_cast<uint16_t>(channels));
        write_u32(file, static_cast<uint32_t>(sample_rate));
        write_u32(file, byte_rate);
        write_u16(file, block_align);
        write_u16(file, bits_per_sample);

        file.write("data", 4);
        write_u32(file, data_bytes);
    }

public:
    WavWriter() = default;
    ~WavWriter() {
        close();
    }

    WavWriter(const WavWriter &) = delete;
    WavWriter &operator=(const WavWriter &) = delete;

    bool open(const std::string &path, int32_t sr, int32_t ch) {
        close();
        sample_rate = sr;
        channels = std::max(ch, 1);
        data_bytes = 0;

        file.open(path, std::ios::binary | std::ios::trunc);
        if (!file.is_open()) {
            return false;
        }
        write_header();
        return file.good();
    }

    void write_interleaved(const float *const *ch_ptrs, size_t frames, int32_t ch_count) {
        if (!file.is_open() || ch_ptrs == nullptr || ch_count <= 0 || frames == 0) {
            return;
        }

        std::vector<int16_t> interleaved(frames * static_cast<size_t>(ch_count));
        for (size_t i = 0; i < frames; ++i) {
            for (int32_t c = 0; c < ch_count; ++c) {
                float v = ch_ptrs[c] ? ch_ptrs[c][i] : 0.0f;
                if (v > 1.0f) {
                    v = 1.0f;
                } else if (v < -1.0f) {
                    v = -1.0f;
                }
                interleaved[i * static_cast<size_t>(ch_count) + static_cast<size_t>(c)] =
                    static_cast<int16_t>(std::lrintf(v * 32767.0f));
            }
        }

        const size_t bytes = interleaved.size() * sizeof(int16_t);
        file.write(reinterpret_cast<const char *>(interleaved.data()), static_cast<std::streamsize>(bytes));
        data_bytes += static_cast<uint32_t>(bytes);
    }

    void close() {
        if (file.is_open()) {
            write_header();
            file.close();
        }
    }
};

struct CliOptions {
    std::vector<std::string> backend_paths;
    std::vector<std::string> backend_dirs;
    std::vector<std::pair<std::string, std::string>> search_paths;
    std::vector<std::pair<std::string, float>> param_overrides;
    std::string plugin_uri;
    std::string out_path = "out.wav";
    bool out_explicit = false;
    std::string preset;
    std::string load_state_path;
    std::string save_state_path;
    double duration_sec = 3.0;
    double sample_rate = 48000.0;
    int32_t block_size = 1024;
    double input_freq_hz = 440.0;
    float input_gain = 0.2f;
    int midi_note = 60;
    bool midi_enabled = true;
    bool list_plugins = false;
    bool dump_info = false;
    bool dump_midi_out = false;
    bool open_ui = false;
    bool show_help = false;
};

void print_usage(const char *argv0) {
    std::cout << "Usage: " << argv0 << " [options] [<plugin_uri>]\n"
              << "\nOptions:\n"
              << "  --backend <path>              Load a specific backend shared library (repeatable)\n"
              << "  --backends-dir <dir>          Scan directory for backend libraries (repeatable)\n"
              << "  --search-path <fmt>=<dir>     Set plugin search path for a format (e.g. lv2=/path)\n"
              << "  --list                        List all loaded backends and discovered plugins\n"
              << "  --info                        Print plugin channels, MIDI buses, parameters, and presets\n"
              << "  --ui                          Open the plugin's native UI window until closed\n"
              << "  --load-state <path>           Load saved binary plugin state from file\n"
              << "  --save-state <path>           Save binary plugin state to file after UI/render\n"
              << "  --out <path>                  Output WAV file path (default: out.wav)\n"
              << "  --duration <sec>              Render duration in seconds (default: 3.0)\n"
              << "  --sample-rate <hz>            Sample rate in Hz (default: 48000)\n"
              << "  --block-size <frames>         Audio block size in frames (default: 1024)\n"
              << "  --note <midi_note>            Base MIDI note for test triad chord (default: 60)\n"
              << "  --no-midi                     Disable MIDI test chord\n"
              << "  --freq <hz>                   Test sine input frequency in Hz (default: 440)\n"
              << "  --gain <amp>                  Test sine input amplitude (default: 0.2)\n"
              << "  --preset <name>               Load a preset by name before rendering\n"
              << "  --param <idx_or_sym>=<val>    Set an input parameter before rendering (repeatable)\n"
              << "  --dump-midi-out               Print MIDI output events during rendering\n"
              << "  -h, --help                    Show this help message\n";
}

bool parse_kv(const std::string &arg, std::string &key, std::string &val) {
    size_t eq = arg.find('=');
    if (eq == std::string::npos || eq == 0) {
        return false;
    }
    key = arg.substr(0, eq);
    val = arg.substr(eq + 1);
    return true;
}

bool parse_args(int argc, char **argv, CliOptions &opts) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        auto need_val = [&](const char *flag) -> const char * {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for " << flag << "\n";
                return nullptr;
            }
            return argv[++i];
        };

        if (arg == "-h" || arg == "--help") {
            opts.show_help = true;
            return true;
        } else if (arg == "--backend") {
            const char *v = need_val("--backend");
            if (!v) {
                return false;
            }
            opts.backend_paths.emplace_back(v);
        } else if (arg == "--backends-dir") {
            const char *v = need_val("--backends-dir");
            if (!v) {
                return false;
            }
            opts.backend_dirs.emplace_back(v);
        } else if (arg == "--search-path") {
            const char *v = need_val("--search-path");
            if (!v) {
                return false;
            }
            std::string k, p;
            if (!parse_kv(v, k, p)) {
                std::cerr << "Invalid --search-path format (expected <format>=<dir>): " << v << "\n";
                return false;
            }
            opts.search_paths.emplace_back(k, p);
        } else if (arg == "--param") {
            const char *v = need_val("--param");
            if (!v) {
                return false;
            }
            std::string k, fv;
            if (!parse_kv(v, k, fv)) {
                std::cerr << "Invalid --param format (expected <index_or_symbol>=<value>): " << v << "\n";
                return false;
            }
            opts.param_overrides.emplace_back(k, std::strtof(fv.c_str(), nullptr));
        } else if (arg == "--list") {
            opts.list_plugins = true;
        } else if (arg == "--info") {
            opts.dump_info = true;
        } else if (arg == "--ui") {
            opts.open_ui = true;
        } else if (arg == "--load-state") {
            const char *v = need_val("--load-state");
            if (!v) {
                return false;
            }
            opts.load_state_path = v;
        } else if (arg == "--save-state") {
            const char *v = need_val("--save-state");
            if (!v) {
                return false;
            }
            opts.save_state_path = v;
        } else if (arg == "--out") {
            const char *v = need_val("--out");
            if (!v) {
                return false;
            }
            opts.out_path = v;
            opts.out_explicit = true;
        } else if (arg == "--duration") {
            const char *v = need_val("--duration");
            if (!v) {
                return false;
            }
            opts.duration_sec = std::strtod(v, nullptr);
        } else if (arg == "--sample-rate") {
            const char *v = need_val("--sample-rate");
            if (!v) {
                return false;
            }
            opts.sample_rate = std::strtod(v, nullptr);
        } else if (arg == "--block-size") {
            const char *v = need_val("--block-size");
            if (!v) {
                return false;
            }
            opts.block_size = static_cast<int32_t>(std::strtol(v, nullptr, 10));
        } else if (arg == "--note") {
            const char *v = need_val("--note");
            if (!v) {
                return false;
            }
            opts.midi_note = static_cast<int>(std::strtol(v, nullptr, 10));
        } else if (arg == "--no-midi") {
            opts.midi_enabled = false;
        } else if (arg == "--freq") {
            const char *v = need_val("--freq");
            if (!v) {
                return false;
            }
            opts.input_freq_hz = std::strtod(v, nullptr);
        } else if (arg == "--gain") {
            const char *v = need_val("--gain");
            if (!v) {
                return false;
            }
            opts.input_gain = std::strtof(v, nullptr);
        } else if (arg == "--preset") {
            const char *v = need_val("--preset");
            if (!v) {
                return false;
            }
            opts.preset = v;
        } else if (arg == "--dump-midi-out") {
            opts.dump_midi_out = true;
        } else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "Unknown option: " << arg << "\n";
            return false;
        } else {
            opts.plugin_uri = arg;
        }
    }
    return true;
}

void dump_param_list(AudioPluginHostHandle *handle, bool is_input) {
    const int32_t count = is_input ? audio_plugin_host_instance_get_input_parameter_count(handle)
                                   : audio_plugin_host_instance_get_output_parameter_count(handle);
    std::cout << (is_input ? "Input" : "Output") << " parameters (" << count << "):\n";

    for (int32_t i = 0; i < count; ++i) {
        AudioPluginHostParamInfo info{};
        const int ok = is_input ? audio_plugin_host_instance_get_input_parameter_info(handle, i, &info)
                                : audio_plugin_host_instance_get_output_parameter_info(handle, i, &info);
        if (!ok) {
            continue;
        }
        const float cur = is_input ? audio_plugin_host_instance_get_input_parameter_value(handle, i)
                                   : audio_plugin_host_instance_get_output_parameter_value(handle, i);

        std::cout << "  [" << i << "] " << (info.symbol ? info.symbol : "") << " (\"" << (info.name ? info.name : "")
                  << "\") range=[" << info.min_value << ", " << info.max_value << "] default=" << info.default_value
                  << " current=" << cur;
        if (info.unit && info.unit[0] != '\0') {
            std::cout << " unit=" << info.unit;
        }
        std::cout << "\n";

        for (size_t c = 0; c < info.choice_count; ++c) {
            std::cout << "      choice: " << (info.choices[c].label ? info.choices[c].label : "") << " = "
                      << info.choices[c].value << "\n";
        }
        audio_plugin_host_instance_free_parameter_info(handle, &info);
    }
}

void apply_param_overrides(AudioPluginHostHandle *handle, const std::vector<std::pair<std::string, float>> &overrides) {
    if (overrides.empty()) {
        return;
    }
    const int32_t count = audio_plugin_host_instance_get_input_parameter_count(handle);
    for (const auto &kv : overrides) {
        bool applied = false;

        // First try matching by symbol or name
        for (int32_t i = 0; i < count; ++i) {
            AudioPluginHostParamInfo info{};
            if (audio_plugin_host_instance_get_input_parameter_info(handle, i, &info)) {
                const bool match = (info.symbol && kv.first == info.symbol) || (info.name && kv.first == info.name);
                audio_plugin_host_instance_free_parameter_info(handle, &info);
                if (match) {
                    audio_plugin_host_instance_set_input_parameter_value(handle, i, kv.second);
                    applied = true;
                    break;
                }
            }
        }

        // Fall back to numeric index
        if (!applied) {
            char *end = nullptr;
            long idx = std::strtol(kv.first.c_str(), &end, 10);
            if (end != kv.first.c_str() && *end == '\0' && idx >= 0 && idx < count) {
                audio_plugin_host_instance_set_input_parameter_value(handle, static_cast<int32_t>(idx), kv.second);
                applied = true;
            }
        }

        if (!applied) {
            std::cerr << "Warning: parameter not found: " << kv.first << "\n";
        }
    }
}

bool run_offline(AudioPluginHostHandle *handle, const CliOptions &opts) {
    const int32_t out_ch = audio_plugin_host_instance_get_output_channel_count(handle);
    const int32_t in_ch = audio_plugin_host_instance_get_input_channel_count(handle);
    const int32_t in_midi = audio_plugin_host_instance_get_input_midi_count(handle);
    const int32_t out_midi = audio_plugin_host_instance_get_output_midi_count(handle);

    WavWriter writer;
    if (!writer.open(opts.out_path, static_cast<int32_t>(opts.sample_rate), std::max(out_ch, 1))) {
        std::cerr << "Failed to open output WAV: " << opts.out_path << "\n";
        return false;
    }

    const int32_t block = std::max(opts.block_size, 1);
    std::vector<float> zero_buf(static_cast<size_t>(block), 0.0f);
    std::vector<const float *> outs(static_cast<size_t>(std::max(out_ch, 1)), zero_buf.data());

    const size_t total_frames = static_cast<size_t>(opts.duration_sec * opts.sample_rate);
    size_t done = 0;
    size_t elapsed_frames = 0;
    double phase = 0.0;
    const double twopi = 6.283185307179586;

    while (done < total_frames) {
        const int32_t n = static_cast<int32_t>(std::min<size_t>(static_cast<size_t>(block), total_frames - done));

        if (in_ch > 0) {
            for (int32_t i = 0; i < n; ++i) {
                const float s = opts.input_gain * static_cast<float>(std::sin(phase));
                phase += twopi * opts.input_freq_hz / opts.sample_rate;
                for (int32_t c = 0; c < in_ch; ++c) {
                    float *buf = audio_plugin_host_instance_get_input_channel_buffer(handle, c);
                    if (buf != nullptr) {
                        buf[i] = s;
                    }
                }
            }
            if (n < block) {
                for (int32_t c = 0; c < in_ch; ++c) {
                    float *buf = audio_plugin_host_instance_get_input_channel_buffer(handle, c);
                    if (buf != nullptr) {
                        std::memset(buf + n, 0, static_cast<size_t>(block - n) * sizeof(float));
                    }
                }
            }
        }

        if (opts.midi_enabled && in_midi > 0) {
            const size_t note_off_frame = static_cast<size_t>(opts.sample_rate);
            const bool send_on = (elapsed_frames == 0);
            const bool send_off =
                (elapsed_frames < note_off_frame) && (elapsed_frames + static_cast<size_t>(n) >= note_off_frame);

            const uint8_t ch = 0;
            const uint8_t note_on = static_cast<uint8_t>(0x90u | (ch & 0x0Fu));
            const uint8_t note_off = static_cast<uint8_t>(0x80u | (ch & 0x0Fu));
            const int triad[3] = {opts.midi_note, opts.midi_note + 4, opts.midi_note + 7};

            if (send_on) {
                for (int note : triad) {
                    AudioPluginHostMidiEvent ev{};
                    ev.frame = 0;
                    ev.size = 3;
                    ev.data[0] = note_on;
                    ev.data[1] = static_cast<uint8_t>(note & 0x7F);
                    ev.data[2] = 100;
                    audio_plugin_host_instance_write_midi_in(handle, 0, &ev);
                }
            }

            if (send_off) {
                int32_t t = static_cast<int32_t>(note_off_frame - elapsed_frames);
                if (t >= n) {
                    t = n - 1;
                }
                for (int note : triad) {
                    AudioPluginHostMidiEvent ev{};
                    ev.frame = t;
                    ev.size = 3;
                    ev.data[0] = note_off;
                    ev.data[1] = static_cast<uint8_t>(note & 0x7F);
                    ev.data[2] = 0;
                    audio_plugin_host_instance_write_midi_in(handle, 0, &ev);
                }
            }
        }

        if (audio_plugin_host_instance_perform(handle, block) == 0) {
            std::cerr << "Warning: perform() returned 0 at frame " << done << "\n";
            break;
        }

        if (opts.dump_midi_out && opts.midi_enabled && out_midi > 0) {
            AudioPluginHostMidiEvent ev{};
            while (audio_plugin_host_instance_read_midi_out(handle, 0, &ev)) {
                std::cout << "  MIDI (frame " << ev.frame << "):";
                for (int32_t i = 0; i < ev.size && i < 3; ++i) {
                    std::cout << " " << std::hex << static_cast<int>(ev.data[i]) << std::dec;
                }
                std::cout << "\n";
            }
        }

        for (int32_t c = 0; c < out_ch; ++c) {
            float *buf = audio_plugin_host_instance_get_output_channel_buffer(handle, c);
            outs[static_cast<size_t>(c)] = buf ? buf : zero_buf.data();
        }

        if (n > 0 && out_ch > 0) {
            writer.write_interleaved(outs.data(), static_cast<size_t>(n), out_ch);
        }

        done += static_cast<size_t>(n);
        elapsed_frames += static_cast<size_t>(n);
    }

    return true;
}

} // namespace

int main(int argc, char **argv) {
    CliOptions opts;
    if (!parse_args(argc, argv, opts)) {
        print_usage(argv[0]);
        return 1;
    }

    if (opts.show_help || (!opts.list_plugins && opts.plugin_uri.empty())) {
        print_usage(argv[0]);
        return opts.show_help ? 0 : 1;
    }

    AudioPluginHostContext *ctx = audio_plugin_host_create();
    if (ctx == nullptr) {
        std::cerr << "Failed to create audio plugin host context\n";
        return 1;
    }

    // Load explicitly specified backends / dirs, or default to adjacent backends/ directories.
    if (opts.backend_paths.empty() && opts.backend_dirs.empty()) {
        namespace fs = std::filesystem;
        const std::string exe_dir = audio_plugin_host::BackendManager::get_current_module_dir();
        if (!exe_dir.empty()) {
            audio_plugin_host_load_backends_dir(ctx, (fs::path(exe_dir) / "backends").string().c_str());
            audio_plugin_host_load_backends_dir(ctx, (fs::path(exe_dir).parent_path() / "backends").string().c_str());
        }
        audio_plugin_host_load_backends_dir(ctx, "backends");
    } else {
        for (const auto &dir : opts.backend_dirs) {
            audio_plugin_host_load_backends_dir(ctx, dir.c_str());
        }
        for (const auto &path : opts.backend_paths) {
            audio_plugin_host_load_backend(ctx, path.c_str());
        }
    }

    for (const auto &sp : opts.search_paths) {
        audio_plugin_host_set_search_path(ctx, sp.first.c_str(), sp.second.c_str());
    }

    const int32_t backend_count = audio_plugin_host_get_backend_count(ctx);
    if (backend_count == 0) {
        std::cerr << "No backends loaded. Pass --backend <path> or --backends-dir <dir>.\n";
        audio_plugin_host_destroy(ctx);
        return 2;
    }

    if (opts.list_plugins) {
        std::cout << "Loaded backends (" << backend_count << "):\n";
        for (int32_t i = 0; i < backend_count; ++i) {
            std::cout << "  - " << audio_plugin_host_get_backend_format_id(ctx, i) << " ("
                      << audio_plugin_host_get_backend_display_name(ctx, i) << ")\n";
        }

        AudioPluginHostPluginList list{};
        if (audio_plugin_host_get_plugins(ctx, nullptr, 1, &list)) {
            std::cout << "Discovered plugins (" << list.count << "):\n";
            for (size_t i = 0; i < list.count; ++i) {
                std::cout << "  [" << (list.items[i].format_id ? list.items[i].format_id : "?") << "] "
                          << (list.items[i].name ? list.items[i].name : "") << " -> "
                          << (list.items[i].uri ? list.items[i].uri : "") << "\n";
            }
            audio_plugin_host_free_plugin_list(&list);
        }

        if (opts.plugin_uri.empty()) {
            audio_plugin_host_destroy(ctx);
            return 0;
        }
    }

    AudioPluginHostHandle *handle =
        audio_plugin_host_create_instance(ctx, opts.plugin_uri.c_str(), opts.sample_rate, opts.block_size);
    if (handle == nullptr) {
        std::cerr << "Failed to load plugin: " << opts.plugin_uri << "\n";
        audio_plugin_host_destroy(ctx);
        return 2;
    }

    if (audio_plugin_host_instance_prepare(handle, opts.block_size) == 0) {
        std::cerr << "Failed to prepare plugin buffers\n";
        audio_plugin_host_destroy_instance(handle);
        audio_plugin_host_destroy(ctx);
        return 3;
    }

    if (!opts.load_state_path.empty()) {
        std::ifstream sf(opts.load_state_path, std::ios::binary | std::ios::ate);
        if (!sf.is_open()) {
            std::cerr << "Failed to open state file: " << opts.load_state_path << "\n";
            audio_plugin_host_destroy_instance(handle);
            audio_plugin_host_destroy(ctx);
            return 3;
        }
        const std::streamsize sz = sf.tellg();
        sf.seekg(0, std::ios::beg);
        std::vector<uint8_t> bytes(sz > 0 ? static_cast<size_t>(sz) : 0);
        if (sz > 0 && !sf.read(reinterpret_cast<char *>(bytes.data()), sz)) {
            std::cerr << "Failed to read state file: " << opts.load_state_path << "\n";
            audio_plugin_host_destroy_instance(handle);
            audio_plugin_host_destroy(ctx);
            return 3;
        }
        if (audio_plugin_host_instance_set_state(handle, bytes.data(), bytes.size()) == 0) {
            std::cerr << "Warning: plugin rejected loaded state from: " << opts.load_state_path << "\n";
        }
    }

    if (!opts.preset.empty()) {
        if (audio_plugin_host_instance_load_preset(handle, opts.preset.c_str()) == 0) {
            std::cerr << "Warning: failed to load preset: " << opts.preset << "\n";
        }
    }

    apply_param_overrides(handle, opts.param_overrides);

    if (opts.dump_info) {
        char name_buf[256];
        const char *fmt = audio_plugin_host_get_plugin_format(ctx, opts.plugin_uri.c_str());
        audio_plugin_host_get_plugin_name(ctx, opts.plugin_uri.c_str(), name_buf, sizeof(name_buf));
        std::cout << "Plugin: " << name_buf << " [" << (fmt ? fmt : "?") << "] (" << opts.plugin_uri << ")\n";
        std::cout << "Native UI: " << (audio_plugin_host_instance_has_ui(handle) ? "yes" : "no") << "\n";
        std::cout << "Audio channels: in=" << audio_plugin_host_instance_get_input_channel_count(handle)
                  << " out=" << audio_plugin_host_instance_get_output_channel_count(handle) << "\n";
        std::cout << "MIDI buses: in=" << audio_plugin_host_instance_get_input_midi_count(handle)
                  << " out=" << audio_plugin_host_instance_get_output_midi_count(handle) << "\n";
        audio_plugin_host_instance_dump_info(handle);
        dump_param_list(handle, true);
        dump_param_list(handle, false);

        AudioPluginHostStringList presets{};
        if (audio_plugin_host_instance_get_presets(handle, &presets)) {
            std::cout << "Presets (" << presets.count << "):\n";
            for (size_t i = 0; i < presets.count; ++i) {
                std::cout << "  - " << (presets.items[i] ? presets.items[i] : "") << "\n";
            }
            audio_plugin_host_instance_free_string_list(handle, &presets);
        }
    }

    if (audio_plugin_host_instance_activate(handle) == 0) {
        std::cerr << "Failed to activate plugin\n";
        audio_plugin_host_destroy_instance(handle);
        audio_plugin_host_destroy(ctx);
        return 3;
    }

    if (opts.open_ui) {
        char name_buf[256] = {0};
        audio_plugin_host_get_plugin_name(ctx, opts.plugin_uri.c_str(), name_buf, sizeof(name_buf));
        const char *title = name_buf[0] != '\0' ? name_buf : opts.plugin_uri.c_str();
        if (audio_plugin_host_instance_open_ui(handle, title) == 0) {
            std::cerr << "Failed to open native UI for plugin: " << opts.plugin_uri << "\n";
            audio_plugin_host_instance_deactivate(handle);
            audio_plugin_host_destroy_instance(handle);
            audio_plugin_host_destroy(ctx);
            return 4;
        }
        std::cout << "Opened UI for " << title << " (close window to continue)...\n";
        while (audio_plugin_host_instance_is_ui_open(handle)) {
            audio_plugin_host_pump_os_events();
            audio_plugin_host_instance_poll_ui(handle);
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
    }

    bool ok = true;
    if (!opts.open_ui || opts.out_explicit) {
        ok = run_offline(handle, opts);
    }

    if (!opts.save_state_path.empty()) {
        AudioPluginHostBlob blob{};
        if (audio_plugin_host_instance_get_state(handle, &blob) != 0) {
            std::ofstream sf(opts.save_state_path, std::ios::binary | std::ios::trunc);
            if (!sf.is_open()) {
                std::cerr << "Failed to open state output file: " << opts.save_state_path << "\n";
                ok = false;
            } else {
                if (blob.data != nullptr && blob.size > 0) {
                    sf.write(reinterpret_cast<const char *>(blob.data), static_cast<std::streamsize>(blob.size));
                }
                std::cout << "Saved state (" << blob.size << " bytes) to " << opts.save_state_path << "\n";
            }
            audio_plugin_host_instance_free_state(handle, &blob);
        } else {
            std::cerr << "Warning: plugin does not support state serialization\n";
        }
    }

    audio_plugin_host_instance_deactivate(handle);

    if (opts.dump_info && audio_plugin_host_instance_get_output_parameter_count(handle) > 0) {
        std::cout << "Output parameters after render:\n";
        for (int32_t i = 0; i < audio_plugin_host_instance_get_output_parameter_count(handle); ++i) {
            std::cout << "  [" << i << "] = " << audio_plugin_host_instance_get_output_parameter_value(handle, i)
                      << "\n";
        }
    }

    if (ok && (!opts.open_ui || opts.out_explicit)) {
        std::cout << "Wrote " << opts.out_path << " (" << audio_plugin_host_instance_get_output_channel_count(handle)
                  << " channels)\n";
    }

    audio_plugin_host_destroy_instance(handle);
    audio_plugin_host_destroy(ctx);
    return ok ? 0 : 4;
}
